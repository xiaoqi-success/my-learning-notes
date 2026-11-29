#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <gpiod.h>// 核心头文件：包含 libgpiod 库的所有函数声明和结构体定义
#include <time.h>

/* ============================================================================
 * 宏定义区域：配置硬件引脚信息
 * 注意：代码能跑通的前提是，设备树里对应的节点已经被设为 disabled，
 * 否则这里申请引脚时，内核会报 Device or resource busy（设备或资源忙）。
 * ============================================================================ */
// 硬件配置，这里直接绑定芯片+偏移，是这套方案的特点
#define CHIP_NAME "gpiochip4"// 指定要操作的 GPIO 控制器名称。GPIO5_3 对应主控的 chip4
#define KEY_OFFSET 1        // 指定按键的偏移量。KEY1 接在 GPIO5_1 上，即 line 1
#define LED_OFFSET 3        // 指定 LED 的偏移量。LED 接在 GPIO5_3 上，即 line 3

static struct gpiod_chip *g_chip = NULL;    // 指向打开的 GPIO 控制器（仓库）的指针
static struct gpiod_line *g_key_line;       // 指向按键引脚（line）的指针
static struct gpiod_line *g_led_line;       // 指向 LED 引脚（line）的指针

// 软件消抖：单位：ms
#define DEBOUNCE_MS 20

/* ============================================================================
 * 自定义资源释放函数
 * 作用：按申请的反向顺序释放所有资源，防止资源泄漏。
 * ============================================================================ */
static void release_resource(void){
    // 如果按键引脚指针不为空，说明申请过，需要释放
    if(g_key_line){
        gpiod_line_release(g_key_line);// 释放按键引脚的所有权
        g_key_line = NULL;
    }
    // 如果LED引脚不为空，释放它
    if(g_led_line){
        gpiod_line_release(g_led_line);// 释放LED引脚的所有权
        g_led_line = NULL;
    }
    printf("\n资源已释放，程序退出\n");
}

/* ============================================================================
 * 信号处理函数：当用户按下 Ctrl+C 时，内核会发送 SIGINT 信号触发此函数
 * ============================================================================ */
static void sigint_handler(int sig){
    (void)sig;
    release_resource();
    exit(EXIT_SUCCESS);
}

/* ============================================================================
 * 毫秒级延时函数
 * 原因：C 标准库的 sleep() 只能精确到秒，usleep() 在较新标准中被废弃
 * 解法：使用 POSIX 标准的 nanosleep() 来实现毫秒级延时
 * ============================================================================ */
static void ms_sleep(unsigned int ms){
    struct timespec ts;     // 定义时间结构体
    ts.tv_sec = ms / 1000;  // 将毫秒转换成秒
    ts.tv_nsec = (ms % 1000) * 1000000;// 将余下的毫秒转换成纳秒（1ms = 100万ns）
    nanosleep(&ts,NULL);    // 系统调用，挂起当前线程指定的时间
}

int main(void){

    int ret;
    struct gpiod_line_event event;// 核心结构体：用于存放读取到的硬件事件（包含时间戳、边沿类型）
    int led_state = 0;  // 记录LED当前的应用逻辑状态：0 为灭 1 为亮

    // 1.注册信号
    signal(SIGINT,sigint_handler);
    // 2.打开GPIO控制器，此函数会根据名字取/dev下找对应的字符设备文件
    g_chip = gpiod_chip_open_by_name(CHIP_NAME);
    if(!g_chip){
        perror("gpiod_chip_open_by_name failed!");
        return EXIT_FAILURE;
    }
    // 3.获取按键、LED对应的line（货位）
    // 只是获取引用，并没有向内核申请所有权
    g_key_line = gpiod_chip_get_line(g_chip,KEY_OFFSET);
    g_led_line = gpiod_chip_get_line(g_chip,LED_OFFSET);
    if(!g_key_line || !g_led_line){
        perror("get gpiod line failed");
        release_resource();
        return EXIT_FAILURE;
    }
    // 4.按键申请：请求下降沿事件
    // 参数1：要申请的line指针
    // 参数2：consumer名字，用于在系统里登记是谁占用了引脚（方便调试）
    // 参数3：flags，0代表使用默认标志，通常结合硬件上拉电阻使用
    ret = gpiod_line_request_falling_edge_events_flags(g_key_line,"key_edge",0);
    // 申请失败大概率是被内核驱动占用了（EBUSY）
    if(ret < 0){
        perror("request key falling edge event failed");
        release_resource();
        return EXIT_FAILURE;
    }
    // 5.LED申请：请求为输出模式
    // 参数3：初始电平1（高电平，因为硬件是低电平亮，所以初始为灭）
    ret = gpiod_line_request_output(g_led_line,"led_out",1);
    if(ret < 0){
        perror("request led output failed");
        release_resource();
        return EXIT_FAILURE;
    }
    printf("libgpio边沿事件测试就绪，按下KEY1翻转LED，Ctrl+C退出\n");
    // 6.进入死循环，阻塞等待硬件事件
    while(1){
        // 阻塞等待下降沿事件发生
        // 参数2位NULL，代表无限期等待，如果没有按键按下，程序就挂起在这一行，CPU占用率为0
        ret = gpiod_line_event_wait(g_key_line,NULL);
        // 小于等于0的话说明等待出错（如被信号打断等）
        if(ret <= 0){
            perror("gpiod_line_event_wait");
            continue;
        }
        // 如果代码能走到这，说明确实发生了下降沿事件（按键被按下了），把事件详情读出来
        ret = gpiod_line_event_read(g_key_line,&event);
        if(ret < 0){
            perror("gpiod_line_event_read");
            continue;
        }
        // ====================================================================
        // ★ 软件消抖逻辑 ★
        // 机械按键按下的瞬间，金属弹片会抖动，导致物理上产生多次极快的下降沿。
        // 处理办法：先强制延时 20 毫秒，等电平稳定了再读一次。
        // ====================================================================
        ms_sleep(DEBOUNCE_MS); // 延时 20ms
        // 读取当前引脚的真实电平
        int val = gpiod_line_get_value(g_key_line);
        // 二次读电平校验
        // 如果是低电平（0），代表按键依然处于被按下的状态，说明刚才的边沿是真实的
        // 如果是高电平（1），说明刚才只是抖动了一下，现在已经弹起来了，忽略这次事件
        if(val != 0){
            continue;// 忽略抖动，继续循环等待下一次事件
        }
        // 确认是真实按下，翻转LED的逻辑状态
        led_state = !led_state;

        if(led_state == 1){
            // 硬件是低电平点亮，所以写0
            gpiod_line_set_value(g_led_line,0);
            printf("[按键按下] LED 点亮\n");
        }else{
            // 输出高电平，熄灭
            gpiod_line_set_value(g_led_line,1);
            printf("[按键按下] LED 熄灭\n");
        }
    }

    // 理论上走不到这里，规范而已
    release_resource();

    return 0;
}
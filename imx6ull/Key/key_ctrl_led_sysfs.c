#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <signal.h>
#include <errno.h>

// 注意：event编号会动态变化，先用 hexdump /dev/input/event2 命令确认，
// 我的板子上按键对应的是 event2
#define INPUT_DEV "/dev/input/event2"
#define LED_BRIGHTNESS "/sys/class/leds/cpu/brightness"
// 和设备树linux,code保持一致
#define KEY_CODE KEY_1

// 全局打开的文件描述符
static int g_fd_key = -1;
static int g_fd_led = -1;

/**
 * @brief SIGINT Ctrl+C信号处理，优雅释放文件描述符
 * 进程直接退出OS虽然自动回收fd，但工程代码习惯手动关闭资源
 */
static void sigint_handler(int sig){
    (void)sig;
    printf("\n收到Ctrl+C，程序装备退出，释放资源\n");
    if(g_fd_key > 0){
        close(g_fd_key);
    }
    if(g_fd_led > 0){
        close(g_fd_led);
    }
    exit(EXIT_SUCCESS);
}

int main(void){

    struct input_event ev;
    int led_state = 0;// 应用逻辑状态：0逻辑灭，1逻辑亮；内核极性反转
    // 注册信号回调
    signal(SIGINT,sigint_handler);
    
    // 1.打开按键输入设备，只读阻塞模式
    g_fd_key = open(INPUT_DEV,O_RDONLY);
    if(g_fd_key < 0){
        perror("打开按键设备失败");
        return EXIT_FAILURE;
    }
    // 3.打开LED sysfs brightness,只写
    g_fd_led = open(LED_BRIGHTNESS,O_WRONLY);
    if(g_fd_led < 0){
        perror("打开LED设备失败");
        close(g_fd_led);
        return EXIT_FAILURE;
    }
    printf("系统就绪，按下KEY1翻转LED状态，Ctrl+C退出\n");

    // 3.主循环，阻塞等待按键事件
    while(1){
        ssize_t ret = read(g_fd_key,&ev,sizeof(struct input_event));
        // 必须校验返回值：返回值必须等于结构体才是完整事件
        if(ret != sizeof(struct input_event)){
            // EINTR代表read被信号中断，继续循环，其他错误则退出
            if(errno = EINTR){
                continue;
            }
            perror("read input event 出错");
            break;
        }
        // 完整判断：事件类型，按键编号，按下动作
        if(ev.type == EV_KEY && ev.code == KEY_CODE && ev.value == 1){
            led_state = !led_state;// 翻转逻辑状态
            if(led_state == 1){
                write(g_fd_led,"1",1);
                printf("[按键按下]写入\"1\" --- LED逻辑点亮\n");
            }else{
                write(g_fd_led,"0",1);
                printf("[按键按下]写入\"0\" --- LED逻辑熄灭\n");
            }
        }
    }

    // 正常退出（死循环一般走不到，保留代码规范）
    close(g_fd_key);
    close(g_fd_led);

    return 0;
}
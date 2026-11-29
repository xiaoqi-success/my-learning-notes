# 使用开发板上的按键控制LED

## 1.原理图

![image-20261129034708530](assets/image-20261129034708530.png)

各个元件的含义

1. **VDD_3V3**：
   - 3.3V 电源，代表3.3V的正电源输入，这是开发板给外设提供的标准电压
2. R46（10KΩ）：上拉电阻（极其重要）：
   - 含义：阻值为10K欧姆的电阻，一头接3.3V，另一头接按键的GPIO引脚
   - 作用：**默认把引脚电平“拉高”到 3.3V。** 在按键没有按下的平时，这个引脚通过 10K 电阻与 3.3V 相连，所以 CPU 读到的永远是**高电平（1）**
   - 为什么必须是10K？ 如果阻值太小（比如 10 欧姆），当按键按下时，3.3V 直接倒进地，会短路烧毁电源；如果阻值太大（比如 10M），抗干扰能力又太弱。10K 是经过无数工程师验证的黄金值
3. KEY1：轻触按键（开关）：
   - 含义：一个机械开关，一脚接在引脚上，另一脚直接接 `GND`（地）
   - 作用：平时断开（引脚高电平），按下闭合。按下时，引脚通过按键直接连到地，**强行变成低电平（0）**
4. R49（470Ω）：串联限流电阻：
   - 含义：插在按键网络和 `GPIO5_1` 引脚之间的电阻
   - 作用：限制瞬间涌入 GPIO 引脚的电流。如果没有它，如果电路里有电容或静电瞬间放电，巨大的电流可能会击穿 CPU 内部的脆弱电路
5. C37（100nF电容）：硬件消抖电容（核心考点）
   - 含义：并联在引脚和地之间的电容（0.1 微法）
   - 作用：机械按键在按下的那个瞬间，金属弹片会产生物理抖动，导致电信号在 0 和 1 之间疯狂跳变（大概持续 10-20 毫秒）。电容在这里起到了**“水池”**的作用，它把瞬间跳变的电压“抹平”了，让波形变得平滑，实现**硬件消抖**
6. E12（TVS管）：防静电二极管
   - 含义：TVS（Transient Voltage Suppressor，瞬态电压抑制器）
   - 作用：保护 CPU。如果你手上有几千伏的静电（冬天很容易发生），在碰触按键的瞬间，TVS 管会瞬间导通，把高压泄放到地，保护后级的 `GPIO5_1` 不被烧毁
7. GPIO5_1（SNVS_TAMPER1):
   - 含义：CPU 实际读取电平的引脚
   - 特征：注意它的原始名称是 `SNVS_TAMPER1`。`SNVS` 是 i.MX6ULL 芯片里的一个特殊电源域（安全防拆域）。所以这根引脚本来是用来做安全防拆检测的，但在你的板子上，被复用成了普通按键

总结：

- **平时状态**：按键松开，引脚被 `R46` 拉高，CPU 读到 **1**。
- **按下状态**：按键闭合，引脚直接接地，CPU 读到 **0**。
- **这就是经典的“低电平有效”输入电路**。

> **“在嵌入式硬件设计中，按键通常采用上拉电阻结合下拉接地的设计。未按下时输入高电平，按下时输入低电平。同时，原理图上的并联电容（如 100nF）用于硬件消抖，TVS 管用于防静电击穿。这种设计不仅保障了软件能稳定读取信号，还极大地提高了硬件的可靠性。”**

![image-20261129041559897](assets/image-20261129041559897.png)

## 2.硬件输入逻辑（按键怎么被感知）

**松开时**：按键断开，引脚通过 10K 电阻被拉高，CPU 读到 **高电平（1）**。

**按下时**：按键闭合，引脚直接接地，CPU 读到 **低电平（0）**。

## 3.硬件输出逻辑（灯怎么被点亮）

**GPIO 输出低电平（0V）**：LED 正极有 3.3V，负极被拉低到 0V，有压差 → **灯亮**。

**GPIO 输出高电平（3.3V）**：LED 正负极都是 3.3V，没压差 → **灯灭**。

## 4.三种操作方式

### 方式1：标准系统调用流

这个方法是最经典，企业最常用的方法

核心思想：**各司其职**

内核做脏活累活：GPIO 资源申请、中断、机械按键内核消抖 debounce‑interval、硬件电平极性翻转。 
应用层只做业务逻辑：读取内核输出的干净按键事件，写指令控制外设；**不需要 libgpiod、不需要知道 GPIO 引脚号、不用手动配**

#### 硬件与设备树的前提条件

**硬件（i.MX6ULL 百问网开发板）**

1. KEY1 按键：接`GPIO5_IO01`，板载外部上拉；**按下为低电平**。
2. LED2 (cpu 灯)：接`GPIO5_IO03`；**低电平物理点亮 LED**。

**设备树 DTS 配置（必须生效，否则节点不生成）**

1. gpio‑keys节点 status = "okay"
   - `debounce‑interval = <20>`：**内核层 20ms 机械消抖**，上报给应用的事件已经过滤抖动。
   - `linux,code = <KEY_1>`：定义此按键上报的键值`KEY_1`。
2. leds节点下 cpu 子节点 status = "okay"
   - `gpios = <&gpio5 3 GPIO_ACTIVE_LOW>`，告诉内核硬件是低电平点亮，**内核内部做逻辑电平转换，上层应用不用处理极性**。![image-20261129050231811](assets/image-20261129050231811.png)

> 修改 DTS 后操作：`make dtbs`编译 dtb，更新开发板 dtb，**重启板子才生效，重启程序无效**。具体步骤在LED章节的方法2有介绍

**内核会生成两个用户态访问节点**

1. 按键输入：`/dev/input/eventX`，X 数字不固定![image-20261129051246889](assets/image-20261129051246889.png)
2. LED 输出：`/sys/class/leds/cpu/brightness`（sysfs 虚拟文本文件，不是磁盘文件）![image-20261129051207233](assets/image-20261129051207233.png)

注意：一旦 DTS 中`gpio‑keys`/`gpio‑leds` status=okay，内核驱动**独占 GPIO 引脚**；libgpiod、老 sysfs‑gpio 无法再占用该引脚，报`Device or resource busy`。

#### 关键数据结构 struct input_event

头文件：`<linux/input.h>`，内核标准输入事件结构体

```C
struct input_event {
    struct timeval time;   // 事件发生时间戳
    __u16 type;            // 事件类型
    __u16 code;            // 事件编码（键值）
    __s32 value;           // 事件状态
};
```

重要成员：

1. type = EV_KEY：代表按键类事件
2. code = KEY_1：区分是哪一个按键，DTS里linux,code决定的
3. value三种状态：
   - 1：按键按下
   - 0：按键松开
   - 2：按键长按，内核自动重复上报

重要：同一个`/dev/input/eventX`可以上报多个按键，业务代码**必须同时判断 type、code、value**，不能只判断 value。

#### C代码

要点：只用标准系统调用 open/read/write/close，**不需要链接 libgpiod 库**

```c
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
```

交叉编译传到开发板中

![image-20261129055740958](assets/image-20261129055740958.png)

![image-20261129060036473](assets/image-20261129060036473.png)

#### 延伸一下：如果你想控制两个按键呢？

```c
        if (ev.type == EV_KEY && ev.value == 1) {
            if (ev.code == KEY_1) {       // 按下了 KEY1
                write(g_fd_led, "1", 1);  // 强制开灯
                printf("KEY1 按下了，开灯\n");
            } 
            else if (ev.code == KEY_2) {  // 按下了 KEY2
                write(g_fd_led, "0", 1);  // 强制关灯
                printf("KEY2 按下了，关灯\n");
            }
        }
```

#### 底层工作流程框图

```c
硬件按键、LED引脚
        ↓
DTS设备树gpio‑keys、gpio‑leds配置(status=okay)
        ↓
内核驱动：申请GPIO、配置中断、debounce内核消抖、处理GPIO_ACTIVE_LOW极性
        ↓
生成虚拟节点 /dev/input/eventX   和  /sys/class/leds/cpu/brightness
        ↓
应用层 open打开设备 → read阻塞等待按键事件
        ↓
解析input_event(type/code/value)业务逻辑
        ↓
write写brightness文本节点控制LED
        ↓
sysfs回调触发内核gpiolib修改物理引脚电平
```

#### 优缺点

1. 优点：
   - **软硬件解耦**：应用代码没有任何 GPIO 编号；更换硬件板子，只修改 DTS，上层 C 代码无需改动
   - **内核完成底层脏活**：中断、20ms 消抖、硬件极性转换，**应用不需要写消抖逻辑**
   - 阻塞 IO，没有按键事件时进程休眠，CPU 占用为 0。
   - 使用 Linux 内核标准子系统 input、led‑gpio，大量商用产品验证，稳定性高
   - 资源由内核管理，进程退出自动回收硬件资源
2. 缺点：
   - **强依赖设备树配置**，DTS 配置不对，程序完全无法工作
   - **引脚被内核驱动静态独占**，**运行时不能动态切换引脚输入输出**；想要改引脚功能，必须修改 DTS、重编译 dtb、重启板子
   - 应用拿不到原始 GPIO 电平、原始边沿信号，只能消费内核封装后的抽象按键事件
   - `/dev/input/eventX`编号动态变化；**学习可以写死编号，正式产品不能硬编码，需要 libudev 根据设备名字动态查找设备节点**

#### 面试问题

问：应用层怎么实现按键控制 LED？

答：硬件引脚功能固定的产品，我会使用 Linux 输入子系统和 LED 子系统这套标准系统调用流。在设备树配置 gpio‑keys 与 gpio‑leds 节点，内核完成 GPIO 申请、中断、内核消抖、硬件极性转换，生成`/dev/input/eventX`和 sysfs brightness 节点。应用层只用 open/read/write 标准系统调用，阻塞读取 input 事件，解析`struct input_event`的 type、code、value 得到按键动作，写 brightness 控制 LED。这套方案软硬件解耦，应用不需要感知 GPIO 引脚；无事件进程休眠，CPU 占用低。缺点是引脚被内核静态占用，运行时不能动态改变引脚功能；正式项目不会硬编码 event 编号，使用 udev 动态匹配设备。



### 方式2：libgpiod 边沿事件方式实现按键控制 LED

方案定位：嵌入式 Linux 应用层 GPIO 标准新方案（替代老旧 `/sys/class/gpio/export`）

 核心思想：应用直接通过 `/dev/gpiochipX` 与内核 gpiolib 交互；**运行时动态申请引脚、配置输入输出、开启边沿检测，不需要提前在设备树把引脚静态分配给 gpio-keys**。 

对比上一套：input+led-gpio 是设备树提前占住引脚、内核包办消抖；libgpiod 边沿是应用拿引脚、应用处理消抖，灵活性更高。 

依赖：libgpiod 库（v1.x/v2.x 语法略有差异，下面按常用 v1 写，百问网 i.MX6ULL 环境适配）

#### 前置准备

**硬件（沿用之前硬件，方便对比）**

- KEY1：GPIO5_IO01，外部上拉，按下低电平

- LED2：GPIO5_IO03，低电平点亮

- 前提：这两个引脚**没有被设备树里 gpio-keys /gpio-leds 占用**，`cat /sys/kernel/debug/gpio` 里 consumer 不能是内核驱动，否则会报 `Device or resource busy`

  <img src="assets/image-20261129070541567.png" alt="image-20261129070541567" style="zoom:80%;" />

#### 原理

1. 对象流程
   - 打开gpiochip---》请求line（引脚）
   - 按键line：设置为输出，开启边沿（下降沿，按下变低）
   - LED line：设置为输出，设置初始电平
   - gpiod_line_event_wait()：阻塞等待内核上报边沿事件，无事休眠，不轮询占用CPU
   - 收到事件后 gpiod_line_event_read(）获取事件，应用代码做软件消抖
2. 消抖区别（面试重点）
   - gpio-keys：设备树debounce-interval，内核硬件消抖
   - libgpio边沿：内核只上报边沿，消抖逻辑写在应用层（延时+二次校验电平）
3. 边沿可选类型
   - GPIO_LINE_EDGE_FALLING：下降沿（高--->低，适合上拉按键按下）
   - GPIO_LINE_EDGE_RISING：上升沿（低--->高，松开）
   - GPIO_LINE_EDGE_BOTH：双边沿，按下松开都触发
4. 资源风险
   - 程序异常崩溃，有可能line没有主动释放，正规代码要信号捕捉，退出释放line

#### 关键 API 简要说明（v1 版本）

| API                                                          | 作用                               |
| :----------------------------------------------------------- | :--------------------------------- |
| `gpiod_chip_open_by_name()`                                  | 打开一个 gpio 控制器 gpiochipX     |
| `gpiod_chip_get_line()`                                      | 从芯片拿到指定 offset 的 line 对象 |
| `gpiod_line_request_bulk_input_flags()` / `gpiod_line_request_falling_edge_events_flags()` | 请求 line 并配置边沿事件           |
| `gpiod_line_event_wait()`                                    | 阻塞等待边沿事件到来               |
| `gpiod_line_event_read()`                                    | 读取事件详情                       |
| `gpiod_line_set_value()`                                     | 设置输出引脚电平                   |
| `gpiod_line_release()`                                       | 释放引脚                           |
| `gpiod_chip_close()`                                         | 关闭 gpiochip                      |

#### 完整代码

```c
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
```

使用Makefile来编译

```makefile
# 指定交叉编译器
CC = arm-buildroot-linux-gnueabihf-gcc

# 指定交叉编译器的系统根目录
SYSROOT := /home/book/100ask_imx6ull-sdk/Buildroot_2020.02.x/output/host/arm-buildroot-linux-gnueabihf/sysroot

# 使用 --sysroot 自动寻找头文件和标准库
CFLAGS  += --sysroot=$(SYSROOT)
LDFLAGS += --sysroot=$(SYSROOT)

# 链接 libgpiod 库
LDLIBS  += -lgpiod

# 目标文件 : 依赖文件
key_ctrl_led_gpiod_edge: key_ctrl_led_gpiod_edge.c
	# ⚠️ 注意：下面这一行行首必须是真实的 Tab 键
	$(CC) $^ -o $@ $(CFLAGS) $(LDFLAGS) $(LDLIBS)

# 清理规则
clean:
	rm -f key_ctrl_led_gpiod_edge
```

![image-20261129083129715](assets/image-20261129083129715.png)

传到板子中赋予执行权限来执行

![image-20261129083317458](assets/image-20261129083317458.png)

#### 工作流程

```c
应用启动
   ↓
gpiod_chip_open_by_name 打开 gpiochip
   ↓
拿到 key line、led line
   ↓
key line：注册下降沿事件；led line：设置输出
   ↓
gpiod_line_event_wait() 阻塞休眠
   ↓
硬件按键产生下降沿 → 内核 gpiolib 通知，wait 返回
   ↓
读取事件 + 应用软件消抖校验电平，过滤抖动
   ↓
业务：翻转状态，gpiod_line_set_value 设置 LED 电平
   ↓
回到 wait，继续等待下一次按键
```

#### 优缺点

1. 优点
   - 灵活：不需要预先在设备树静态分配引脚；程序运行时才占用，退出释放
   - 阻塞等待边沿，无事休眠，CPU 占用低，优于纯轮询
   - 可以动态修改引脚方向、边沿类型，适合调试、测试工装、动态 GPIO 业务
   - 是 Linux 官方推荐替代老 sysfs export 接口的方案
2. 缺点
   - 代码硬编码 `chip + offset`，代码和硬件强绑定；换板子、换引脚就要改代码
   - **消抖在应用层实现**，要自己写延时校验；写不好容易连点、误触发
   - 依赖 libgpiod 库，编译要 `-lgpiod`，根文件系统缺少库就跑不起来
   - 程序异常崩溃时，如果没走到释放逻辑，少数情况资源残留；依靠信号处理兜底
   - 引脚不能被其他驱动占用，否则申请 line 失败

#### 避坑清单

1. 区分 libgpiod v1 和 v2：API 名字改动很大，交叉编译库版本要和板子运行库版本一致。
2. 消抖不能只靠边沿事件，机械按键抖动会多次触发边沿，必须二次读电平校验。
3. 注意硬件极性：你的 LED 如果是高电平点亮，`set_value` 的逻辑要反过来。
4. `gpiod_line_event_wait` 第二个参数是超时，填 `NULL` 代表无限阻塞。
5. 不要同时用 gpio-keys + libgpiod 抢同一个引脚，会报资源忙。
6. 权限：访问 `/dev/gpiochipX` 一般需要 root。

#### 和上一套 input+led-gpio 对比

| 项目     | input + led-gpio 子系统            | libgpiod 边沿事件                |
| :------- | :--------------------------------- | :------------------------------- |
| 引脚分配 | 设备树静态配置，内核开机占用       | 应用运行时动态申请               |
| 消抖     | 内核 debounce-interval             | 应用层软件消抖                   |
| 依赖     | 标准系统调用，无第三方库           | 依赖 libgpiod                    |
| CPU      | 阻塞 read，休眠                    | 阻塞 event_wait，休眠            |
| 硬件耦合 | 应用不知道 chip/offset，只看 event | 代码写死 chip + offset，硬件绑定 |
| 适用场景 | 硬件固定量产产品                   | 调试、工装、需要动态操作 GPIO    |

#### 面试问题

问：用 libgpiod 边沿方式实现按键控制 LED 是怎么做的？ 

答：使用 libgpiod 库，应用打开对应的 gpiochip，分别请求按键引脚为下降沿事件输入、LED 引脚为输出。调用 `gpiod_line_event_wait` 阻塞等待内核上报边沿，没有事件时进程休眠。收到边沿之后，在应用层做软件消抖，再次读取引脚电平确认是真实按键，然后调用 `gpiod_line_set_value` 修改 LED 输出电平。这套方案优势是动态占用引脚，灵活；缺点是代码绑定芯片与偏移，消抖要自己处理，依赖 libgpiod 库。适合调试工装、需要动态操作 GPIO 的场景；硬件固定的量产产品一般优先 gpio-keys + input 子系统。

### 方式3：libgpiod 轮询方式（了解即可，不推荐产品使用）

定位：简单粗暴的查询式读取，只用来对比理解，正式项目尽量不用。 核心思路：循环不停调用接口读取按键电平，自己判断按键按下 / 松开；**没有内核边沿通知，没有阻塞等待**。 沿用同一套硬件：

- KEY：gpiochip4 offset 1，外部上拉，按下低电平
- LED：gpiochip4 offset 3，低电平点亮

原理一句话：程序循环跑，每隔一小段时间读一次按键电平；检测到电平变化，再做消抖、翻转 LED。CPU 会持续占用。

#### 代码及运行

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <gpiod.h>

#define CHIP_NAME   "gpiochip4"
#define KEY_OFFSET  1
#define LED_OFFSET  3
#define DEBOUNCE_MS 20
#define POLL_INTERVAL_MS 10

static struct gpiod_chip *g_chip = NULL;
static struct gpiod_line *g_key_line = NULL;
static struct gpiod_line *g_led_line = NULL;

static void release(void)
{
    if (g_key_line) gpiod_line_release(g_key_line);
    if (g_led_line) gpiod_line_release(g_led_line);
    if (g_chip) gpiod_chip_close(g_chip);
    printf("\n资源释放完成\n");
}

static void sigint_handler(int sig)
{
    (void)sig;
    release();
    exit(0);
}

int main(void)
{
    signal(SIGINT, sigint_handler);
    int led_state = 0;
    int last_key_val = 1; // 空闲时高电平

    g_chip = gpiod_chip_open_by_name(CHIP_NAME);
    g_key_line = gpiod_chip_get_line(g_chip, KEY_OFFSET);
    g_led_line = gpiod_chip_get_line(g_chip, LED_OFFSET);

    // 按键：普通输入，不注册边沿事件
    gpiod_line_request_input(g_key_line, "key_poll");
    // LED：输出，初始熄灭（高电平）
    gpiod_line_request_output(g_led_line, "led_poll", 1);

    printf("轮询版本启动，Ctrl+C 退出\n");

    while (1)
    {
        int val = gpiod_line_get_value(g_key_line);

        // 检测：之前是高，现在变低 → 疑似按下
        if (last_key_val == 1 && val == 0)
        {
            usleep(DEBOUNCE_MS * 1000);
            val = gpiod_line_get_value(g_key_line);
            if (val == 0)
            {
                led_state = !led_state;
                if (led_state)
                    gpiod_line_set_value(g_led_line, 0);
                else
                    gpiod_line_set_value(g_led_line, 1);
                printf("按键按下，翻转LED\n");
            }
        }
        last_key_val = val;
        usleep(POLL_INTERVAL_MS * 1000);
    }

    release();
    return 0;
}
```

![image-20261129085610703](assets/image-20261129085610703.png)

#### 优缺点

1. 优点
   - 代码最简单，不用理解边沿事件、等待接口；新手好写。
   - 不需要内核上报事件机制。
2. 缺点（面试常问）
   - CPU 持续轮询，哪怕没有按键动作，进程一直在跑，浪费 CPU。
   - 轮询间隔不好取舍：间隔大 → 按键反应迟钝；间隔太小 → CPU 占用高。
   - 消抖依旧要应用自己处理。

## 5.三大方案汇总对比表

| 方案                    | 核心方式                           | 引脚分配                     | 消抖位置                 | 等待方式                         | 依赖                 | CPU 占用           | 适合场景                    | 主要缺点                                   |
| :---------------------- | :--------------------------------- | :--------------------------- | :----------------------- | :------------------------------- | :------------------- | :----------------- | :-------------------------- | :----------------------------------------- |
| input + led-gpio 子系统 | 设备树静态注册，内核子系统上报事件 | DTS 开机静态占用             | 内核 `debounce-interval` | `read` 阻塞休眠                  | 原生内核，无需额外库 | 低，无事件休眠     | 量产、硬件固定产品          | 引脚静态绑定，运行时不能动态改功能         |
| libgpiod 边沿事件       | 应用打开 gpiochip，注册边沿事件    | 程序运行时动态申请、退出释放 | 应用层软件消抖           | `gpiod_line_event_wait` 阻塞休眠 | libgpiod 库          | 低，无边沿则休眠   | 调试工装、需要动态切换 GPIO | 代码绑定 chip+offset；依赖库；自己处理消抖 |
| libgpiod 轮询           | 循环反复读取引脚电平               | 程序运行时动态申请           | 应用层软件消抖           | 死循环 + 延时                    | libgpiod 库          | 偏高，进程持续运行 | 学习对比、临时验证          | 轮询间隔难平衡；浪费 CPU；响应速度不可控   |

**补充要点（背诵）**

1. 优先顺序：**input+led-gpio（产品首选） > libgpiod 边沿（灵活调试） > libgpiod 轮询（仅学习了解）**
2. 权限共性：访问 `/dev/input/eventX`、`/dev/gpiochipX` 大多需要 root
3. 资源冲突：同一个 GPIO 同一时间只能被一个持有者占用，内核驱动占了，libgpiod 就申请失败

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


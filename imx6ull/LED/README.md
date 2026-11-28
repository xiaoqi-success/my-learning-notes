# 从零开始点亮一颗 LED

## 1.原理图

![image-20261124223226257](assets/image-20261124223226257.png)

各个元件含义

1. **VDD_3V3**：3.3V 电源。
2. **R50：1KΩ 电阻**：限流电阻，防止 LED 电流过大烧毁；标注 `/4/1%` 代表功率 1/4 W、精度 1%。
3. **LED2（LED-0603）**：0603 贴片发光二极管，阳极接电阻、阴极接到 GPIO。
4. GPIO5_3 / SNVS_TAMPER3：同一个引脚的两个名字：
   - `SNVS_TAMPER3`：引脚原始功能，属于 SNVS 域，本来是安全防拆（Tamper）检测输入；
   - 软件配置复用后，就是 `GPIO5_IO03`，普通通用 IO 口，用来驱动 LED

### 亮灭逻辑

- **GPIO 输出低电平（0V）**：3.3V → 电阻 → LED 阳极 → LED 阴极 → GPIO 到地，有电流流过 → **灯亮**。
- **GPIO 输出高电平（3.3V）**：LED 两端电压差不多相等，没有压差，几乎无电流 → **灯灭**。

## 2.点灯前必须懂的基础概念

### 2.1 什么是GPIO？

GPIO（General Purpose Input/Output）是芯片上的“通用引脚”，可以被软件配置为：

- **输出模式（Output）**：控制引脚输出高电平（通常3.3V）或低电平（0V）。点灯就是这种模式。
- **输入模式（Input）**：读取外部信号（比如按键按没按下）。

### 2.2 高电平有效 vs 低电平有效（重点！）

初学者最容易在这里迷糊。在原理图上，LED有两种接法：

- **高电平有效（Active High）**：LED正极接GPIO，负极接地（GND）。GPIO输出 **1** 亮，**0** 灭。
- **低电平有效（Active Low）**：LED正极接电源（VDD_3V3），负极接GPIO。GPIO输出 **0** 亮，**1** 灭。

**此板子（GPIO5_3）就是低电平有效！** 原理图是：`VDD_3V3` → 电阻 → LED → `GPIO5_3`。所以输出0时，电流流向GPIO（如同接地），灯亮。

### 2.3 为什么不能直接把GPIO接电源和地？

如果不接限流电阻，直接接3.3V和GND，LED会瞬间烧毁（或烧毁GPIO引脚）。

原理图上的 `R50（1K欧姆）` 就是用来限制电流的。

### 2.4 i.MX6ULL的引脚命名与编号计算

在手册上，引脚叫 `GPIO5_IO03`（组5，第3个引脚）。但在Linux的sysfs里，我们要用**全局编号**：

> **计算公式**：`全局编号 = (组号 - 1) * 32 + 引脚号`
> **计算 GPIO5_3**：`(5 - 1) * 32 + 3 = 131`
> （以此类推，GPIO1_IO05 就是 (1-1)*32+5 = 5）

## 3.四种点灯方式（从简单到底层）

### 方式一：sysfs 直接操作 GPIO（你实操过的）

**原理**：Linux内核把GPIO抽象成了文件（一切皆文件的思想），通过“写文件”控制硬件。

**完整命令**：

```shell
# 1. 进入gpio目录
cd /sys/class/gpio

# 2. 导出引脚131（告诉内核：我要控制这个引脚）
echo 131 > export

# 3. 进入具体引脚的目录
cd gpio131

# 4. 设置方向为输出
echo out > direction

# 5. 点亮（输出低电平0）
echo 0 > value

# 6. 熄灭（输出高电平1）
echo 1 > value

# 7. 释放引脚（不使用了，要释放掉）
cd ..
echo 131 > unexport
```

![image-20261124224910596](assets/image-20261124224910596.png)

![image-20261124225026789](assets/image-20261124225026789.png)

![image-20261124225038299](assets/image-20261124225038299.png)

**坑点提醒**：

- 如果 `echo 131 > export` 报错 `Device or resource busy`，说明这个引脚被其他驱动占用了（比如系统自带驱动）。
- 重启后，GPIO状态会复位，需要重新导出。

### 方式二：LED 子系统（设备树配置 + sysfs）

```C
   硬件                  设备树(.dts)                内核驱动             用户可见
┌─────────┐   ┌──────────────────────┐   ┌────────────────┐   ┌──────────────────────┐
│ GPIO5_3 │──▶│ leds { user_led {...}}│──▶│ leds-gpio.c    │──▶│ /sys/class/leds/      │
│ 接一颗灯 │   │ compatible="gpio-leds"│   │ 注册成LED设备    │   │  user_led/           │
└─────────┘   └──────────────────────┘   └────────────────┘   │   ├ brightness       │
                                                              │   ├ trigger          │
                                                              │   └ delay_on/off     │
                                                              └──────────────────────┘

```

一句话：**设备树告诉内核 “这块板子上有颗灯、接在哪个脚、什么极性”；内核驱动把它变成一个标准 LED 设备；然后你只写文件就行，连寄存器都不用碰。**

把“手动点灯”升级成由内核托管灯的亮灭

之前 `ls /sys/class/leds/` 只看到了 `mmc0::`，这是因为内核不知道板子上有个LED连在GPIO5_3上。我们需要在设备树里告诉它。

![45e44a5a-ab22-4118-8c1f-ca86a8119432](assets/45e44a5a-ab22-4118-8c1f-ca86a8119432-1795608565853-4.png)

设备树（DTS）是什么：一个硬件说明书

| 问题               | 答案                                                         |
| :----------------- | :----------------------------------------------------------- |
| 为什么要它？       | 一个 ARM 内核镜像要能启动几百种开发板，板级信息不能写死在 C 代码里（以前是 `arch/arm/mach-xxx/board-xxx.c` 一大堆） |
| 它是什么？         | 一份纯文本的硬件描述文件，节点树结构，每个节点描述一个设备   |
| 怎么用？           | `.dts`（板级） + `.dtsi`（SoC 公共部分，被 include） → `dtc` 编译 → `.dtb` 二进制 → 由 uboot 加载后传给内核 |
| 内核拿到后干什么？ | 把每个节点变成 `device`，再拿节点的 `compatible` 字符串去和驱动的 `of_match_table` 做**字符串匹配**，匹配上就 probe |

**1. 修改设备树（DTS文件）**

改之前先备份一下，防止万一改错了一个标点符号，板子可能就开不了机了

![image-20261125202021962](assets/image-20261125202021962.png)

打开 `100ask_imx6ull-14x14.dts`，在根节点下添加：

```C
/ {										// 这个是根节点，不用动
    leds {                                  // 节点名，随便起，只是内核在解析的时候看到这个就知道里面装的全是LED设备，不影响功能
        compatible = "gpio-leds";           // 相亲条件：必须精确等于这个字符串
                                            // 对应驱动 drivers/leds/leds-gpio.c
        								// Linux 内核启动时，会拿着这个字符串去驱动库里找匹配的驱动。
        							// gpio-leds 对应的是内核源码里自带的 drivers/leds/leds-gpio.c 驱动。只要匹配上了，内核就会自动接管这颗灯

        user_led {                          // 子节点，一个真实的设备子节点 = 代表板子上的一颗具体的灯
            label = "user_led";             // ★ sysfs 里的目录名就是它！
                                            // 不写的话会自动拼成 "设备名:颜色:功能"
                                            // 就会看到那种 "xxx::" 的怪名字,如上面查看到的mmc0::这种

            gpios = <&gpio5 3 GPIO_ACTIVE_LOW>;  // 三要素：哪个控制器、第几号脚、极性
                                                 // &gpio5 是 phandle，指向 SoC dtsi 里的，告诉内核，这颗灯接在哪个 GPIO 控制器上（& 符号代表引用，指向底层 dtsi 里定义的第 5 组 GPIO 控制器）
                                                 // gpio5 控制器节点
                                                 // 3 就是 GPIO5_IO03，代表组内的第 3 号引脚（也就是我们之前查原理图确认的 GPIO5_3）
            								 // GPIO_ACTIVE_LOW：这是极性设置（低电平有效），因为硬件是GPIO在负极，输出0亮，加上这个词后，内核底层的驱动会自动帮你把逻辑反转过来，也就是在sysfs里“echo 1 > brightness"，驱动底层会自动向引脚输出0（低电平）从而把灯点亮

            linux,default-trigger = "none"; // 开机默认用哪个触发器，"none"=不自动，纯手动
                                            // 想让开机就闪心跳，把none改成 "heartbeat"，这就叫触发器

            default-state = "off";          // 开机默认亮还是灭：on（开机亮） / off（开机灭） / keep(保持uboot启动时的状态)
            // status = "okay";             // 默认就是okay，一般不写
        };
    };
```

（`GPIO_ACTIVE_LOW` 是个宏，在内核中定义，表示极性反转。）

**2. 重新编译设备树**

切换到book@100ask:~/100ask_imx6ull-sdk/Linux-4.9.88$此目录下指向下列命令

```shell
make dtbs # 指示系统调用编译器，把你修改过的 .dts（设备树源码）编译打包成开发板能认的 .dtb（二进制设备树）文件。
```

因为 `make` 必须在包含**总规则（Makefile）**的**源码根目录**才能正确运行。它需要依靠顶层的环境变量和配置来指挥全局，再一层层把命令传递给底层的 `dts` 目录去编译。在子目录里直接 `make` 会找不到必要的配置而报错。

![image-20261125204458625](assets/image-20261125204458625.png)

把生成的 `.dtb` 文件（路径：~/100ask_imx6ull-sdk/Linux-4.9.88/arch/arm/boot/dts/100ask_imx6ull-14x14.dtb）拷贝到开发板的 `/boot` 目录（不同板子路径可能不同，需看具体手册）

![image-20261125205152936](assets/image-20261125205152936.png)

![image-20261125205229014](assets/image-20261125205229014.png)

**3. 重启板子后操作**

![image-20261125212053950](assets/image-20261125212053950.png)

发现并没有找到刚才我们创建的user_led，看一下原来的设备树发现，写了两个 `leds { ... }` 节点

第 18 行：你自己加的 `leds { ... }`，里面是 `user_led`。   G

第 113 行：**原厂代码里本来就有一个 `leds { ... }`**，里面有个叫 `cpu` 的灯（也用了 GPIO5_3），并且它的 `status = "disabled";`（被禁用了）。

所以不用自己创建了，直接把上面的删除了，然后将原来这里有个 status = "disabled"; 把它删掉或者改成 okay

![image-20261125212418293](assets/image-20261125212418293.png)

继续执行make dtbs和scp命令传到开发板中，然后重启开发板查看

注意他的命名是cpu

`/sys/class/leds/cpu/` 里每个文件是什么

| 文件             | 权限 | 读出来是啥                           | 写进去干啥      | 坑                                                   |
| :--------------- | :--- | :----------------------------------- | :-------------- | :--------------------------------------------------- |
| `brightness`     | rw   | 当前亮度，0~max                      | 写 0/1 控制亮灭 | 触发器在跑时写它会被立刻覆盖，先 `echo none`         |
| `max_brightness` | r    | 最大值，**GPIO LED 恒为 1**          | 不可写          | 所以它是 “开关灯”，不是 “调光灯”。想要呼吸灯得上 PWM |
| `trigger`        | rw   | 支持的触发器列表，`[xxx]` 是当前用的 | 写名字切换      | 名字写错会返回 Invalid argument                      |
| `delay_on`       | rw   | 亮多久（毫秒）                       | 写数字          | 只在 timer 触发器下有意义                            |
| `delay_off`      | rw   | 灭多久（毫秒）                       | 写数字          | 同上                                                 |
| `uevent`         | r    | 设备信息                             | —               | udev 用的，别管                                      |

![image-20261125213217872](assets/image-20261125213217872.png)

可以发现，这里输入1是亮，0是灭：因为用的接口不同

**裸 GPIO 接口（`/sys/class/gpio/`）**：直连硬件。你写 `0`，硬件就输出低电平，灯亮（底层没有翻译）。

**LED 子系统（`/sys/class/leds/`）**：有内核驱动。设备树里的 `GPIO_ACTIVE_LOW` 让驱动帮你做了**逻辑反转**。

```C
  你的操作(逻辑层)          LED子系统             gpiolib            物理引脚       灯
 ─────────────────────────────────────────────────────────────────────────────────
  echo 1 > brightness  →  brightness=1  →  gpiod_set_value(1)  →  输出低电平 0  →  亮 🔆
  echo 0 > brightness  →  brightness=0  →  gpiod_set_value(0)  →  输出高电平 1  →  灭 ⚫
                                            ↑
                                    这里根据 flag 做了取反
```

如果把触发器改成心跳模式的话，LED会有闪烁的效果

![image-20261125213645685](assets/image-20261125213645685.png)

把触发器设置计时模式，按照设置的时间闪烁

![image-20261125215125790](assets/image-20261125215125790.png)

**注意：如果把状态设置成okay之后，上一个直接通过GPIO操作灯亮灭的情况就不适用了，因为资源被占用了， 会报错：-bash: echo: write error: Device or resource busy。**

当设备树里的 `status = "okay";` 生效后，LED 驱动在开机时就会把这个引脚（GPIO5_3）**死死占住**。

此时你再去 `/sys/class/gpio` 里执行 `echo 131 > export`，系统就会报 `Device or resource busy`（设备忙），因为你不能跟内核驱动抢同一个引脚。





### 方式三：libgpiod 工具（现代标准方案）

**前提**：把方式二里设备树中的 `leds { ... }` 节点状态改回 `disabled`，重新编译 `dtb` 并重启，确保引脚未被其他驱动占用。

**sysfs 这种老接口在 Linux 4.8 之后被认为是过时的，新版内核逐渐使用 `libgpiod`。它通过 `/dev/gpiochipN` 字符设备操作。**

#### 为什么我们需要 libgpiod？

**libgpiod 出来是解决什么问题的？**

`/sys/class/gpio` 那套（`echo 131 > export`）在 Linux 4.8 之后被标为 deprecated，原因是它有一堆硬伤：

| sysfs gpio 的问题                    | 具体表现                                                     |
| :----------------------------------- | :----------------------------------------------------------- |
| **要用全局编号**                     | GPIO5_3 要算成 `base(128) + 3 = 131`，base 随内核变，换个板子编号就变 |
| **没有所有权**                       | A 进程设成输出，B 进程毫不知情地又改，互相踩                 |
| **多引脚不原子**                     | 想同时翻转两个脚，只能一个一个 echo，中间有时间缝隙（竞态）  |
| **没有事件支持**                     | 中断 / 边沿检测基本不可用                                    |
| **一次操作要 open/write/close 多次** | 频繁点灯时开销大                                             |

#### 懂 libgpiod 之前必须跨过的三道门

**第 1 层：硬件 —— 为什么这颗灯是 “低电平亮”**

GPIO 是**General Purpose Input/Output**，通用输入输出。一个引脚可以扮演三种角色：

| 角色                 | 干什么                            | 例子           |
| :------------------- | :-------------------------------- | :------------- |
| 输出（output）       | 我决定它是高还是低                | 点灯、拉继电器 |
| 输入（input）        | 我读它是高还是低                  | 按键、传感器   |
| 复用（alt function） | 它不当 GPIO 了，去当 UART/I2C/PWM | 串口、屏幕背光 |

**同一个物理引脚，同一时刻只能被其中一个角色使用。** 这是理解后面所有内容的基石。

为什么 0 = 亮

这颗 LED 的电路是这么接的：

```c
      VCC (3.3V)
         │
        ┌┴┐  限流电阻
        │ │
        └┬┘
         │
        ─┴─  LED（三角形是阳极，横线是阴极）
         │
         ▼
     GPIO5_3  ──── 拉低(0) → 有电流通路 → 亮 🔆
                   拉高(1) → 两端都是 3.3V → 没电流 → 灭 ⚫

```

**结论：这颗灯的 “物理语义” 天生是反的 —— 0 才亮。**

> 记下这句话，后面每次看到 “1 是亮还是灭” 的疑惑，都回来对一遍：
>
> - **物理层**：0 = 亮
> - **leds 子系统层**：1 = 亮（因为设备树里写了 `GPIO_ACTIVE_LOW`，内核帮忙翻转了）
> - **libgpiod 层**：0 = 亮（直接写物理电平，不翻转）

**第 2 层：名字 —— `GPIO5_3` 这一个脚有五套叫法**

初学者最晕的就是这个。同一个引脚，在不同地方叫不同名字：

| 场合                  | 叫法                                 | 怎么读                                   |
| :-------------------- | :----------------------------------- | :--------------------------------------- |
| **数据手册**          | `GPIO5_IO03`                         | 第 5 组 GPIO 控制器的第 3 号             |
| **芯片引脚名**        | `SNVS_TAMPER3`                       | 这个 pad 的物理名（i.MX6ULL 特有）       |
| **设备树宏**          | `MX6UL_PAD_SNVS_TAMPER3__GPIO5_IO03` | 双下划线左边 = 物理 pad，右边 = 目标功能 |
| **设备树 gpios 属性** | `<&gpio5 3>`                         | 控制器 + 偏移号                          |
| **内核全局编号**      | `131`                                | 给老 sysfs 用的，`(5-1)*32 + 3`          |
| **libgpiod**          | `gpiochip4` 的 `line 3`              | 芯片 + 偏移号                            |

三层结构图

```c
  SoC(整颗芯片)内部集成了5个GPIO控制器
   ├── GPIO1 控制器（32个脚）→ 全局号 0~31   → gpiochip0
   ├── GPIO2 控制器（32个脚）→ 全局号 32~63  → gpiochip1
   ├── GPIO3 控制器（32个脚）→ 全局号 64~95  → gpiochip2
   ├── GPIO4 控制器（32个脚）→ 全局号 96~127 → gpiochip3
   └── GPIO5 控制器（32个脚）→ 全局号 128~159 → gpiochip4   ★ 你的灯在这
           └── 第 3 号脚 = GPIO5_IO03 = 全局 131 = gpiochip4 的 line 3
```

顺带一个硬核小知识

`MX6UL_PAD_SNVS_TAMPER3__GPIO5_IO03` 这个宏，本质是往 IOMUXC 寄存器写一个值：**把 MUX_MODE 设成 5（ALT5=GPIO）**。i.MX6 系列里 GPIO 功能固定在 ALT5。所以你在设备树里看到这个宏，心里翻译成一句人话：“**把这个 pad 切成 GPIO 模式**”。

**第 3 层：所有权 —— 一个引脚只能有一个 “主人”**

一个引脚从 “芯片上的金属块” 变成 “能被操作的东西”，要过两道设置：

```c
   物理 pad
      │
      ├─①  pinmux（IOMUXC 寄存器）：决定它是 GPIO 还是一根串口线
      │       由 pinctrl 子系统管，设备树里 pinctrl-0 指定的那组
      │
      └─②  所有权（gpiolib）：被某个"消费者(consumer)"申请走
              由 gpiod_get() / gpiod_request() 完成
              谁申请走，别人就拿不到，会返回 EBUSY
```

谁能当主人

| 主人                         | 怎么申请的                                     | 你在哪能看到                       |
| :--------------------------- | :--------------------------------------------- | :--------------------------------- |
| `gpio-leds` 驱动             | 设备树 `leds` 节点 → 驱动 probe 时 `gpiod_get` | `gpioinfo` 里 consumer 写 `"leds"` |
| `gpio-keys` 驱动（按键）     | 设备树 `gpio-keys` 节点                        | `"gpio-keys"`                      |
| 某个内核驱动（网卡复位脚等） | 各驱动自己申请                                 | 驱动名字                           |
| **你的用户态程序**           | `gpiod_line_request_*` / `echo N > export`     | 你传的 consumer 名字               |

撞墙的完整因果链

```C
把 leds 节点 status 改成 okay
        ↓
gpio-leds 驱动 probe → gpiod_get(GPIO5_3) → 占住
        ↓
现在用 libgpiod 去 gpiod_line_request_output(GPIO5_3)
        ↓
返回 -1，errno = EBUSY "Device or resource busy"
        ↓
你以为是命令写错了，其实是"这个脚已经有主人了"
```

**一句面试金句：Linux 里 GPIO 是 “资源”，不是 “变量”。申请不到就是申请不到，不会排队、不会抢占。**

怎么一眼看出主人是谁

```shell
cat /sys/kernel/debug/gpio # 可以查看当前 Linux 内核中所有 GPIO 控制器（gpiochip）的状态，以及已经被申请（占用）的 GPIO 引脚。
```

![image-20261126193507210](assets/image-20261126193507210.png)

内核里只有**一个老板**在真正操作寄存器，叫 `gpiolib`。它对外开了三个窗口，供不同时代、不同需求的程序使用：

```c
                        ┌──────────────────────────────┐
                        │        内核 gpiolib           │
                        │  gpiod_request / gpiod_set    │
                        └───────────┬──────────────────┘
            ┌───────────────────────┼──────────────────────────┐
            │                       │                          │
   窗口①  /sys/class/gpio     窗口② /sys/class/leds      窗口③ /dev/gpiochipN
   （2008 年）                （2008 年，内核驱动内部用）    （2016 年 4.8 起）
   export / direction / value   brightness / trigger        ioctl
   已 deprecated ⚠️             工程首选 ✅                 现代标准 ✅
```

**以现在的板子状况是：**

- ① sysfs 能用，但老了，别写进项目
- ② leds 完美可用，已经实现了
- ③ libgpiod **只能用 1.x 版本**，2.x 装的库在上面跑会 `ENOTTY`![image-20261127143014715](assets/image-20261127143014715.png)

#### libgpiod 是什么 —— 一个库 + 一堆工具

很多人以为 libgpiod 是个 “命令”，其实它是**两样东西**：

- **库（`.so` 文件）**：C 语言程序用它
- **工具集（`gpiodetect` 等）**：给人临时敲命令测试用的

```C
libgpiod（一个开源项目）
 ├── libgpiod.so      ← C 语言库，你的程序链接它
 └── gpiod 工具集      ← 命令行程序，给你临时验证硬件用的
      ├── gpiodetect   我看有哪些 chip
      ├── gpioinfo     看这个 chip 每根线什么状态
      ├── gpioset      设电平（输出）
      ├── gpioget      读电平（输入）
      └── gpiomon      监听电平变化（相当于中断）
```

四个核心概念（一定要分清）

| 概念                   | 含义                                                         | 你的例子里                    |
| :--------------------- | :----------------------------------------------------------- | :---------------------------- |
| **chip（芯片）**       | 一颗 SoC 里的一个 GPIO 控制器（如 `gpiochip4`），对应 `/dev/gpiochipN` 设备文件 | `gpiochip4`（= GPIO5 控制器） |
| **line（线）**         | 芯片上的一根引脚（如 `line 3`）                              | 第 3 号那根                   |
| **offset（偏移）**     | 这根线在芯片内的下标（从 0 开始）                            | `3`                           |
| **consumer（消费者）** | 申请这根线时填写的“名字”（比如填 `"my_led"`），用于在系统里登记归属，出问题了一查就知道是谁占的 | `"led"`                       |

**注意：libgpiod 里没有 “全局编号 131” 这个概念了**，只有 `chip + offset`。这比 sysfs 的 131 好记多了，也是它取代 sysfs 的原因之一。

**⚠️ 踩坑记录：关于编译命令行工具**
起初我试图通过 Buildroot 编译 `gpiodetect` 等工具，但遇到了极大困难：

1. 系统默认编译带了 `--disable-tools` 参数，只生成了库，没生成工具。
2. 手动改 `libgpiod.mk` 删掉该参数并 `make libgpiod-dirclean` 后重新编译，依然没生成。
3. 手动进入源码目录 `./configure` 交叉编译时，遇到了 `undefined reference to 'rpl_malloc'` 的经典报错。

**结论**：作为开发者，没必要死磕命令行工具。在实际项目中，直接写 C 语言代码才是正道。

一次完整的 “借还” 流程

```C
① gpiod_chip_open("/dev/gpiochip4")     打开仓库
        ↓
② gpiod_chip_get_line(chip, 3)          找到第 3 号货位
        ↓
③ gpiod_line_request_output(line,       登记认领：名字"led"，方向输出，初始高电平
                            "led", 1)    ★ 这一步成功 = 拿到所有权
        ↓
④ gpiod_line_set_value(line, 0)         开始干活：拉低 → 亮
        ↓
⑤ gpiod_line_release(line)              放手
        ↓
⑥ gpiod_chip_close(chip)                关仓库
```

**③ 是唯一会失败在 EBUSY 的一步。** 所有的 “点不亮”，90% 卡在 ③。

#### 核心实操：编写 C 语言程序点亮 LED

```c
#include <stdio.h>
// libgpiod库的主头文件，它不是标准C库头文件（不是glibc自带的），也不是内核文件
// 是用户空间库libgpio对外暴露的API声明，专门用来操作Linux /dev/gpiochip*字符设备（新版GPIO子系统）
// 里面放了啥？
// 结构体声明：struct gpiod_chip/struct gpiod_line(V1版本)
// 就是下面调用的函数，如gpiod_chip_open，gpiod_chip_get_line和gpiod_line_release等
#include <gpiod.h>
#include <unistd.h>

int main(){

        // 1.打开gpio芯片（仓库）
        // "/dev/gpiochip4"：内核生成的字符设备文件，代表一个 GPIO 控制器（gpiochip）
        // gpiod_chip_open函数就是打开这个控制器，范围结构体句柄，后续拿这个句柄取引脚
        // chip就是这个GPIO控制器仓库的指针
        struct gpiod_chip *chip = gpiod_chip_open("/dev/gpiochip4");
        if(!chip){
                perror("打开gpiochip4失败");
                return -1;
        }
        printf("①打开/dev/gpiochip4成功\n");

        // 2.获取第3号line位（货位）
        // chip：已经打开的gpiochip仓库句柄
        // gpiod_chip_get_line(chip, 3)：在这个芯片内部，拿到第 3 号 line 的引用（货位 3）
        // 返回值 struct gpiod_line *line：就是这条引脚的引用指针
        struct gpiod_line *line = gpiod_chip_get_line(chip,3);
        if(!line){
                perror("获取line3失败");
                gpiod_chip_close(chip);
                return -1;
        }
        printf("②获取line3成功\n");

        // 第二步只是拿到引用，还没有独占，还不能控制电平
        // 内核此时并没有把引脚分配给程序，别的程序照样可以申请这条line,真正抢所有权的是第三步
        // 3.申请为输出，标签为“led”,初始电平为1（高）
        // line:前面拿到的line引用
        // led:给这条占用打一个名字标签，用gpioinfo命令可以看到是谁占用了，方便调试
        // 申请失败的情况：这条line已经被别的驱动/程序占用，权限不足，line本身不存在等
        int ret = gpiod_line_request_output(line,"led",1);
        if(ret < 0){
                perror("申请line输出失败");
                gpiod_chip_close(chip);
                return -1;
        }
        printf("③申请line输出所有权成功，初始高电平\n");

        while(1){
                // 4.修改已经申请好的输出引脚电平,设置电平为0，拉低，点亮LED
                // line:已通过gpiod_line_request_output申领成功的引脚
                // 0 --- >   低电平   1   ---> 高电平
                // 失败的情况：这条line根本没有request成功，已经被释放，内核异常等
                // 这里是规范兜底，出错的时候，先释放line，再关闭chip，防止资源泄露
                ret = gpiod_line_set_value(line,0);
                if(ret < 0){
                        perror("设置低电平失败");
                        gpiod_line_release(line);
                        gpiod_chip_close(chip);
                        return -1;
                }
                printf("④输出0，LED灯点亮\n");

                // 保持2秒亮
                sleep(2);

                // 在设置1熄灭
                gpiod_line_set_value(line,1);
                printf("        输出 1，LED熄灭\n");

                // 保持2秒灭
                sleep(2);

        }

        // 5.释放line
        gpiod_line_release(line);
        printf("⑤释放line\n");

        // 6.关闭芯片
        gpiod_chip_close(chip);
        printf("⑥关闭chip,流程结束\n");

        return 0;
}

```

编译运行一下

![image-20261127201021644](assets/image-20261127201021644.png)

有点长，因为它把**“用哪个编译器”**、**“编译哪个文件”**、**“去哪里找头文件”**、**“去哪里找库文件”**全部写在一行里了。因为你是**交叉编译**（在电脑上给开发板造程序），系统默认不知道工具在哪，必须把所有的“家底”都交代清楚

解释一下

**`/home/book/.../arm-buildroot-linux-gnueabihf-gcc`**
👉 **用哪个编译器**。咱们不用电脑自带的 `gcc`，而是用百问网 Buildroot 里专门给 ARM 开发板用的交叉编译器。

**`led_gpiod_v1.c -o led_gpiod_v1`**
👉 **输入和输出**。把 `led_gpiod_v1.c` 这个源码，编译成名叫 `led_gpiod_v1` 的执行程序。

**`-I /home/book/.../sysroot/usr/include`**
👉 **去哪找头文件**（大写 `I`）。你的代码里有 `#include <gpiod.h>`，电脑系统里默认没有这个文件，我们必须告诉编译器去 Buildroot 的目录里找。

**`-L /home/book/.../sysroot/usr/lib`**
👉 **去哪找库文件**（大写 `L`）。告诉编译器，链接的时候去这个目录下找库。

**`-lgpiod`**
👉 **链接哪个库**（小写 `l`）。告诉编译器，去刚才那个目录里，把名为 `libgpiod.so` 的库连上。

为了后续方便，直接写个MakeFile

```makefile

# ==========================================
# 指定交叉编译器 (CC)
# 这是 Buildroot 编译出来的专门给 ARM 开发板用的编译器
# ==========================================
CC = arm-buildroot-linux-gnueabihf-gcc

# ==========================================
# 定义变量 SYSROOT，指向交叉编译器的系统根目录
# 这是整个 Makefile 最核心的变量！
# 它包含了开发板需要的基本头文件、库文件等（相当于一个小型的根文件系统）
# ==========================================
SYSROOT := /home/book/100ask_imx6ull-sdk/Buildroot_2020.02.x/output/host/arm-buildroot-linux-gnueabihf/sysroot

# ==========================================
# 编译参数 (CFLAGS)
# --sysroot 告诉编译器：在这个目录下找头文件
# 这样就能自动找到 gpiod.h 等第三方头文件，不用手动写 -I
# += 表示追加
# ==========================================
CFLAGS  += --sysroot=$(SYSROOT)

# ==========================================
# 链接参数 (LDFLAGS)
# --sysroot 告诉链接器：在这个目录下找库文件
# 这样就能自动找到 libgpiod.so 等库，不用手动写 -L
# ==========================================
LDFLAGS += --sysroot=$(SYSROOT)

# ==========================================
# 库链接参数 (LDLIBS)
# -lgpiod 告诉链接器：把 libgpiod.so 这个库连上
# 注意：-l 后面跟的是库名，不用写 lib 前缀和 .so 后缀
# ==========================================
LDLIBS  += -lgpiod

# ==========================================
# 目标规则 (Target)
# 语法：目标文件 : 依赖文件
# 意思是：要把 led_gpiod_v1.c 编译成 led_gpiod_v1
# ==========================================
led_gpiod_v1: led_gpiod_v1.c
# ==========================================
# 实际执行的编译命令
# $(CC)      -> 展开成交叉编译器
# $^         -> 代表所有依赖文件 (也就是 led_gpiod_v1.c)
# -o $@      -> $@ 代表目标文件 (也就是 led_gpiod_v1)，-o 指定输出名字
# $(CFLAGS)  -> 展开成 --sysroot=...
# $(LDFLAGS) -> 展开成 --sysroot=...
# $(LDLIBS)  -> 展开成 -lgpiod
# 注意：这行命令的最前面必须是一个 Tab 键，不能用空格！
# ==========================================
        $(CC) $^ -o $@ $(CFLAGS) $(LDFLAGS) $(LDLIBS)

# ==========================================
# 清理规则 (Clean)
# 敲 make clean 会执行下面的命令，删除生成的可执行文件
# 方便重新编译时从头开始
# ==========================================
clean:
        rm -f led_gpiod_v1
```

![image-20261127202447921](assets/image-20261127202447921.png)

上传到板子的根目录下后运行即可实现定时灯的效果了

### 补充几个知识

#### `compatible` —— 相亲时的“择偶标准”

- **它在哪**：写在**设备树（`.dts`）**里，属于硬件节点的描述。
- **它长啥样**：比如上面笔记里写的 `compatible = "gpio-leds";` 或者 `compatible = "100ask,my_led";`。
- **它起什么作用**：内核在启动时，会遍历设备树上的每一个硬件节点。当看到 `compatible` 属性时，它就会去内核的所有驱动里问：“谁家的驱动能匹配这个字符串？”
- **通俗理解**：硬件（设备树）贴出了一张“征婚启事”：**“我的型号是 `100ask,my_led`，谁有对应的驱动来接管我？”**

#### `probe` —— 相亲成功后的“见面登记”

- **它在哪**：写在**驱动程序（`.c` 文件）**里，是一个特定的函数（比如 `static int my_led_probe(struct platform_device *pdev)`）。
- **它长啥样**：驱动里通常会定义一个 `of_device_id` 数组，里面写了驱动支持的 `compatible` 列表（比如 `.compatible = "100ask,my_led"`）。
- **它起什么作用**：当内核发现**设备树里的 `compatible`** 和 **驱动里的 `.compatible`** 字符串**一模一样**时，内核就会激动地大喊：“配对成功！”然后立刻去调用这个驱动里的 `probe` 函数。
- **通俗理解**：驱动工程师收到启事后一看：“这型号我熟啊！”于是他（内核）就赶紧安排驱动和硬件见个面（调用 `probe` 函数）。`probe` 函数里通常要做三件事：
- 1. **拿资源**：从设备树里获取引脚、中断号、寄存器地址等信息（用 `gpiod_get`、`platform_get_resource` 等函数）。
  2. **申请资源**：向内核申请 GPIO 使用权（`gpio_request`）。
  3. **注册设备**：创建设备节点（比如 `/dev/my_led`），等待应用程序来调用。



### 方式四：写字符设备驱动（嵌入式驱动开发核心）

这就是真正的“驱动开发”了。要在内核里写一个模块，把 GPIO 包装成 `/dev/xxx` 设备文件。

用途：驱动学习、需要在内核做防抖、时序、中断、独占硬件；**普通点灯业务不推荐，libgpiod 更简单**。

整体链路： 设备树 → platform 驱动匹配 → 内核获取 gpio_desc → 注册字符设备 → 应用读写 `/dev/myled`

#### 为什么要学习方式四

**前三种方式的局限**：都是在“用户空间”（应用层）打转。哪怕你用 C 语言写 libgpiod，依然要遵循内核定下的规矩（比如必须调用 `gpiod_line_request_output`）。

**驱动开发的意义**：方式四是让你**自己写一个内核模块**，亲手接管这个引脚，并把它包装成一个设备文件（比如 `/dev/my_led`）。以后你写应用层的代码，只要 `open` 打开这个文件，往里 `write` 一个 `1` 或者 `0` 就能点灯。这才是嵌入式 Linux 开发最核心、最值钱的部分。

如

```C
int fd = open("/dev/my_led", O_WRONLY);
write(fd, "1", 1); // 往文件里写个1，灯就亮
```

内核里的驱动会接住这个 `write` 操作，再去调底层 GPIO 函数拉高/拉低电平。

#### 整体流程

1. 设备树dts增加了led节点
   - 告诉内核：这个节点对应哪一个GPIO，是否低电平点亮，兼容字符串compatible
2. 驱动代码：platform_driver
   - 内核根据compatible匹配这个驱动，执行probe函数
   - 在probe中从设备树取出gpio
   - 把gpio设置为输出
   - 注册字符设备，绑定file_operation(open,write,release)
3. 编译驱动
   - 做成.ko模块（动态加载），或者直接编译进内核
4. 板子上加载模块
   - insmod myled.ko，内核生成设备文件/dev/myled
5. 用户空间控制
   - echo 0 > /dev/myled或者C程序open后write

#### 配套设备树（dts）片段

在上面的dts里面添加如下代码，且将原来的leds下面的status改成disabled，或者直接删了leds目录（不建议）

```C
myled {
    compatible = "imx6ull,myled";
    led-gpios = <&gpio5 3 GPIO_ACTIVE_LOW>;
    status = "okay";
};
```

![image-20261128220015870](assets/image-20261128220015870.png)

忘了看一下方法2重新编译传到开发板中并重启开发板

![image-20261128221424225](assets/image-20261128221424225.png)

解释：

- compatible = “imx6ull,myled"：驱动匹配关键词，驱动代码里要写一模一样的
- led-gpios：属性名，驱动里面读取这个属性拿到gpio
- &gpio5 3：即GPIO5_IO03
- GPIO_ACTIVE_LOW：写入0---灯亮，写入1---灯没，和硬件原图要保持一致

#### 完整驱动代码

```c
#include <linux/module.h> // 任何内核模块都必须包含，提供MODULE_LICENSE宏
#include <linux/platform_device.h> // 平台设备驱动框架（用于和设备树匹配）
#include <linux/fs.h> // 文件系统相关，包含file_operations结构体
#include <linux/gpio/consumer.h> // GPIO消费者接口（即gpiod_系列函数）
#include <linux/uaccess.h> // 提供copy_from_user等函数，用于内核与用户空间的数据交互
#include <linux/cdev.h>

// 全局变量，这些变量在驱动的整个生命周期内都存在
static dev_t devno; // 设备号（包含主设备号和次设备号）
static struct cdev myled_cdev; // 字符设备结构体，代表我们注册的字符设备
static struct class *myled_class; // 设备类，用在/sys/class下自动创建设备节点（比如/dev/myled）
static struct gpio_desc *led_gpiod; // GPIO描述符指针，用于指向我们从设备树获取的LED引脚

// 文件操作函数集：当用户空间操作 /dev/myled 时，内核会调用这里面对应的函数

/*
 * myled_write: 当应用程序调用 write(/dev/myled, ...) 时触发
 * @file: 文件指针
 * @buf: 用户空间传进来的数据缓冲区（用户空间的地址，内核不能直接读！）
 * @count: 用户请求写入的字节数
 * @ppos: 文件偏移量（这里用不到）
 * 返回值：成功返回写入的字节数，失败返回负的错误码
 */
static ssize_t myled_write(struct file *file,const char __user *buf,size_t count,loff_t *ppos){
    // 规定一次只能写一个字符（'0'或者'1'），多写少写都不行
    char val;// 用于存放从用户空间拷贝过来的那个字符
    // 最核心的一步：把数据从用户空间拷贝到内核空间
    // 绝对不能直接读buf，因为用户空间内存不受内核信任
    if(copy_from_user(&val,buf,1)){
        return -EFAULT; // EFAULT 意思是 Bad address（错误的地址）
    }
    // 根据用户传进来的字符，控制GPIO电平
    if(val == '0'){
        // 因为设备树里写了GPIO_ACTIVELOW(低电平有效)
        // gpio_set_value会自动处理极性，传入0意味着逻辑低，物理上会输出高电平（灭灯）
        gpiod_set_value(led_gpiod,0);
    }else if(val == '1'){
        // 传入1代表着逻辑高，物理上会输出低电平（亮灯）
        gpiod_set_value(led_gpiod,1);
    }
    // 告诉用户空间，你发来的这个1字节，我成功处理了
    return count;
}

/* 当应用程序调用 open("/dev/myled", ...) 时触发 */
static int myled_open(struct inode *inode, struct file *file)
{
    // 这里我们不需要做任何特殊的初始化工作，直接返回成功即可
    return 0;
}

/* 当应用程序调用 close("/dev/myled") 时触发 */
static int myled_release(struct inode *inode, struct file *file)
{
    return 0;
}

// 设置字符设备驱动的灵魂，把上面写的各个操作函数挂载到这个结构体上
// 内核在收到用户对/dev/myled的操作时，就是查这个表来决定调用哪个函数
static struct file_operations myled_fops = {
    .owner = THIS_MODULE, // 固定填THIS_MODULE，防止模块在使用时被卸载
    .open = myled_open, // 绑定open函数
    .write = myled_write, // 绑定write函数，也就是说在C程序使用write函数的时候会自动绑定到myled_write函数上进行操作
    .release = myled_release, // 绑定close函数
};

// 平台驱动核心函数：当设备树匹配成功后，内核自动调用 probe 函数

/*
 * myled_probe: 设备树里 compatible = "imx6ull,myled" 与驱动匹配时，此函数被内核调用
 * @pdev: 指向平台设备的指针（代表设备树里那个具体的 myled 节点）
 */
 static int myled_probe(struct platform_device *pdev){
    int ret;// 用于接收各种函数的返回值，判断是否出错
    // 【重要】从设备树节点中提取名为led的GPIO，并申请所有权
    // 第二个参数led对应设备树立的led-gpio属性（去掉-gpios后缀）
    // 第三个参数GPIO_OUT_HIGH表示申请成功后，立即把引脚设置为逻辑输出高（初始化状态）
    led_gpiod = devm_gpiod_get(&pdev->dev,"led",GPIOD_OUT_HIGH);
    if(IS_ERR(led_gpiod)){
        // 如果提取失败（比如引脚被别的驱动占用了），打印错误信息
        dev_err(&pdev->dev,"获取gpio失败\n");
        return PTR_ERR(led_gpiod);// 把错误码返回给内核
    }
    // 动态分配设备号（内核自动帮我们找空闲的主设备号，次设备号从0开始，分配1个）
    ret = alloc_chrdev_region(&devno,0,1,"myled");
    if (ret < 0)
        return ret; // 分配失败，直接返回错误码
    // 初始化cdev结构体，将它们与我们的文件操作函数集绑定
    cdev_init(&myled_cdev,&myled_fops);
    // 把字符设备添加到内核中，让系统知道有这么一个设备
    cdev_add(&myled_cdev,devno,1);
    // 创建设备类（会在/sys/class目录下生成myled_class目录）
    // 老式内核用class_create(THIS_MODULE,"myled_class"),新式内核要求使用class_create("myled_class")
    myled_class = class_create(THIS_MODULE,"myled_class");
    if(IS_ERR(myled_class)){
        // 如果创建失败，需要把之前申请的cdev和设备号都释放掉，避免资源泄露
        cdev_del(&myled_cdev);
        unregister_chrdev_region(devno,1);
        return PTR_ERR(myled_class);
    }
    // 在/dev目录下自动创建名为myled的设备节点
    // 这一操作依赖于udev/mdev机制，它们看到class和device的信息后会自动帮你mknod
    device_create(myled_class,NULL,devno,NULL,"myled");
    // 在系统日志里打印一句成功信息（可以用dmsg看到）
    dev_info(&pdev->dev,"myled probe ok\n");
    
    return 0;
 }

 /*
 * myled_remove: 当驱动被卸载（rmmod）或设备被拔出时，内核自动调用此函数
 */
 static void myled_remove(struct platform_device *pdev){
    // 清理顺序与probe中初始化的顺序正好相反（栈式清理）
    device_destroy(myled_class,devno);// 销毁设备节点
    class_destroy(myled_class);// 销毁设备类
    cdev_del(&myled_cdev);// 注销字符设备
    unregister_chrdev_region(devno,1);// 释放设备号
    // 注意：用devm_gpio_get申请的资源会被内核自动释放，不需要我们再手动调用gpiod_out
    dev_info(&pdev->dev,"myled remove\n");
 }

 // 驱动匹配与注册：告诉内核“我是谁”以及“我该跟谁匹配”
 /*
 * myled_of_match: 设备树匹配表
 * 内核在解析设备树时，如果发现某个节点的 compatible 字符串等于 "imx6ull,myled"，
 * 就会让这个驱动来接管这个设备，并执行 probe 函数。
 */
 static const struct of_device_id myled_of_match[] = {
    {.compatible = "imx6ull,myled"},// 这里的字符串必须与.dts文件里完全一致
    {} // 结束标记，必须留个空的
 };
 // 想模块系统声明这个匹配表，让depmod工具能找到它
 MODULE_DEVICE_TABLE(of,myled_of_match);

 /*
 * myled_driver: 平台驱动结构体，把驱动各要素组装在一起
 */
 static struct platform_driver myled_driver = {
    .probe = myled_probe,// 挂载prob函数
    .remove = myled_remove,// 挂载remove函数
    .driver = {
        .name = "myled_platform",// 驱动名字（内核外部使用）
        .of_match_table = myled_of_match,// 指定设备树匹配表
    },
 };

 // 宏：相当于在模块加载时，自动调用 platform_driver_register，
 // 模块卸载时自动调用 platform_driver_unregister
 module_platform_driver(myled_driver);

 // ============================================================================
 // 模块声明信息
 // ============================================================================
 MODULE_LICENSE("GPL");                    // 必须写 GPL，否则内核会“鄙视”你，很多接口用不了
 MODULE_AUTHOR("study");                   // 作者名字，随意写
 MODULE_DESCRIPTION("i.MX6ULL myled char driver"); // 模块描述，随便写
```

再来个Makefile专门用来编译内核模块（.ko）的

```makefile
# ============================================================================
# 目标模块定义：
# obj-m 表示将后面的 .c 文件编译成一个独立的模块（生成 .ko 文件）
# 注意：如果有多个 .c 文件（比如 myled.c 和 helper.c），可以写 obj-m += myled.o helper.o
# ============================================================================
obj-m += myled_drv.o

# ============================================================================
# 环境变量配置：指定内核源码路径和交叉编译工具
# ============================================================================
# 指向你的内核源码目录（必须是完整源码，且有编译过或配置过的，否则找不到 Makefile）
KERNELDIR := /home/book/100ask_imx6ull-sdk/Linux-4.9.88

# 交叉编译器的前缀（不用写 gcc，Make 会自动在后面拼上 gcc）
CROSS_COMPILE := arm-buildroot-linux-gnueabihf-

# 目标架构指定为 ARM（内核的 Makefile 需要知道这一点去加载对应的配置）
ARCH := arm

# ============================================================================
# 编译规则：这里的 PWD 环境变量代表当前 Makefile 所在的目录
# ============================================================================
all:
	# 解释：
	# -C $(KERNELDIR)：先切换到内核源码目录,使用那里的顶层 Makefile 和环境变量
	# M=$(PWD):告诉内核 Makefile，我们真正要编译的外部模块代码在当前的目录（$(PWD)）
	# modules：告诉内核 Makefile，我们这次的目标是编译模块
	# ARCH 和 CROSS_COMPILE：传递进去的参数，确保底层用的是 ARM 编译器
	# ⚠️ 警告：下面这一行行首必须是一个真实的 Tab 键，不能用空格！
	make -C $(KERNELDIR) M=$(PWD) modules ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE)

# ============================================================================
# 清理规则：删除编译产生的中间文件（.o、.mod.c、.ko 等）
# ============================================================================
clean:
	# 同样需要切换到内核源码目录，并清理当前目录的中间文件
	# ⚠️ 警告：下面这一行行首也必须是一个真实的 Tab 键，不能用空格！
	make -C $(KERNELDIR) M=$(PWD) clean
```

![image-20261128233632143](assets/image-20261128233632143.png)

这个报错其实是 Linux 内核版本更替导致的一个**极其经典的“历史遗留问题”**，在 **Linux 4.9 内核**中，`platform_driver` 结构体里的 `.remove` 成员，它的函数原型要求返回 `int`，并且参数是 `struct platform_device *pdev`。

打开 `myled_drv.c` 文件，找到 `myled_remove` 函数的定义（大概在第 100 行左右）：将void改成int并加个return 0；返回值

![image-20261128233811849](assets/image-20261128233811849.png)

编译成功，会有许多临时文件，只需要.ko文件即可，先make一下将.ko文件传到开发板中再make clean清理一下或者不管也没事

传到开发板

![image-20261128234159256](assets/image-20261128234159256.png)

在开发板中加载

![image-20261128234341157](assets/image-20261128234341157.png)

#### 使用命令控制LED亮灭

![image-20261128234432184](assets/image-20261128234432184.png)

成功显示了

卸载再试一下

![image-20261128234603361](assets/image-20261128234603361.png)

#### 使用C程序控制LED亮灭

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    int fd;
    int count = 1; // 默认执行 1 次

    // 1. 检查参数
    if (argc < 2) {
        printf("用法: %s <on|off|blink> [闪烁次数]\n", argv[0]);
        printf("示例: %s on          (点亮)\n", argv[0]);
        printf("示例: %s off         (熄灭)\n", argv[0]);
        printf("示例: %s blink 5     (闪烁5次)\n", argv[0]);
        return 1;
    }

    // 2. 打开设备
    fd = open("/dev/myled", O_WRONLY);
    if (fd < 0) {
        printf("错误: 无法打开 /dev/myled，请检查驱动是否加载 (insmod myled_drv.ko)\n");
        return 1;
    }

    // 3. 根据参数执行对应动作
    if (strcmp(argv[1], "on") == 0) {
        write(fd, "1", 1);
        printf("LED 已点亮\n");
        
    } else if (strcmp(argv[1], "off") == 0) {
        write(fd, "0", 1);
        printf("LED 已熄灭\n");
        
    } else if (strcmp(argv[1], "blink") == 0) {
        // 如果用户传了次数，就解析出来
        if (argc >= 3) {
            count = atoi(argv[2]); 
        }
        printf("LED 开始闪烁 %d 次...\n", count);
        
        for (int i = 0; i < count; i++) {
            write(fd, "1", 1); // 亮
            usleep(300000);    // 停顿 300 毫秒 (usleep单位是微秒)
            write(fd, "0", 1); // 灭
            usleep(300000);    // 停顿 300 毫秒
        }
        printf("闪烁结束\n");
        
    } else {
        printf("未知的参数: %s\n", argv[1]);
    }

    // 4. 关闭设备
    close(fd);
    return 0;
}

```

编译传到开发板

![image-20261129001727151](assets/image-20261129001727151.png)

在开发板中运行一下

![image-20261129001744522](assets/image-20261129001744522.png)

有效果

#### 重点API解释+坑点

1. **`devm_gpiod_get`** devm 系列：设备管理资源，remove 的时候自动释放 gpio，不容易内存泄漏，推荐优先用，替代手动 `gpiod_put`。 第二个参数 `led` 对应 dts 里 `led-gpios`。
2. **`gpiod_set_value`** 注意上下文：probe、write 这种可以睡眠的上下文没问题；如果是中断里面设置 GPIO，要用不能睡眠的版本。 同时注意 `GPIO_ACTIVE_LOW`，电平逻辑由设备树统一管理，驱动代码不需要硬翻转。
3. 字符设备两种写法对比
   - 老：`register_chrdev`，简单，但不方便管理主次设备号
   - 上面示例：`alloc_chrdev_region + cdev + class + device_create`，是现代内核标准写法，udev 自动创建设备节点。
4. **版本绑定大坑** 模块 `.ko` 必须和板子正在运行的内核版本、配置完全一致。内核升级，旧 ko 大概率加载失败。产品里如果要做这种驱动，一般直接编进内核。

#### 面试理解要点

- 设备树作用：硬件信息和驱动代码解耦，驱动不写死 GPIO 编号；换板只改 dts。
- platform 驱动：用于板上片内外设，依靠设备树匹配。
- 字符设备：对应用户态文件接口，open/read/write 回调就是系统调用的入口。
- 适用边界：如果只是点灯，libgpiod 应用代码更轻；如果硬件需要内核侧做逻辑（比如按键中断、硬件限流保护、时序严格），才适合写这种驱动。

​	

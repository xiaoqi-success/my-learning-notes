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

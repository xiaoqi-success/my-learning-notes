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

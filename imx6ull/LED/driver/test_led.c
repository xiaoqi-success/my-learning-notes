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

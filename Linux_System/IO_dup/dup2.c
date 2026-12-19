#include<unistd.h>
#include <stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>

int main(int argc, char const *argv[])
{

    // 备份一下原始的标准输出（终端）
    int original_stdout = dup(STDOUT_FILENO);
    printf("备份的 stdout 副本 fd 是: %d（原 STDOUT_FILENO=1）\n", original_stdout);

    // 打开一个文件
    int fd = open("output.txt",O_RDWR | O_CREAT | O_TRUNC,0664);
    if(fd == -1){
        perror("创建文件失败");
        exit(EXIT_FAILURE);
    }
    printf("创建文件成功，文件描述符为: %d\n", fd);

    // 使用 dup2 将 stdout（1）标准输出重定向到 fd
    // 也就是标准输出STDOUT_FILENO现在指向的是output.txt这个文件的文件描述符而不是标准输出设备（通常是终端）了
    fflush(stdout);           // 重定向前，先把之前输出刷到终端
    if (dup2(fd, STDOUT_FILENO) == -1) {
        perror("dup2失败");
        exit(EXIT_FAILURE);
    }

    // 现在 printf 会写入 output.txt 而不是终端
    printf("这行文字会被写入 output.txt\n");
    printf("STDOUT_FILENO 现在指向文件描述符 %d\n", STDOUT_FILENO);

    // 关闭原始文件描述符
    close(fd);
    printf("即使 fd 被关闭，STDOUT_FILENO 仍然有效，因为指向的是同一个文件\n");
    printf("继续写入文件...\n");

    fflush(stdout);           // 恢复前，把文件内容刷出去

    // 恢复原来的标准输出到终端
    dup2(original_stdout, STDOUT_FILENO);

    printf("恢复成功！这行文字又显示在终端了\n");
    
    return 0;
}

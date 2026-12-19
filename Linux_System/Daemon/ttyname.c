#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char const *argv[])
{
    
    // fd指向的是一个普通文件而不是终端设备
    int fd = open("ttyname.txt",O_CREAT | O_RDWR,0644);
    if(fd == -1){
        perror("open error");
        exit(EXIT_FAILURE);
    }

    // 用 dup2(fd, 0/1/2) 把标准输入、标准输出、标准错误全部重定向到普通文件 ttyname.txt，然后调用 ttyname 查看各 fd 关联的终端名
    dup2(fd,0);
    dup2(fd,1);
    dup2(fd,2);

    const char *t = ttyname(fd);
    printf("fd STDIN_FILENO :%s\n",ttyname(STDIN_FILENO));

    printf("fd STDOUT_FILENO :%s\n",ttyname(STDOUT_FILENO));
    // 和下面等价
    // printf("fd 1 :%s\n",ttyname(1));

    printf("fd STDERR_FILENO :%s\n",ttyname(STDERR_FILENO));

    printf("open ttyname.txt fd :%s\n", t ? t : "(not a tty)");

    // 重定向到文件后输出会先攒在内存里，fflush 就是强制把它立刻写进文件
    fflush(NULL);

    return 0;
}

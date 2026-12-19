#include<unistd.h>
#include <stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<fcntl.h>

int main(int argc, char const *argv[])
{
    char write_msg[] = "测试内容 ";
    char read_msg[1024] = {0};
    int fd = open("test_dup.txt",O_RDWR | O_CREAT | O_TRUNC,0664);
    if(fd == -1){
        perror("文件创建失败");
        exit(EXIT_FAILURE);
    }
    int new_fd = dup(fd);
    if(new_fd == -1){
        perror("复制文件描述符失败");
        exit(EXIT_FAILURE);
    }

    printf("fd = %d\n",fd);
    printf("new_fd = %d\n",new_fd);

    // 使用fd和new_fd文件描述符看看是不是操作的同一个文件
    write(fd,write_msg,strlen(write_msg));
    write(new_fd,"使用新复制的文件描述符进行写内容",strlen("使用新复制的文件描述符进行写内容"));

    // 写过内容之后，文件指针移动到了最后，最后会读取不到，所以将文件指针移动到开头
    lseek(new_fd,0,SEEK_SET);

    // 参数3减去1的目的是为了给字符串留一个'\0'终止符
    ssize_t bytes_read = read(fd, read_msg, sizeof(read_msg) - 1);
    if (bytes_read == -1) {
        perror("读取失败");
    } else if (bytes_read == 0) {
        printf("读取到文件末尾\n");
    } else {
        // 确保字符串以\0结尾
        read_msg[bytes_read] = '\0';
        printf("成功读取 %ld 字节\n", bytes_read);
        printf("文件中的内容如下：%s\n", read_msg);
    }

    close(fd);
    close(new_fd);
    
    return 0;
}

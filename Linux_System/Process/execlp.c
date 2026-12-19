#include<unistd.h>
#include<stdio.h>
#include<stdlib.h>
#include <sys/types.h>

int main(int argc, char const *argv[])
{

    pid_t pid = fork();
    if(pid < 0){
        perror("fork创建子进程失败");
        exit(EXIT_FAILURE);
    }else if(pid > 0){
        // 父进程
        sleep(1);// 等待子进程执行
        printf("父进程：子进程已执行完成\n");
    }else{
        // 子进程
        printf("子进程开始执行ls命令...\n");
        // 调用execlp执行ls命令
        // "ls"        : 要查找的程序名（系统会在PATH中查找）
        // "ls"        : argv[0]，程序名本身，告诉被执行的程序 "你叫什么名字"，名字可以不是ls，其他的符合命名规范的都行
        // "-l"        : argv[1]，长格式显示
        // "-F"        : argv[2]，添加文件类型标识符
        // "-a"        : argv[3]，显示所有文件（包括隐藏文件）
        // NULL        : 参数列表结束标志
        execlp("ls","ls","-l","-F","-a",NULL);
        // 如果执行到这里，说明execlp调用失败了
        // 因为如果成功，进程会被ls程序替换，不会执行后面的代码
        perror("excelp 执行失败");
        exit(EXIT_FAILURE);
    }
    
    return 0;
}

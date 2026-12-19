#include<stdio.h>
#include<sys/types.h>
#include<unistd.h>
#include<stdlib.h>

int main(int argc, char const *argv[])
{

    printf("————————在创建子进程之前————————\n ");

    pid_t pid = fork();
    if(pid == -1){
        perror("fork失败");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        // 子进程
        printf("我是子进程，我的PID=%d，我的父进程PID=%d\n",getpid(),getppid());
    }else{
        // 父进程：如果pid大于0，返回的是创建的子进程的进程号，当前是父进程
        printf("我是父进程，PID=%d，创建了子进程PID=%d\n", getpid(), pid);
    }

    printf("————————在创建子进程之后————————\n ");
    
    return 0;
}

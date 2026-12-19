#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main(int argc, char const *argv[])
{
    
    pid_t pid = fork();
    if(pid == -1){
        perror("fork error");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        // 子进程
        printf("我是子进程，我的PID=%d，我的父进程PID=%d\n",getpid(),getppid());
        for(int i = 0;i < 5;i++){
            printf("子进程中i = %d\n",i);
            sleep(1);
        }
    }else{
        // 父进程：如果pid大于0，返回的是创建的子进程的进程号，当前是父进程
        printf("我是父进程，PID=%d，创建了子进程PID=%d\n", getpid(), pid);
        for(int j = 0;j < 5;j++){
            printf("父进程中j = %d\n",j);
            sleep(1);
        }
    }

    return 0;
}

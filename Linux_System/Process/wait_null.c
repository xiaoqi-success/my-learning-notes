#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char const *argv[])
{
    int i = 0;
    // 循环创建3个子进程
    for(i = 0;i < 3;i++){
        pid_t pid = fork();
        if(pid == 0){
            break;// 子进程退出循环
        }
    }
    if(i == 3){
        // 父进程
        while(1){
            printf("父进程pid=%d\n",getpid());
            pid_t ret = wait(NULL);// 死等，父进程阻塞等待所有子进程死亡
            if(ret == -1){
                break;// 没有子进程或者回收完了子进程返回-1
            }
            printf("子进程pid=%d已死\n",ret);
            sleep(10);
        }
    }else{
        // 子进程
        while(1){
            printf("子进程，pid=%d\n",getpid());
            sleep(20);
        }
    }
    
    return 0;// exit(0)
}

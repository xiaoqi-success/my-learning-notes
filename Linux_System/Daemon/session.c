#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/wait.h>

int main(int argc, char const *argv[])
{

    pid_t pid;
    if((pid = fork()) < 0){
        perror("fork failed");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        // 子进程
        printf("子进程初始状态:\n");
        printf("子进程：PID = %d,PPID = %d, PGID = %d, SID = %d\n", getpid(),getppid(), getpgid(0), getsid(0));
        // 检查子进程是否为组长
        if(getpid() == getpgid(0)){
            printf("警告：子进程是进程组组长，setsid()会失败！\n");
        }
        sleep(2);  // 让用户看到初始状态
        printf("\n调用setsid()...\n");
        pid_t sid = setsid();
        if(sid == -1){
            perror("setsid failed");
            printf("说明子进程是进程组组长，无法创建新会话\n");
        }else{
            printf("setsid()成功！新SID=%d\n", sid);
            printf("\n子进程新状态:\n");
            printf("PID=%d, PGID=%d, SID=%d\n", getpid(), getpgid(0), getsid(0));
            // 验证：PID应该等于PGID等于SID
            if(getpid() == getpgid(0) && getpid() == getsid(0)){
                printf("验证：进程同时是组长和会话首进程\n");
            }
            sleep(10);
            exit(EXIT_SUCCESS);
        }
    }else{
        // 父进程等待一下子进程显示初始状态
        sleep(1);
        printf("父进程：PID = %d,PPID = %d,PGID = %d,SID = %d\n",getpid(),getppid(),getpgid(0),getsid(0));
        wait(NULL);
    }

    
    return 0;	
}

#include <unistd.h>
#include <stdio.h>

int main(){

    pid_t pid,ppid,pgid;
    // 当前进程的进程id
    pid = getpid();
    printf("当前进程的ID为：%d\n",pid);
    // 当前进程的父进程id
    ppid = getppid();
    printf("当前进程的父进程ID为：%d\n",ppid);
    // 当前进程的进程组id
    pgid = getpgid(pid);
    printf("当前进程的进程组ID为：%d\n",pgid);
    
}
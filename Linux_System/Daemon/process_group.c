#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

// 打印调用它的那个进程的 PID、进程组 ID
void print_info(const char* name) {
    printf("%s: PID=%d, PGID=%d\n", name, getpid(), getpgrp());
}

int main(int argc, char const *argv[])
{

    print_info("父进程");
    // 创建第一个子进程
    pid_t child1 = fork();
    if (child1 == 0) {
        // 子进程1
        print_info("子进程1");
        sleep(3);  // 保持运行，让父进程能看到它
        exit(0);
    }
    // 创建第二个子进程
    pid_t child2 = fork();
    if(child2 == 0){
        // 子进程2
        print_info("子进程2");
        // 创建自己的进程组
        printf("子进程2创建自己的进程组...\n");
        setpgid(0,0);// 将自己设为新进程组的组长
        print_info("子进程2设置后");
        sleep(5);  // 保持运行更长时间
        exit(0);
    }

    sleep(1);// 父进程等待一下

    printf("\n=== 当前进程组状态 ===\n");
    printf("父进程PGID: %d\n", getpgrp());
    printf("子进程1PGID: %d\n", getpgid(child1));
    printf("子进程2PGID: %d\n", getpgid(child2));

    // 等待子进程
    wait(NULL);
    wait(NULL);
    
    return 0;
}

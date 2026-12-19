#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

int main() {
    pid_t child_pids[2];  // 记录两个子进程的PID
    int child_count = 2;
    int i;

    printf("父进程 PID=%d 开始\n", getpid());

    // 创建两个子进程
    for (i = 0; i < child_count; i++) {
        pid_t pid = fork();
        
        if (pid == -1) {
            perror("fork error");
            exit(1);
        } else if (pid == 0) {
            // 子进程
            printf("子进程 %d: PID=%d 启动\n", i+1, getpid());
            sleep((i+1) * 3);  // 不同时间退出
            printf("子进程 %d 结束\n", i+1);
            exit(i+1); // 子进程退出码
        } else {
            // 父进程记录PID
            child_pids[i] = pid;
            printf("父进程创建子进程 %d: PID=%d\n", i+1, pid);
        }
    }   // 父进程循环结束后 i=2；子进程在 pid==0 分支已 exit，不会到这里

    // 父进程：非阻塞等待指定子进程
    if (i == child_count) { // 只有父进程满足（i==2）；子进程不会执行到这里
        for (int j = 0; j < child_count; j++) {
            printf("\n等待子进程 %d (PID=%d)...\n", j+1, child_pids[j]);
            int attempts = 0;// 尝试次数
            do {
                pid_t wpid = waitpid(child_pids[j], NULL, WNOHANG);// 非阻塞等待指定子进程；WNOHANG 表示立即返回
                attempts++;
                if (wpid == 0) {    // 指定子进程还未结束，waitpid 立即返回 0
                    printf("  尝试 %d: 子进程还未结束\n", attempts);
                    sleep(1);
                } else if (wpid == child_pids[j]) {
                    printf("   成功回收子进程 %d\n", child_pids[j]);
                    break;
                } else if (wpid == -1) {
                    perror("  waitpid错误");
                    break;
                }
            } while (1);
        }
        
        printf("\n所有子进程回收完毕\n");
    }

    return 0;
}
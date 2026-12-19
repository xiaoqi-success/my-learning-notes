#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

int main() {
    int i = 0;
    pid_t pid;
    pid_t wpid;
    int alive_children = 5; // 记录存活的子进程数量

    for (i = 0; i < 5; i++) {
        pid = fork();
        if (pid == 0) {
            break;
        }
    }

    if (i == 5) { // 父进程
        // 使用 waitpid 非阻塞回收子进程
        while (alive_children > 0) {
            wpid = waitpid(-1, NULL, WNOHANG);
            if (wpid > 0) {
                printf("回收子进程 %d\n", wpid);
                alive_children--;
            } else if (wpid == 0) {
                // 没有子进程退出，稍后再试
                sleep(1);
            } else {
                // waitpid 出错
                if (errno == ECHILD) {
                    // 没有子进程了，退出循环
                    break;
                } else {
                    perror("waitpid");
                    exit(1);
                }
            }
        }
        printf("回收了所有的子进程\n");
    } else {
        sleep(i);
        printf("第 %d 个子进程，pid = %d\n", i + 1, getpid());
        exit(0); // 子进程必须退出，否则会继续执行父进程的代码
    }

    return 0;
}
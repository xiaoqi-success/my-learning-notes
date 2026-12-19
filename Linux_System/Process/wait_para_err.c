#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(int argc, char const *argv[])
{

    pid_t pid = 0;
    int status = 0;
    pid_t wpid = 0;

    pid = fork();
    if(pid < 0){
        perror("fork error");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        printf("子进程故意执行发生段错误的代码\n");
        execl("./seg_fault","seg_fault",NULL);
        perror("execl执行失败");
        exit(EXIT_FAILURE);
    }else{
        sleep(1);
        printf("父进程回收子进程：\n");
        wpid = wait(&status);
        if(wpid == -1){
            perror("wait error");
        }
        if(WIFEXITED(status)){
             printf("我是父进程，pid = %d,我的子进程pid=%d,退出代码 = %d\n",getpid(),wpid,WEXITSTATUS(status));
        }else if(WIFSIGNALED(status)){
            printf("我是父进程，子进程pid = %d 被%d信号杀死\n",wpid,WTERMSIG(status));
        }
    }
    
    return 0;
}

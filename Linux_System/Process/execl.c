#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

int main(int argc, char const *argv[])
{

    pid_t pid = fork();
    if(pid < 0){
        perror("fork创建子进程失败");
        exit(EXIT_FAILURE);
    }else if(pid > 0){
        // 父进程
        sleep(1);
        printf("父进程：子进程执行完成\n");
    }else{
        // 子进程
        execl("./while","执行while的程序","aa","bb","cc","dd",NULL);
        perror("execl执行失败");
        exit(EXIT_FAILURE);
    }
    
    return 0;
}

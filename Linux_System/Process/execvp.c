#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc,const char* argv[]) {
    pid_t pid = fork();
    if (pid == 0) {
        // 参数数组
        char *args[] = { "sh", "-c", "find . -name '*.c' -type f | wc -l", NULL };
        
        execvp("sh", args);
        perror("execvp失败");
        exit(1);
    }else if(pid > 0){
        wait(NULL);
        printf("父进程\n");
    }else{
        perror("fork error");
        exit(EXIT_FAILURE);
    }
    return 0;
}
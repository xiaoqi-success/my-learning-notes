// 这是正常结束的
#include<stdlib.h>
#include<stdio.h>
#include<unistd.h>
#include<sys/wait.h>
#include<string.h>

int main(){

	int status = 0;
	pid_t wpid = 0;

	pid_t pid = fork();

	if(pid == -1){
		perror("fork error");
        exit(EXIT_FAILURE);
	}else if(pid == 0){
		printf("我是子进程，pid = %d\n",getpid());
		sleep(3);
		exit(73);
	}else{
		wpid = wait(&status);
        if(wpid == -1)
            perror("wait error");
        //获取退出码
        if(WIFEXITED(status)){	//WIFEXITED宏函数为真，说明子进程正常终止
            printf("我是父进程，子进程pid = %d 正常退出,退出代码 = %d\n",wpid,WEXITSTATUS(status));// WEXITSTATUS这个宏函数是在WIFEXITED为真的前提下才能调用此函数
        //获取信号编号
        }else if(WIFSIGNALED(status)){	//WIFSIGNALED宏函数为真，说明子进程被信号终止
            printf("我是父进程，子进程pid = %d 被%d信号杀死\n",wpid,WTERMSIG(status));
        }
	}
	
	return 0;
}
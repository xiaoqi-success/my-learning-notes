// 使用waitpid阻塞等待回收子进程

#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/wait.h>

int main(){

	int i = 0;
	pid_t pid;
	pid_t wpid;

	for(i = 0;i < 5;i++){
		pid = fork();
		if(pid == 0){
			break;
		}
	}
	if(5 == i){// 父进程，回收子进程
		// 使用waitpid阻塞等待子进程结束，回收
		while((wpid = waitpid(-1,NULL,0)) != -1){
			printf("回收子进程%d\n",wpid);
		}
	}else{
		sleep(i);
		printf("第%d个子进程，pid = %d\n",i+1,getpid());
	}

	return 0;
}

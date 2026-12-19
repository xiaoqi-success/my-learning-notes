#include<stdio.h>
#include<unistd.h>

int main(int argc,char *argv[]){

    int i = 0;

    for(i = 0;i < 3;i++){
        if(fork() == 0)
            break;    // 保证循环期间，子进程不参与循环
    }
    if(3 == i){    // -----父进程
        sleep(3);
        printf("我是父进程\n");
    }else{
        sleep(i);
        printf("我是第%d个子进程\n",i+1);
    }
    return 0;
}

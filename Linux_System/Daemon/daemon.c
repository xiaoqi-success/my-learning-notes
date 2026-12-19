#include<stdio.h>
#include<stdlib.h>
#include<sys/types.h>
#include<signal.h>
#include<unistd.h>
#include<sys/fcntl.h>
#include<sys/time.h>
#include<time.h>
#include<sys/stat.h>
#include<sys/wait.h>
#include <string.h> 

void handle_timer(int sig){
    // 捕捉到信号之后，获取系统时间，写入磁盘文件
    time_t now = time(NULL);// 获取当前时间的时间戳
    struct tm *loc = localtime(&now); // 将时间戳转换为本地时间的 结构化表示
    char buf[1024];
    snprintf(buf,sizeof(buf), "%d-%02d-%02d %02d:%02d:%02d\n",
            loc->tm_year + 1900,  // 需要加1900(tm_year是从1900开始)
            loc->tm_mon + 1,      // 需要加1(tm_mon是0-11范围)
            loc->tm_mday,
            loc->tm_hour,
            loc->tm_min,
            loc->tm_sec);
    int fd = open("./file.txt",O_WRONLY | O_CREAT | O_APPEND,0666);
    if(fd == -1){
        perror("open failed");
        return ;
    }
    write(fd, buf, strlen(buf));
    
    close(fd);
}

int main(int argc, char const *argv[])
{

    pid_t pid;
    // 1.创建子进程，父进程退出
    pid = fork();
    if(pid < 0){
        perror("fork failed");
        exit(EXIT_FAILURE);
    }
    if(pid > 0){
        // 父进程直接退出
        printf("守护进程已启动，PID = %d\n",pid);
        exit(EXIT_SUCCESS);
    }

    // 2.子进程创建新会话
    setsid();

    // 3.改变工作目录
    if (chdir("/home/book/learning/Daemon") < 0) {
        perror("chdir failed");
        // 改变目录失败通常不需要直接退出程序，因为守护进程可以继续运行在当前目录
        // exit(EXIT_FAILURE);
    }

    // 4.重设文件权限掩码
    umask(0);

    // 5.关闭文件描述符
    // 让守护进程的标准输入/输出/错误不再关联到终端，避免意外的终端交互。
    // /dev/null 是一个特殊的"黑洞"设备,写入它的数据会消失，从它读取会立即得到EOF（文件结束）
    int fd = open("/dev/null", O_RDWR);
    if(fd >= 0){
        // 将文件描述符0、1、2（标准输入、输出、错误）都指向 /dev/null,而不是前台终端设备
        dup2(fd,STDIN_FILENO);
        dup2(fd,STDOUT_FILENO);
        dup2(fd,STDERR_FILENO);
        // 如果打开的文件描述符不是0、1、2，就关闭它（避免资源泄漏）
        if(fd > 2){
            close(fd);
        }
    }else{
        // 如果/dev/null打不开，简单关闭标准IO
        close(STDIN_FILENO);
        close(STDOUT_FILENO);
        close(STDERR_FILENO);
    }

    // 6.开始执行守护进程核心工作

    // 捕捉定时信号
    struct sigaction act;
    memset(&act,0,sizeof(act));
    act.sa_flags = 0;
    act.sa_handler = handle_timer;
    sigemptyset(&act.sa_mask);
    sigaction(SIGALRM,&act,NULL);
    
    // 创建定时器
    struct itimerval val;
    val.it_value.tv_sec = 10;
    val.it_value.tv_usec = 0;
    val.it_interval.tv_sec = 10;
    val.it_interval.tv_usec = 0;
    setitimer(ITIMER_REAL,&val,NULL);

    // 不让进程结束
    while(1){
        pause();// 调用 pause() 后，进程进入睡眠状态（不占 CPU），直到收到一个被捕获（有信号处理函数）的信号
    }
    
    return 0;
}

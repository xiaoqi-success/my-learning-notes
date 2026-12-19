# 🎑守护进程

## 🎆一、守护进程的应用场景

守护进程的核心是**后台持续运行、等待请求或事件、提供系统级服务**，不依赖终端。

- **网络服务**：`sshd`、`httpd` 等监听端口，等待客户端连接并处理请求。
- **系统基础服务**：`rsyslogd` 记日志、`crond` 跑定时任务、`ntpd` 校准时钟。
- **硬件设备管理**：`cupsd` 管打印队列、`smartd` 监控硬盘健康状态。
- **按需/周期服务**：由 `systemd`、`xinetd` 在连接到达或定时器触发时才唤醒，处理完即退出。
- **应用进程守护**：监控业务进程，意外退出时自动拉起，保障服务长期稳定。

## 🎪二、终端的概念

在UNIX系统中，用户通过终端登录系统后得到一个Shell进程，这个终端成为Shell进程的控制终端（Controlling Terminal），进程中，控制终端是保存在PCB中的信息，而fork会复制PCB中的信息，因此由Shell进程启动的其它进程的控制终端也是这个终端。

默认情况下（没有重定向），每个进程的标准输入、标准输出和标准错误输出都指向控制终端，进程从标准输入读也就是读用户的键盘输入，进程往标准输出或标准错误输出写也就是输出到显示器上。

信号中还讲过，在控制终端输入一些特殊的控制键可以给前台进程发信号，例如Ctrl+C表示SIGINT，Ctrl+\表示SIGQUIT。

函数说明：

```C
#include <unistd.h>

char *ttyname(int fd);
功能：根据文件描述符 fd 返回其关联的 终端设备路径名 （如 /dev/pts/0 或 /dev/tty1）。
参数：
    fd：文件描述符
返回值：
    成功：终端名
    失败：NULL
```

下面我们借助ttyname函数，通过实验看一下各种不同的终端所对应的设备文件名：

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char const *argv[])
{
    
    // fd指向的是一个普通文件而不是终端设备
    int fd = open("ttyname.txt",O_CREAT | O_RDONLY,0644);
    const char *t = ttyname(fd);
    if(fd == -1){
        perror("open error");
        exit(EXIT_FAILURE);
    }
    printf("fd STDIN_FILENO :%s\n",ttyname(STDIN_FILENO));
    printf("fd STDOUT_FILENO :%s\n",ttyname(STDOUT_FILENO));
    // 和下面等价
    // printf("fd 1 :%s\n",ttyname(1));
    printf("fd STDERR_FILENO :%s\n",ttyname(STDERR_FILENO));
    printf("open ttyname.txt fd :%s\n", t ? t : "(not a tty)");

    return 0;
}

```

![image-20261219161236727](assets/image-20261219161236727.png)

结论：

- 程程启动时，`0`（标准输入）、`1`（标准输出）、`2`（标准错误）默认都继承自 Shell 的控制终端
- 当前是在伪终端 `/dev/pts/0` 下运行，所以三者 `ttyname` 都返回 `/dev/pts/0`
- 这验证了：**没有重定向时，标准输入输出错误都指向同一个终端设备**
- ttyname(fd) 只对终端设备返回路径名；普通文件、管道、socket、/dev/null 等都会返回 NULL

再来改一下，就是把标准错误的文件描述符放进 ttyname.txt 文件中，这样的话标准输入输出和错误就不会输出到屏幕中了，而是存在此文件中

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

int main(int argc, char const *argv[])
{
    
    // fd指向的是一个普通文件而不是终端设备
    int fd = open("ttyname.txt",O_CREAT | O_RDWR,0644);
    if(fd == -1){
        perror("open error");
        exit(EXIT_FAILURE);
    }

    // 用 dup2(fd, 0/1/2) 把标准输入、标准输出、标准错误全部重定向到普通文件 ttyname.txt，然后调用 ttyname 查看各 fd 关联的终端名
    dup2(fd,0);
    dup2(fd,1);
    dup2(fd,2);

    const char *t = ttyname(fd);
    printf("fd STDIN_FILENO :%s\n",ttyname(STDIN_FILENO));

    printf("fd STDOUT_FILENO :%s\n",ttyname(STDOUT_FILENO));
    // 和下面等价
    // printf("fd 1 :%s\n",ttyname(1));

    printf("fd STDERR_FILENO :%s\n",ttyname(STDERR_FILENO));

    printf("open ttyname.txt fd :%s\n", t ? t : "(not a tty)");

    // 重定向到文件后输出会先攒在内存里，fflush 就是强制把它立刻写进文件
    fflush(NULL);

    return 0;
}

```

![image-20261219162838009](assets/image-20261219162838009.png)

**注意的是：实际的开发中，通常重定向到/dev/null中，因为`/dev/null` 是个“黑洞”，写进去的数据直接丢弃、不占磁盘空间，读它永远返回 EOF，最适合让后台进程静默运行、脱离终端，对比重定向到普通文件：会占空间、可能无限增长，还要处理写权限和缓冲问题。**

## 🧧三、进程组

### 1.概述

进程组，也称之为作业。是BSD于1980年前后向Unix中增加的一个新特性。**表示一个或多个进程的集合。**

每个进程都属于一个进程组。在waitpid函数和kill函数的参数中都有应用。操作系统设计的进程组的概念，是为了简化对多个进程的管理。

**组长进程**：进程组 ID（PGID）通常等于该组中**第一个进程的 PID**，该进程称为**组长进程**。但需注意，组长进程可以先退出，此时进程组仍可存在（称为“孤儿进程组”）。

父进程创建子进程时，**默认情况下子进程继承父进程的进程组 ID**，因此它们属于同一个进程组，除非显式调用 `setpgid` 或 `setsid` 改变子进程的组关系。

可以使用**kill -SIGKILL -进程组ID**(注意参数是负的进程组ID，则其绝对值表示进程组 ID	来将整个进程组内的进程全部杀死：

![image-20261219172929087](assets/image-20261219172929087.png)

### 2.组长进程与进程组生命周期

组长进程通常是一个进程组的**创建者**和**初始成员**，其进程 ID（PID）被用作该进程组的 ID（PGID）。

**组长的终止**：组长进程可以在创建进程组及其他成员进程后**先于其他成员终止**。只要进程组内**至少还有一个进程存在**（无论该进程是否是组长），这个进程组就继续存在。因此，进程组的生存期**不依赖于**组长进程的存活。

**进程组生存期**：进程组从创建开始，到**最后一个**进程离开（终止或转移到另一个进程组）为止。

### 3.设置进程组

一个进程可以为自己或子进程设置进程组 ID：

- **为自己**：`setpgid(0, pgid)` 或 `setpgid(getpid(), pgid)`，将自己加入一个已有的进程组
- **为子进程**：父进程通常在 `fork()` 创建子进程后，调用 `setpgid()` 设置子进程的进程组 ID

### 4.相关函数说明

```c
#include <unistd.h>

pid_t getpgrp(void);                 /* POSIX.1 version */
功能：获取当前进程的进程组ID
参数：无
返回值：总是成功，返回调用者的进程组ID	
	
pid_t getpgid(pid_t pid);
功能：获取指定进程的进程组ID
参数：
    pid：进程号，如果pid = 0，那么该函数作用和getpgrp一样
返回值：
    成功：进程组ID（非负整数）
    失败：-1，并设置errno

int setpgid(pid_t pid, pid_t pgid);
功能：
    设置指定进程的进程组ID（将进程加入一个进程组）
参数：
    pid：要设置的目标进程PID。如果 pid = 0，表示设置调用进程自身。
    pgid：目标进程组ID。如果 pgid = 0，表示使用 pid 的值作为新的进程组ID（即创建一个以 pid 为组长的新进程组）。
    	注意：
          - pid 指定的进程必须是调用进程或其子进程，且尚未 exec。
          - 目标进程组必须与调用进程在同一会话中。
          - 会话首进程不能作为被设置的对象（会失败，errno = EPERM）。
返回值：
    成功：0
    失败：-1，并设置errno
```

```c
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

```

![image-20261219192111131](assets/image-20261219192111131.png)

## 🟫四、会话（了解）

### 1.会话的概念

会话是一个或多个进程组的集合

- 一个会话最多只能有一个控制终端。这通常是物理终端设备或伪终端设备；
- 创建会话的进程称为**会话首进程**，也是该会话的**控制进程**；
- **前台/后台进程组**：
  - **前台进程组**：接收终端输入和信号（如 `Ctrl+C`）的进程组。
  - **后台进程组**：不接收终端输入的进程组。
  - 一个会话**只能有一个前台进程组**，但可以有**多个后台进程组**。
- 如果控制终端断开连接，内核会向**控制进程（会话首进程）** 发送 `SIGHUP` 信号。

![image-20261219192513334](assets/image-20261219192513334.png)

### 2.创建会话的注意事项

\1) 调用`setsid()` 的进程不能是进程组组长，如果它是组长，调用会失败（返回-1，errno设置为EPERM）。

\2) 该进程同时成为**新进程组的组长进程**（其PID成为新的PGID）。

\3) **普通用户进程就可以调用 `setsid()`**，不需要root权限。

\4) 新会话**没有控制终端**。如果原进程有控制终端，调用后会**脱离原有控制终端**。

\5) 常见的创建会话模式是：

​	先 `fork()` 创建子进程

​	父进程退出

​	子进程调用 `setsid()`（这样 子进程不会是进程组组长，满足条件1）

### 3.API函数介绍

```C
#include <unistd.h>

pid_t getsid(pid_t pid);
功能：获取指定进程所属的会话ID
参数：
    pid：进程号，pid为0表示调用进程自身的会话ID
返回值：
    成功：返回指定进程的会话ID
    失败：-1，并设置 errno
```

组长进程不能成为新会话首进程，新会话首进程必定会成为组长进程。

```c
#include <unistd.h>

pid_t setsid(void);
功能：
    创建一个新的会话。调用进程将成为：
        1) 新会话的首进程（会话ID等于该进程的PID）
        2) 新进程组的组长进程（进程组ID等于该进程的PID）
        3很重要) 脱离原有的控制终端（新会话没有控制终端）
参数：无
返回值：
    成功：返回新创建的会话ID（即调用进程的PID）
    失败：返回 -1，并设置 errno
```

实例：

```c
#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/wait.h>

int main(int argc, char const *argv[])
{

    pid_t pid;
    if((pid = fork()) < 0){
        perror("fork failed");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        // 子进程
        printf("子进程初始状态:\n");
        printf("子进程：PID = %d,PPID = %d, PGID = %d, SID = %d\n", getpid(),getppid(), getpgid(0), getsid(0));
        // 检查子进程是否为组长
        if(getpid() == getpgid(0)){
            printf("警告：子进程是进程组组长，setsid()会失败！\n");
        }
        sleep(2);  // 让用户看到初始状态
        printf("\n调用setsid()...\n");
        pid_t sid = setsid();
        if(sid == -1){
            perror("setsid failed");
            printf("说明子进程是进程组组长，无法创建新会话\n");
        }else{
            printf("setsid()成功！新SID=%d\n", sid);
            printf("\n子进程新状态:\n");
            printf("PID=%d, PGID=%d, SID=%d\n", getpid(), getpgid(0), getsid(0));
            // 验证：PID应该等于PGID等于SID
            if(getpid() == getpgid(0) && getpid() == getsid(0)){
                printf("验证：进程同时是组长和会话首进程\n");
            }
            sleep(10);
            exit(EXIT_SUCCESS);
        }
    }else{
        // 父进程等待一下子进程显示初始状态
        sleep(1);
        printf("父进程：PID = %d,PPID = %d,PGID = %d,SID = %d\n",getpid(),getppid(),getpgid(0),getsid(0));
        wait(NULL);
    }

    
    return 0;	
}

```

![image-20261219194121723](assets/image-20261219194121723.png)

## 🎞️五、守护进程（重点）

### 1.守护进程介绍

守护进程（Daemon Process），也就是通常说的 Daemon 进程（精灵进程），是 Linux 中的后台服务进程。可以说Linux操作系统中所有的后台服务器都可以说是守护进程。它是一个**生存期较长**的进程，通常独立于控制终端并且周期性地执行某种任务或等待处理某些发生的事件。一般采用以d结尾的名字。

守护进程是个特殊的孤儿进程，这种进程脱离终端，为什么要脱离终端呢？之所以脱离于终端是**为了避免**进程被任何终端所产生的信息所打断，其在执行过程中的信息也不在任何终端上显示。不能直接和用户交互。不受用户登录，注销的影响，一直在后台运行，周期性的执行某种任务，或者等待某一事件的发生。

### 2.创建守护进程模型

1. **创建子进程，父进程退出（必须）**：
   - 父进程 fork 后退出，让子进程不再是会话首进程，满足 `setsid()` 的调用前提；子进程成为孤儿进程，由 init 进程接管，这是附带结果。
2. **在子进程中创建新会话（核心）**：
   - 调用 `setsid()` 函数。
   - 调用成功后，子进程成为新会话的**会话首进程**、新进程组的**组长进程**
   - 并且脱离原来的控制终端，不再受原终端信号影响。
3. 改变当前目录为某个安全目录（推荐，非必须）：
   - 调用 `chdir(“/”)` 或固定某个运行目录。
   - 防止守护进程的工作目录阻止文件系统被正常卸载（例如，如果守护进程是从一个U盘目录启动的）。将其更改为根目录或一个固定的日志、运行目录是一种良好实践。
4. 忽略可能的终端信号（推荐。非必须）：
   - 调用 `signal(SIGCHLD, SIG_IGN)` 等。
   - 例如，忽略 `SIGCHLD` 信号，可以防止守护进程创建的子进程在退出后变成僵尸进程。根据具体需求，可能还需要处理 `SIGHUP`、`SIGPIPE` 等信号。
5. 重设文件权限掩码（推荐，非必须）：
   - 调用 `umask(0)`。
   - 清除从父进程继承来的文件权限掩码，使守护进程在创建文件时拥有最大的灵活性，可以自主控制新文件的访问权限
6. 关闭文件描述符（强烈推荐，非必须）：
   - 继承的打开文件不会用到，浪费系统资源，无法卸载。
   - **避免守护进程在后台意外读写终端**。
   - 遍历并关闭所有打开的文件描述符，见的做法是，直接关闭标准输入、输出、错误（文件描述符 0, 1, 2），然后将它们使用dup2函数重定向到 `/dev/null` 或特定的日志文件。
7. **开始执行守护进程核心工作（必须）：**
   - 完成上述初始化后，守护进程进入它的主循环，执行其设计好的后台服务任务（如等待请求、定时处理等）。
8. 守护进程退出处理程序模型（可选，良好工程实践）
   - 一个设计良好的守护进程通常会在收到终止信号（如 `SIGTERM`, `SIGINT`）时，优雅地清理资源（关闭打开的文件、网络连接等），然后退出。这通常通过信号处理函数来实现。

下面写一个守护进程，每个10秒获取一下系统时间，将这个时间写入到磁盘文件中

```c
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

```

编译运行

发现那个while(1)怎么没起作用吗，并不是，因为守护进程是后台进程，通过ps ajx可以查看其进程

![image-20261219202327685](assets/image-20261219202327685.png)

![image-20261219202356430](assets/image-20261219202356430.png)

![image-20261219202428415](assets/image-20261219202428415.png)

现在是晚上20:25，但是显示的是早上七点多，因为我的linux系统时间没设置对，不重要

```shell
# 查看所有可用时区
timedatectl list-timezones

# 设置时区
sudo timedatectl set-timezone 时区名

# 或者设置其他中国时区
sudo timedatectl set-timezone Asia/Chongqing
sudo timedatectl set-timezone Asia/Hong_Kong
```

![image-20261219202658104](assets/image-20261219202658104.png)


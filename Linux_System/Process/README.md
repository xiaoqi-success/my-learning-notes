# 📙进程

## 🎪一、进程和程序

程序：死的（静态的），编译好的二进制文件（a.out）不占用系统资源（内存），只占用磁盘存储。

进程：运行起来的程序（动态的），需要消耗系统资源（内存）。

程序是存放在存储介质上的一个可执行文件，而进程是程序执行的过程。进程的状态是变化的，其包括进程的创建、调度和消亡。**程序是静态的，进程是动态的。**

程序就类似于剧本(纸)，进程类似于戏(舞台、演员、灯光、道具...)，同一个剧本可以在多个舞台同时上演。同样，**同一个程序也可以加载为不同的进程(彼此之间互不影响)**。

在 Linux 系统中，操作系统是通过进程去完成一个一个的任务，**进程是管理事务的基本单元。**

进程拥有自己独立的**处理环境**（如：当前需要用到哪些环境变量，程序运行的目录在哪，当前是哪个用户在运行此程序等）和**系统资源**（如：处理器 CPU 占用率、存储器、I/O设备、数据、程序）。

可以这么理解:

- **公司** = 操作系统
- **部门** = 进程（有独立预算/资源）
- **部门章程** = 程序（写在纸上的规则）
- **部门活动** = 进程执行
- **跨部门协作** = 进程间通信（IPC）
- **员工** = 线程（共享部门资源）

## 🟪二、单道、多道程序设计

### 1.单道程序设计

所有进程 A阻塞，B只能等待，即使CPU处于空闲状态。而在人机交互时阻塞的出现是必然的。所有这种模型在系统资源利用上及其不合理，在计算机发展历史上存在不久，大部分便被淘汰了。

### 2.多道程序设计

在计算机内存中同时存放几道相互独立的程序，它们在管理程序控制之下，**相互穿插的运行**。多道程序设计必须有硬件基础作为保证。

在计算机中**时钟中断**即为多道程序设计模型的理论基础。并发时，任意进程在执行期间都不希望放弃cpu。因此系统需要一种强制让进程让出cpu资源的手段。时钟中断有硬件基础作为保障，对进程而言不可抗拒。 操作系统中的中断处理函数，来负责调度程序执行。

在多道程序设计模型中，多个进程轮流使用CPU (分时复用CPU资源)。而当下常见CPU为纳秒级，1秒可以执行大约10亿条指令。由于人眼的反应速度是毫秒级，所以看似同时在运行。

- 1s = 1000ms（人的反应时间是ms级别的）
- 1ms = 1000us
- 1us = 1000ns（CPU是ns级别的）
- 1s = 1000000000ns

实质上：**并发是宏观并行，微观串行**

## 📚三、并行和并发

**并行(parallel)：**指在同一时刻，有多条指令在多个处理器上同时执行。

![image-20261217202648933](assets/image-20261217202648933.png)

**并发(concurrency)：**指在同一时刻只能有一条指令执行，但多个进程指令被快速的轮换执行，使得在宏观上具有多个进程同时执行的效果，但在微观上并不是同时执行的，只是把时间分成若干段，使多个进程快速交替的执行。

![image-20261217202800486](assets/image-20261217202800486.png)

举例说明：

- 并行是两个队列**同时**使用两台咖啡机
- 并发是两个队列**交替**使用一台咖啡机

<img src="assets/image-20261217202907483.png" alt="image-20261217202907483" style="zoom:80%;" />

## 🟫四、MMU

MMU是Memory Management Unit的缩写，中文名是**内存管理单元**，它是**中央处理器（CPU）**中用来管理**虚拟存储器**、**物理存储器**的控制线路，同时也负责**虚拟地址**映射为**物理地址**，以及提供硬件机制的内存访问授权，多用户多进程操作系统。

![image-20261217203115077](assets/image-20261217203115077.png)

## 📖五、进程控制块PCB

为了管理进程，内核必须为每个进程所做的事情进行清楚地描述，内核为每个进程分配一个进程控制块（PCB）来维护进程相关的信息，Linux内核中的进程控制块是task_struct结构体。

在 /usr/src/linux-headers-版本号/include/linux/sched.h 文件中可以查看struct task_struct 结构体定义：

![image-20261217210527147](assets/image-20261217210527147.png)

其内部成员有很多，重点掌握下面几个即可：

- 进程id（进程描述符）。系统中每个进程有唯一的id，在C语言中用pid_t类型表示，其实就是一个非负整数。
- 进程的状态，有创建、就绪、运行、阻塞、终止等状态。
- 进程切换时需要保存和恢复的一些CPU寄存器。
- 描述虚拟地址空间的信息。
- 描述控制终端的信息。
- 当前工作目录（Current Working Directory）。这个也就是和以前使用的pwd能够获取到当前的工作路径一样。是由PCB保存的。
- umask掩码。
- 文件描述符表，包含很多指向file结构体的指针。
- 和信号相关的信息：未决信号集、信号屏蔽字。
- 用户id和组id。
- 会话（一组相关进程的集合）和进程组。
- 进程可以使用的资源上限（Resource Limit）。
  - 资源上限可以使用ulimit -a来实现

![image-20261217211545097](assets/image-20261217211545097.png)

注意：

每个进程都有PCB

进程是系统资源分配的最小单位，线程是调度的基本单位，一个进程可以有多个线程

## 🎁六、进程的状态

进程状态反映进程执行过程的变化。

这些状态随着进程的执行和外界条件的变化而转换。 在三态模型中，进程状态分为三个基本状态，即就绪态，运行态，阻塞态。

![image-20261217212145083](assets/image-20261217212145083.png)

- 就绪态：进程具备运行条件，等待系统分配处理器以便运行。当进程已分配到除CPU以外的所有必要资源后，只要再获得CPU，便可立即执行。在一个系统中处于就绪状态的进程可能有多个，通常将它们排成一个队列，称为就绪队列
- 运行态：进程获得CPU资源，开始运行
- 阻塞态：又称为等待(wait)态或睡眠(sleep)态或挂起态，指进程不具备运行条件，正在等待某个事件的完成，如正在运行的一个程序想要用打印机这个资源，然后打印机被其他进程占用着，所以说当前处于运行态的进程不能运行，但是你不能运行就把CPU先让出来，让给其他进程使用，所以你就去阻塞态待着吧，当打印机资源空闲的时候，在回到就绪态，然后等着给你CPU再继续运行。**这种行为是主动放弃CPU使用权，提高系统CPU利用率。**

在五态模型中，进程分为新建态、就绪态，运行态，阻塞态，终止态。

![image-20261217212729106](assets/image-20261217212729106.png)

- 新建态：进程**刚刚被内核创建，但尚未完成全部初始化**的短暂状态。在这个状态下，进程的PCB已分配，但可能还未完全初始化资源，或还未被加入就绪队列等待调度。比如说我将源文件编译成可执行程序（此时是程序，不是进程），通过运行可执行程序，内核加载程序称为新建态（时间非常短暂），加载完成之后变为就绪态等待CPU资源。
- 终止态：进程完成任务到达正常结束点，或出现无法克服的错误而异常终止，或被操作系统及有终止权的进程所终止时所处的状态。进入终止态的进程以后不再执行，但依然保留在操作系统中等待善后。一旦其他进程完成了对终止态进程的信息抽取之后，操作系统将删除该进程。

**以可执行程序为例：**

**编译好的可执行程序只是磁盘上的静态文件（程序），不是进程。当你运行它时，内核瞬间为它创建PCB进入新建态，接着立即初始化完成变为就绪态（等待CPU），被调度器选中后进入运行态（占用CPU执行），如果遇到sleep()或等待I/O就会进入阻塞态（让出CPU），最后执行完毕进入终止态等待资源回收。**

## ✨七、进程相关命令

### 1.查看进程状态

ps命令

**进程是正在执行的程序，它是操作系统资源分配基本单元；引入线程后，调度基本单元是线程，进程不再是调度的直接单元（但是在无线程的系统中进程也是调度的基本单元）**

ps命令可以查看进程的详细状况，常用选项(选项可以不加“-”)如下：

| **选项**  | **含义**                                 |      |
| --------- | ---------------------------------------- | ---- |
| -a（all） | 显示终端上的所有进程，包括其他用户的进程 |      |
| -u        | 显示进程的详细状态                       |      |
| j         | 列出与作业控制相关的信息                 |      |
| -x        | 显示没有控制终端的进程                   |      |
| -w        | 显示加宽，以便显示更多的信息             |      |
| -r        | 只显示正在运行的进程                     |      |

常用命令：ps  -aux

![image-20261217215838153](assets/image-20261217215838153.png)

各个参数如下：

1. USER：哪个用户运行的这个进程
2. PID：进程的唯一ID号
3. %CPU：占用CPU的百分比
4. %MEM：占用物理内存的百分比
5. VSZ：虚拟内存大小（KB）
6. RSS：实际使用的物理内存
7. TTY：关联的终端设备，？表示**没有关联任何终端**，pst/4表示伪终端4，表示进程运行在**终端窗口、SSH连接或screen/tmux会话**中
8. STAT：进程状态
   - D：不可中断睡眠（通常是等待磁盘IO）
   - S：可中断睡眠（等待事件完成）
   - R：正在运行或在就绪队列中等待运行
   - T：终止状态（被信号暂停或被调试器跟踪）
   - Z：僵尸进程（已终止但父进程未被回收）
   - N：低优先级
   - <：高优先级
   - +：位于前台的进程组（在终端前台运行）
   - s：会话首进程（控制终端的进程）
   - W：进入内存交换（从内核2.6开始无效） 
   - X：死掉的进程（都死了 极少见到）
9. START：进程启动时间
10. TIME：累计使用CPU的时间（图中的最高的进程只有1秒是因为从1点57启动到现在，CPU累计只替他执行了3秒的指令，其余时间都在睡觉（等子进程、等信号等）这很正常——init 主要工作是启动系统、接管孤儿进程，启动完成后基本没事干
11. COMMAND：执行命令的名称

### 2.实时的显示进程状态

top命令

可以在使用 top 命令时加上 -d 来指定显示信息更新的时间间隔，在 top 命令执行后，可以按以下按键对显示的结果进行排序：

- M 根据内存使用量排序
- P 根据 CPU 占有率排序
- T 根据进程运行时间长短排序
- U 根据用户名来筛选进程
- k 输入指定的 PID 杀死进程
- q 退出
- h 获取帮助

![image-20261218095223545](assets/image-20261218095223545.png)

每隔一段时间会变化

也可以设置变化的时间：如top -d 5表示每5s变化一次

比如说现在我正在运行一个可执行程序，

![image-20261218095325993](assets/image-20261218095325993.png)

通过top来实时的查看进程，使用U 用户名来查看我运行的程序

![image-20261218095337863](assets/image-20261218095337863.png)

然后使用小写的k来杀死进程号为3541的进程（也就是我正在执行的程序）

![image-20261218095349884](assets/image-20261218095349884.png)

### 3.杀死进程

kill命令指定进程号的进程，需要配合 ps 使用。

使用格式：

kill [-signal] pid

信号值signal从0到15，其中9为绝对终止，可以处理一般信号无法终止的进程。

和上面的演示差不多

![image-20261218095522121](assets/image-20261218095522121.png)

有些进程不能直接杀死，这时候我们需要加一个参数“ -9 ”，“ -9 ” 代表强制结束：

killall name 根据进程名杀死进程

### 4.进程号和相关函数

每个进程都由一个进程号来标识，其类型为 pid_t（整型），进程号的范围：老系统中0～32767，现代64为操作系统0~4194303。可以通过 `/proc/sys/kernel/pid_max` 调整

![image-20261218095719157](assets/image-20261218095719157.png)

进程号总是唯一的，但进程号可以重用。当一个进程终止后，其进程号就可以再次使用。

任何进程（除了init进程，因为init进程是linux系统启动的第一个用户级进程，管理系统启动和孤儿进程）都是由另一个进程创建，该进程称为被创建进程的父进程，对应的进程号称为父进程号（PPID）

进程组是一个或多个进程的集合，他们之间相互关联，进程组可以接收同一终端的各种信号（信号后面会讲），关联的进程有一个进程组号（PGID），默认情况下当前的进程号会被当做当前的进程组号。

接下来，介绍三个不同的进程号。

**进程号（PID）**：

标识进程的一个非负整型数。

**父进程号（PPID）**：

任何进程（ 除 init 进程）都是由另一个进程创建，该进程称为被创建进程的父进程，对应的进程号称为父进程号（PPID）。如，A 进程创建了 B 进程，A 的进程号就是 B 进程的父进程号。

**进程组号（PGID）**：

进程组是一个或多个进程的集合。他们之间相互关联，进程组可以接收同一终端的各种信号，关联的进程有一个进程组号（PGID） 。这个过程有点类似于 QQ 群，组相当于 QQ 群，各个进程相当于各个好友，把各个好友都拉入这个 QQ 群里，主要是方便管理，特别是通知某些事时，只要在群里吼一声，所有人都收到，简单粗暴。但是，这个进程组号和 QQ 群号是有点区别的，默认的情况下，当前的进程号会当做当前的进程组号。

#### 1）getpid函数

```c

#include <sys/types.h>
#include <unistd.h>

pid_t getpid(void);
功能：
    获取本进程号（PID）
参数：
    无
返回值：
    本进程号
```

#### 2）getppid函数

```c
#include <sys/types.h>
#include <unistd.h>

pid_t getppid(void);
功能：
    获取调用此函数的进程的父进程号（PPID）
参数：
    无
返回值：
    调用此函数的进程的父进程号（PPID）
```

#### 3）getpgid函数

```C
#include <sys/types.h>
#include <unistd.h>

pid_t getpgid(pid_t pid);
功能：
    获取进程组号（PGID）
参数：
    pid：进程号
返回值：
    参数为 0 时返回当前进程组号，否则返回参数指定的进程的进程组号
```

测试一下

```c
#include <unistd.h>
#include <stdio.h>

int main(){

    pid_t pid,ppid,pgid;
    // 当前进程的进程id
    pid = getpid();
    printf("当前进程的ID为：%d\n",pid);
    // 当前进程的父进程id
    ppid = getppid();
    printf("当前进程的父进程ID为：%d\n",ppid);
    // 当前进程的进程组id
    pgid = getpgid(pid);
    printf("当前进程的进程组ID为：%d\n",pgid);
    
}
```

![image-20261218101639070](assets/image-20261218101639070.png)

这里的ppid是当前Shell终端的进程id，可以通过echo $$或者echo $BASHPID进行查看

![image-20261218101718718](assets/image-20261218101718718.png)

解答疑问

![image-20261218102042888](assets/image-20261218102042888.png)

可以看到，多次运行进程的ID会不断增长。我原来的都执行结束了，为什么不能用原来的呢？

- Linux 的 PID 分配采用递增循环策略，内核每次直接从计数器往后取号，只有达到上限（如 32768 或 4194304）才会绕回复用，而不是优先回收刚空出的号码。
- 如果一个进程刚退出，它的 PID 立刻给了新进程，而某处还残留着针对旧 PID 的引用（比如 `kill(pid, sig)`、父进程还没来得及回收的僵尸状态等），新进程可能会收到本该发给旧进程的信号。
- 这样设计是为了避免短时间内复用 PID 导致信号误发或进程身份混淆。

## 📙八、进程的创建

系统允许一个进程创建新进程，新进程即为子进程，子进程还可以创建新的子进程，形成 进程树结构模型。

创建进程的函数为：fork()

通过man fork查看这个函数的相关信息

![image-20261218103449232](assets/image-20261218103449232.png)

```c
#include <sys/types.h>
#include <unistd.h>

pid_t fork(void);
功能：
    用于从一个已存在的进程中创建一个新进程，新进程称为子进程，原进程称为父进程。
参数：
    无
返回值：
    成功：返回两次，子进程中返回 0，父进程中返回子进程 ID。pid_t，为整型。
    失败：返回-1，不产生子进程。
    失败的两个主要原因是：
        1）当前的进程数已经达到了系统规定的上限，这时 errno 的值被设置为 EAGAIN。
        2）系统内存不足，这时 errno 的值被设置为 ENOMEM。
```

测试案例：

```c
#include<stdio.h>
#include<sys/types.h>
#include<unistd.h>
#include<stdlib.h>

int main(int argc, char const *argv[])
{

    printf("————————在创建子进程之前————————\n ");

    pid_t pid = fork();
    if(pid == -1){
        perror("fork失败");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        // 子进程
        printf("我是子进程，我的PID=%d，我的父进程PID=%d\n",getpid(),getppid());
    }else{
        // 父进程：如果pid大于0，返回的是创建的子进程的进程号，当前是父进程
        printf("我是父进程，PID=%d，创建了子进程PID=%d\n", getpid(), pid);
    }

    printf("————————在创建子进程之后————————\n ");
    
    return 0;
}
```

![image-20261218103941495](assets/image-20261218103941495.png)

为什么————————在创建子进程之后————————  会输出两次，因为父进程和子进程都输出了一次

**fork的工作原理**

fork() 会创建一个与父进程**几乎完全相同**的子进程，包括代码、数据、堆栈等。fork()调用后，父进程和子进程会从 fork()的返回处继续执行。

代码的执行流程

1. 父进程执行
   - 打印 `————————在创建子进程之前————————`
   - 调用 fork()，创建子进程
   - 根据 fork() 的返回值进入 else分支，打印父进程信息。
   - **继续执行后续代码**，打印 ————————在创建子进程之后————————
2. 子进程执行
   - 子进程从 `fork()` 返回处开始执行，继承父进程的内存空间（写时复制），并按 `fork()` 返回值进入对应分支。
   - 根据 fork() 的返回值（0）进入 if 分支，打印子进程信息。   
   - 继续执行后续代码，再次打印 ————————在创建子进程之后————————。

如果将输出————————在创建子进程之后————————内容换成for循环或者执行多次的代码的话，父进程和子进程可能会交替或者没有任何顺序的执行代码。因为操作系统采用相应的调度策略来决定谁先运行。也就是上面所说的并发的性质。

如果只是不想让子进程继续执行 `fork()` 后面的公共代码（例如导致“在创建子进程之后”重复输出），可以在子进程分支末尾调用 `exit(0)` 终止子进程；但这不能消除父子进程之间的并发调度。

## 📕九、循环创建n个子进程

循环创建在**并行处理批量任务**的时候有用，每个进程**处理不同的数据**，任务完成就退出。

```C
// 一次创建所有工作进程
for (int i = 0; i < N; i++) {
    pid_t pid = fork();

    if (pid < 0) {
        // 错误处理
    } else if (pid == 0) {
        // 子进程：进入各个子进程进行工作
        worker_process(i);
        exit(0);  // 通常不会到达这里
    } else {
        // 父进程：记录PID
        worker_pids[i] = pid;
    }
}
```

每次 `fork()` 调用都会创建一个子进程，**所有现有进程都会执行后续代码**（包括新的 `fork()`）。

**循环 3 次 `fork()` 的进程数计算**：

- 初始：1 个父进程。
- 第 1 次 `fork()`：2 个进程（父 + 子 1）。
- 第 2 次 `fork()`：4 个进程（每个现有进程再 fork 一次）。
- 第 3 次 `fork()`：8 个进程（最终总数）。

**总进程数**：2^3=8 个进程。

```c
#include<stdio.h>
#include<sys/types.h>
#include<unistd.h>
#include<stdlib.h>

int main(int argc, char const *argv[])
{

    for (int i = 0; i < 3; i++) {
        fork();
    }
    printf("我是进程 PID=%d\n", getpid());
    fflush(stdout);   // 刷新标准输出缓冲区，防止输出混乱或者不完整  
    return 0;
}

```

此循环创建进程的代码会有如下效果

![image-20261218105508273](assets/image-20261218105508273.png)

循环创建进程的流程

- i = 0：P0（原始进程）创建P1子进程，此时进程树为

  ```
  P0
  └── P1
  ```

- i = 1：两个进程 P0 和 P1 都执行 fork()，进程树为

  ```
  P0
  ├── P1
  │   └── P3
  └── P2
  P3是P1的子进程，不是P0的孙进程
  ```

- i = 2：四个进程 P0、P1、P2、P3 都执行 fork()，此时进程树为

  ```
  P0
  ├── P1
  │   ├── P3
  │   │   └── P7
  │   └── P5
  ├── P2
  │   └── P6
  └── P4
  ```

那么为了避免子进程也fork()产生”孙进程“。需要每次fork()后，将子进程结束运行，目的是不参与下一次fork();

```C
#include<stdio.h>
#include<unistd.h>
#include<sys/types.h>

int main(int argc,char *argv[]){

        int i = 0;

        for(i = 0;i < 3;i++){
                if(fork() == 0)
                        break;    // 子进程：fork返回0，立即跳出循环，不再继续 fork
                                  // 父进程：fork返回子进程PID(>0)，条件不成立，继续循环创建下一个子进程
        }

        if(3 == i){    // -----父进程：父进程跑完3轮循环，i 变为 3
                sleep(3);
                printf("我是父进程\n");
        }else{
                // 子进程：i 分别是 0、1、2（对应第1、2、3个子进程）
                sleep(i);  // 第1个子进程睡0秒，第2个睡1秒，第3个睡2秒，错开打印顺序
                printf("我是第%d个子进程\n",i+1);
        }
    return 0;
}
```

![image-20261218105915713](assets/image-20261218105915713.png)

执行过程：

**疑问点：`fork()` 写在 for 循环里，不是应该先把循环跑完吗？为什么子进程的 `i` 会是 0、1、2？**

关键在于：**`fork()` 每轮循环都会发生一次；子进程是在某一轮 `fork()` 的瞬间被“克隆”出来的，它带着当时那一刻的 `i` 值，并且立刻 `break` 跳出循环，不再参与后续循环。**

谁继续跑循环？是**父进程**，不是跳出去的子进程

**父进程 `i = 0`**

- 执行 `fork()`，创建**第 1 个子进程**。
- 子进程拿到 `fork() == 0`，立刻 `break` 跳出循环，此时它的 `i = 0`，走 `else`，打印“第 1 个子进程”。
- 父进程拿到子进程 PID（>0），条件不成立，不 break，`i++` 继续下一轮。

**父进程 `i = 1`**

- 再 `fork()`，创建**第 2 个子进程**。
- 这个子进程此时复制到的 `i = 1`，`fork() == 0` 成立，立刻 `break` 跳出循环，走 `else`，打印“第 2 个子进程”。
- 父进程继续，条件不成立，`i++`。

**父进程 `i = 2`**

- 再 `fork()`，创建**第 3 个子进程**。
- 子进程此时 `i = 2`，`fork() == 0` 成立，`break` 跳出循环，走 `else`，打印“第 3 个子进程”。
- 父进程继续，执行 `i++`，`i` 变成 3，循环条件 `i < 3` 不成立，父进程退出循环。

**父进程退出循环时 `i = 3`**

- 走 `if(3 == i)` 分支，打印“我是父进程”。

**总结：跳出循环的是**子进程**，它们跳出后就不会再回到 for 循环，直接执行循环下面的代码；**父进程**从不 break，负责把 3 轮循环跑完，所以总共有 3 个子进程（`i=0、1、2`）和 1 个父进程（`i=3`）。**

## 📘十、进程异同和共享

### 1.父子进程关系

使用 fork() 函数得到的子进程是父进程的一个复制品，它从父进程处继承了整个进程的地址空间：包括进程上下文（进程执行活动全过程的静态描述）、进程堆栈、打开的文件描述符、信号控制设定、进程优先级、进程组号等。

子进程所独有的主要只有它的**进程号**、计时器等少量信息（实际上返回值、父进程号等也有差异）。因此，使用 fork() 函数的代价是很大的。

![image-20261218110701205](assets/image-20261218110701205.png)

简单来说，一个进程调用 fork() 后，系统先为子进程分配进程控制块（PCB）等少量内核数据结构，并复制父进程的页表等管理信息；用户空间的内存并不会立即完整复制，而是采用读时共享、写时拷贝的思想。相当于克隆了一个自己。（注意看下面的，并不是刚创建就复制，而是采用读时共享，写时拷贝的思想）

**刚fork()之后：**

​	**父子相同处：全局变量，.data区，.text区，栈，堆，环境变量，用户ID，宿主目录，进程工作目录，信号处理方式......**

​	**父子不同处：进程ID，fork返回值，父进程ID，进程运行时间，闹钟（定时器），未决信号集**

**fork后：**

​	**对于父进程的用户空间的数据，系统采用读时共享，写时复制**

实际上更准确来说，Linux 的 fork() 是通过**读时共享写时拷贝** 实现。

读时共享写时拷贝是一种可以推迟甚至避免拷贝数据的技术。

内核此时并不复制整个进程的地址空间，而是让父子进程共享同一个地址空间。

只有在需要写入的时候才会复制地址空间，从而使各个进程拥有**各自的地址空间**。

也就是说，资源的复制是在需要写入的时候才会进行，在此之前，父子进程以只读方式共享同一份物理内存（触发写入时内核再复制对应页面）。

​	注意：fork() 后父子进程共享的是**文件描述符表中的打开文件描述**（同一文件偏移共享）、`MAP_SHARED` 的 `mmap` 映射区，以及已经加载的共享库物理页面等；但地址空间在逻辑上仍是各自独立的。

### 2.父子进程地址空间

父子进程各自的地址空间是**独立的**

```C
#include<stdio.h>
#include<unistd.h>
#include<sys/types.h>
#include<stdlib.h>

int a = 10;

int main(){

        int b = 20;
        pid_t pid = fork();

        if(pid < 0){
                //没有创建成功
                perror("fork");
                exit(EXIT_FAILURE);
        }
        if(pid == 0){
            //子进程
                a = 111;
                b = 222;
                printf("子进程：a = %d,b = %d\n",a,b);
        }else{
                //父进程
                sleep(1);
                a = 999;
                b = 888;
                printf("父进程：a = %d,b = %d\n",a,b);
        }

        return 0;
}


```

![image-20261218111211547](assets/image-20261218111211547.png)

在子进程修改变量 a，b 的值，并不影响到父进程 a，b 的值。

## 📗十一、GDB调试多进程

使用gdb调试的时候，gdb只能跟踪一个进程。可以在fork函数调用之前，通过指令设置gdb调试工具跟踪父进程或者是跟踪子进程。**默认跟踪父进程**

这个 `set follow-fork-mode` 默认生效范围只针对当前调试会话，且另一个未被跟踪的进程默认会继续运行；如果还想控制未跟踪进程是否脱离调试，可以再配合 `set detach-on-fork on/off`。

- set follow-fork-mode child 设置gdb在fork之后跟踪子进程。
- set follow-fork-mode parent 设置跟踪父进程（默认）。

注意，一定要在fork函数调用之前设置才有效。

```c
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

int main(int argc, char const *argv[])
{
    
    pid_t pid = fork();
    if(pid == -1){
        perror("fork error");
        exit(EXIT_FAILURE);
    }else if(pid == 0){
        // 子进程
        printf("我是子进程，我的PID=%d，我的父进程PID=%d\n",getpid(),getppid());
        for(int i = 0;i < 5;i++){
            printf("子进程中i = %d\n",i);
            sleep(1);
        }
    }else{
        // 父进程：如果pid大于0，返回的是创建的子进程的进程号，当前是父进程
        printf("我是父进程，PID=%d，创建了子进程PID=%d\n", getpid(), pid);
        for(int i = 0;i < 5;i++){
            printf("父进程中i = %d\n",i);
            sleep(1);
        }
    }

    return 0;
}

```

### 1.编译并启动 GDB

```bash
gcc gdb.c -g -o a.out
gdb ./a.out
```

### 2.默认模式：只跟踪父进程

```bash
(gdb) show follow-fork-mode
The current fork mode is "parent".

(gdb) show detach-on-fork
Whether gdb will detach the child of a fork is on. # GDB 是否会在 fork() 后脱离子进程，当前处于开启状态

(gdb) b 15
(gdb) b 22
(gdb) i b
```

![image-20261218140627715](assets/image-20261218140627715.png)

![image-20261218141513870](assets/image-20261218141513870.png)

**运行**

```c
(gdb) r
```

现象：

- 子进程被 detach，在后台继续跑，终端看到:

![image-20261218141707543](assets/image-20261218141707543.png)

- 父进程停在断点 2（第22行）：

  ```bash
  Breakpoint 2, main (...) at gdb.c:22
  22 printf("我是父进程...")
  ```

**查看当前调试的进程：**

```bash
(gdb) info inferiors
```

![image-20261218142053969](assets/image-20261218142053969.png)

**继续：**

```c
(gdb) c
```

![image-20261218142120880](assets/image-20261218142120880.png)

可以发现当我调试父进程的时候，子进程会执行。此时我还想调试子进程，可以设置调试模式。

设置调试模式：set detach-on-fork [on(默认) | off]

默认为on，表示调试当前进程的时候，其他进程继续运行，如果为off的话，调试当前进程的时候，**GDB暂时挂起其他进程，等待你选择调试哪个**。

查看调试的进程：info inferiors

切换当前调试的进程：inferior id（切换之后按下c继续调试）

使其脱离GDB调试：detach inferiors id

### 3.设置同时接管父子进程（detach-on-fork off）

**重新起一次，先设：**

![image-20261218142653915](assets/image-20261218142653915.png)

**运行：r**

![image-20261218144918575](assets/image-20261218144918575.png)

框起来的说明**GDB无法在子进程的内存空间中插入断点**，**因为断点只在当前调试的进程（父进程）中设置，当切换到新创建的子进程时，GDB需要重新加载调试信息才能设置断点。**

简单来说每个进程有自己的地址空间，GDB需要在每个进程中都单独设置断点。

- Ubuntu18的gdb版本使用这个的时候会出现这个bug，可以切换到Ubuntu16的gdb版本进行调试。

看下当前调试的对象

![image-20261218144535169](assets/image-20261218144535169.png)

**切换调试对象**

```c
(gdb) inferior 2    # 切到子进程
(gdb) delete        # 先删掉父进程地址下的断点
(gdb) b 15          # 在子进程当前上下文中重新下断点
(gdb) continue      # 让子进程跑
(gdb) inferior 1    # 切回父进程
```

![image-20261218144604038](assets/image-20261218144604038.png)

![image-20261218144753275](assets/image-20261218144753275.png)

同样的问题，Ubuntu18的gdb版本就会有这个bug。

### 4.单独跟踪子进程

```c
(gdb) set follow-fork-mode child
(gdb) set detach-on-fork on
(gdb) show follow-fork-mode
The current fork mode is "child".

(gdb) b 15
(gdb) r
```

停在子进程第15行

![image-20261218143735081](assets/image-20261218143735081.png)

继续执行

![image-20261218143812101](assets/image-20261218143812101.png)

父进程被 detach，自行跑完

### 5.常用命令汇总

```c
# 模式
show follow-fork-mode
set follow-fork-mode parent|child
show detach-on-fork
set detach-on-fork on|off

# 断点
b 15
b 22
i b
delete

# 进程
info inferiors
inferior 2
detach inferiors 2

# 观察
print pid
print getpid()
print getppid()
```

### 6.完整可执行程序

```bash
gcc gdb.c -g -o a.out
gdb ./a.out

# 默认父
show follow-fork-mode
show detach-on-fork
b 15
b 22
i b
r
info inferiors
c

# 子
set follow-fork-mode child
r
print pid				# $1 = 0：pid 是 fork() 在子进程里的返回值，证明当前停在子进程分支
print (pid_t)getpid() 	# $2 = 4880：getpid() 返回当前进程 PID，子进程的ID
print (pid_t)getppid	# $3 = 1：getppid() 返回 1，说明父进程已经跑完退出，子进程成了孤儿进程，被系统的 1 号进程							（systemd/init）收养了，所以父进程 PID 变成了 1。
c

# 同时接管
set detach-on-fork off
set follow-fork-mode parent
delete
b 15
b 22
r
info inferiors
inferior 2
delete
b 15
c
detach inferiors 2
```

## 🧧十二、exec函数族

函数族是指满足某种特定共同条件的、具有一定关联性的多个函数的集合。

![image-20261218150620961](assets/image-20261218150620961.png)

作用：

当进程调用 exec 函数时，会将当前进程的 .text（代码段）、.data（数据段）等替换为所要加载程序的 .text、.data 等内容，然后让进程从新的 .text 的第一条指令开始执行，但进程的 PID 不变。换句话说，就是在调用进程内部执行一个可执行文件（相当于给当前进程“换脑不换人”，只替换代码和数据，不换 PID）。

工作特性：

- exec 函数族的所有函数一旦调用成功，就会去执行新程序（比如下面实现的 ls 命令，成功后直接执行 `ls -l -F -a` 命令），**不会返回**；只有调用失败时才返回，返回值为 -1，并设置 errno。
- 通常使用时，只需在 `execxxx()` 函数后调用 `perror` 和 `exit`，不需要加 if 判断。因为如果成功，当前进程的代码已经被替换，直接去执行新程序了，根本不会往下走；只有失败才会继续执行到下一行，直接执行 `perror` 报错。

### 1.execlp

p：PATH的意思是该函数在执行时，会自动借助环境变量 `PATH` 来查找可执行程序的位置。

![image-20261218153844708](assets/image-20261218153844708.png)

此函数可以用来调用系统的程序。

当调用 `execlp("ls", ...)` 时，系统会按照以下顺序查找：

1.检查PATH中的第一个目录 `/usr/local/sbin`未找到

![image-20261218154029033](assets/image-20261218154029033.png)

2.检查PATH中的第二个目录 `/usr/local/bin`

发现也没有

![image-20261218154137536](assets/image-20261218154137536.png)

3.检查PATH中的第三个目录 `/usr/sbin`，还是没找到

4.检查PATH中的第四个目录 `/usr/bin`，还是没找到

5.检查PATH中的第五个目录 `/sbin`，还是没找到

6.检查PATH中的第五个目录 `/bin`

![image-20261218154557249](assets/image-20261218154557249.png)

直到找到ls命令为止，ls命令在/bin目录下

然后把找到的ls命令加载到程序中。

```c
#incldue<unistd.h>
int execlp(const char *file, const char *arg, ... /* (char  *) NULL */);
exec中的单词含义：
    l：列表形式
    p：自动搜索
    v：数组形式
作用：
    该函数通常用来执行系统程序：ls,data,cp...
    在调用进程内部执行一个可执行文件。可执行文件既可以是二进制文件，也可以是任何Linux下可执行的脚本文件。
特性：
    进程替换：用新程序完全替换当前进程的代码段和数据段
    PID不变：执行后进程ID保持不变
    成功不返回：如果执行成功，函数不会返回，原进程的后续代码不会执行
```

参数：

 - 参1：待加载的程序名（不需要完整路径）。比如说要运行的是/bin/ls命令，此时参数file就是ls,如果是/bin/data，参数file就是data。
 - 参2：即第一个参数，agrv[0] --- 可执行文件名
 - 参3：argv[1]
 - 参4：argv[2]
 - ......：argv[N]
 - 哨兵：NULL，列表参数结束标志

返回值：

​	成功：不返回（进程已被新程序替换）

​	失败：返回-1，设置errno

测试

```c
#include<unistd.h>
#include<stdio.h>
#include<stdlib.h>
#include <sys/types.h>

int main(int argc, char const *argv[])
{

    pid_t pid = fork();
    if(pid < 0){
        perror("fork创建子进程失败");
        exit(EXIT_FAILURE);
    }else if(pid > 0){
        // 父进程
        sleep(1);// 等待子进程执行
        printf("父进程：子进程已执行完成\n");
    }else{
        // 子进程
        printf("子进程开始执行ls命令...\n");
        // 调用execlp执行ls命令
        // "ls"        : 要查找的程序名（系统会在PATH中查找）
        // "ls"        : argv[0]，程序名本身，告诉被执行的程序 "你叫什么名字"，名字可以不是ls，其他的符合命名规范的都行
        // "-l"        : argv[1]，长格式显示
        // "-F"        : argv[2]，添加文件类型标识符
        // "-a"        : argv[3]，显示所有文件（包括隐藏文件）
        // NULL        : 参数列表结束标志
        execlp("ls","ls","-l","-F","-a",NULL);
        // 如果执行到这里，说明execlp调用失败了
        // 因为如果成功，进程会被ls程序替换，不会执行后面的代码
        perror("excelp 执行失败");
        exit(EXIT_FAILURE);
    }
    
    return 0;
}

```

![image-20261218155311540](assets/image-20261218155311540.png)

和直接在终端使用ls -l -F -a是一样的效果

![image-20261218155338072](assets/image-20261218155338072.png)

### 2.execl

**直接指定要加载的程序的完整路径**，不需要依赖PATH环境变量来查找（需要加完整的路径才行，和execlp不一样，它那个p是路径的意思）	

可以是系统可执行文件，也可以是用户自定义的可执行文件。

```c
#incldue<unistd.h>
int execl(const char *pathname, const char *arg, ... /* (char  *) NULL */);
作用：
   执行系统程序（如ls、date等），执行用户自定义的可执行程序，在调用进程内部替换当前进程映像，支持二进制文件和Linux可执行脚本
```

参数：

 - 参1：待加载的带有路径（绝对/相对）的程序名。比如说要运行的是/bin/ls命令
 - 参2：argv[0]，传递给程序的第一个参数
 - 参3：argv[1]，程序参数
 - 参4：argv[2]，程序参数
 - ......：argv[N]，更多参数
 - 哨兵：NULL，参数列表结束标志

返回值：

​	成功：不返回（进程已被新程序替换）

​	失败：返回-1，设置errno

演示一下运行自己写的程序，而不是像上面那个程序那样使用系统的可执行程序。

首先创建一个while.c文件

```c
#include<unistd.h>
#include<stdio.h>
#include<stdlib.h>

int main(int argc,char *argv[]){

	int i = 0;
	for(i = 0;i < argc;i++){
		printf("argv[%d] = %s\n",i,argv[i]);
	}
	return 0;
}

```

在命令行中测试一下

![Snipaste_2026-12-18_15-56-19](assets/Snipaste_2026-12-18_15-56-19.png)

然后使用execl.c的子进程来实现上述的功能

```c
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
```

这个“argv[0] = 执行while的程序”的结果不用问，实质上结果是一样的，只是改了个名字而已

![image-20261218161130453](assets/image-20261218161130453.png)

### 3.execvp

```c
#include <unistd.h>
int execvp(const char *file, char *const argv[]);
作用：
    执行系统程序（如ls、date等），执行用户自定义的可执行程序
    在调用进程内部替换当前进程映像，支持二进制文件和Linux可执行脚本
    自动使用PATH环境变量查找可执行程序
    使用参数数组传递命令行参数
```

参数：

- file：**要查找的程序名**（无需完整路径），系统会按照PATH环境变量的目录顺序自动查找
- argv[]：**参数数组**，包含程序名及其所有参数，**必须是一个以NULL指针结尾的字符串数组**，数组的第一个元素通常是程序名本身（argv[0]）后续元素是程序的命令行参数

返回值：

- **成功**：不返回（进程已被新程序替换）
- **失败**：返回-1，并设置errno

例子：模拟执行：find . -name "*.c" -type f | wc -l（在当前目录及其子目录中查找以.c结尾的**普通文件**并将结果通过管道传递给 wc -l来统计行数）

```c
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

int main(int argc,const char* argv[]) {
    pid_t pid = fork();
    if (pid == 0) {
        // 参数数组
        char *args[] = { "sh", "-c", "find . -name '*.c' -type f | wc -l", NULL };
        
        execvp("sh", args);
        perror("execvp失败");
        exit(1);
    }else if(pid > 0){
        printf("父进程\n");
    }else{
        perror("fork error");
        exit(EXIT_FAILURE);
    }
    return 0;
}
```

不能直接使用find命令：`find` 会把 `"|"`、`"wc"`、`"-l"` 都当成**自己额外的搜索条件/路径**，而不是管道符和另一个程序。因为 **管道 `|` 是 shell（bash）解析的语法，不是 `find` 程序自带的参数**。`execvp` 只是把 `find` 程序替换进进程，参数原样传给它，**不会启动 shell，也不会解析 `|`**。

![image-20261218162225907](assets/image-20261218162225907.png)

这里可以看到一个问题，**进程执行顺序出现了竞争的问题**，父进程执行完没有等待子进程的结束立即return 0退出程序了，子进程还在执行，所以命令提示符跑上面去了，解决方法下面wait函数会介绍，先使用wait改一下代码

```c
#include <sys/wait.h>
} else if (pid > 0) {
    wait(NULL);        // 等待子进程结束,NULL 表示：我不关心子进程的退出状态，只想知道它结束了没有
    printf("父进程\n");
}
```

![image-20261218162356471](assets/image-20261218162356471.png)

## 🎆十三、进程退出函数

```c
#include <stdlib.h>
void exit(int status);
	功能：
        正常终止调用进程，并执行完整的清理工作。
	参数：
        status:是进程退出时的一个状态码，父进程回收子进程资源的时候可以获取到，取值范围0-255
            0 或 EXIT_SUCCESS：表示成功
            非零或 EXIT_FAILURE：表示失败
            自定义错误码：常见如 1-127
            128+N：通常是 shell 的惯例（表示被信号 N 终止），由 shell 计算，不是 exit() 参数强制含义	
     无返回值
#include <unistd.h>
void _exit(int status);
    功能：
        立即终止调用进程，直接返回内核，不执行任何清理工作。
    参数：
        status：返回给父进程的退出状态，范围0-255，父进程通过 wait() 获取时，使用 WEXITSTATUS() 宏提取
    返回值：
        无
```

<img src="assets/image-20261218162727824.png" alt="image-20261218162727824" style="zoom: 67%;" />

exit()和_exit()有个刷新缓冲区的区别

```c
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

int main() {
    // 测试1：exit会刷新缓冲区
    printf("测试exit\n");
    printf("测试exit\n");
    exit(0);  
}
```

![image-20261218163157973](assets/image-20261218163157973.png)

```c
int main() {
    // 测试2：_exit不会刷新缓冲区
    printf("测试_exit - ");
    _exit(0);  // 可能不会输出，数据在缓冲区中
}
```

![image-20261218163215911](assets/image-20261218163215911.png)

```c
int main() {
    // 测试4：手动刷新
    printf("测试_exit（手动刷新）");
    fflush(stdout);  // 手动刷新缓冲区
    _exit(0);  // 会输出
}
```

![image-20261218163237154](assets/image-20261218163237154.png)

## 🎞️十四、进程回收

fork后的子进程，父进程有义务在子进程结束时，回收该子进程的pcb，**只有父进程或接管孤儿进程的系统进程（如 init）有义务回收 PCB，其他进程无权回收。**

进程终止会：

1. 关闭所有文件描述符
2. 释放用户空间的内存
3. 进程终止后，其PCB会残留内核中成为僵尸进程，保存着结束状态信息：若是正常结束（调用exit或return），PCB记录退出码（如0表示成功，1表示失败）；若是异常结束（被信号终止），PCB记录导致终止的信号编号（如SIGINT信号的2对应Ctrl+C）

## 😁十五、孤儿进程

父进程先于子进程终止。子进程沦为“孤儿进程”。

每当出现一个孤儿进程的时候，内核就会把孤儿进程的父进程设置为init，而init进程会循环的wait()他的已经退出的子进程，因此孤儿进程并不会有什么危害。

使用 ps -ajx查看ppid(父进程id)，pid(进程id)，pgid(进程组id)，sid(会话id)。

![image-20261218163835307](assets/image-20261218163835307.png)

使用杀死进程命令：kill -9 进程id。只能杀死活跃的进程，**对僵尸进程无效！！！**

## 😒十六、僵尸进程

每个进程结束之后，都会释放自己地址空间中的用户数据，内核区的PCB没有办法自己释放掉，需要父进程去释放。

子进程终止，父进程未终止，但尚未对子进程回收，子进程残留资源PCB存放于内核中。在此期间，子进程就称为“僵尸进程”。

使用杀死进程命令：kill -9 进程id。只能杀死活跃的进程，对僵尸进程无效！！！因为**kill命令只是用来终止进程的，而僵尸进程已经终止。**

这样就会导致一个问题，如果父进程不调用wait()或者waitpid()的话，那么保留的那段信息就不会被释放，其进程号就会一直被占用，但是系统所能使用的进程号是有限的，如果大量的产生僵尸进程，将因为没有可用的进程号而导致系统不能产生新的进程，此即为僵尸进程的危害， 应当避免。

那么用什么办法可以清除掉僵尸进程呢？

​	杀死僵尸进程的父进程即可。

## 🎑十七、等待子进程退出函数

### 1.概述

 在每个进程退出的时候，内核释放该进程的所有的资源，包括打开的文件，占用的内存等。但是仍然保一定的信息，这些信息主要指的是进程控制块pcb的信息（包括进程号，退出函数，运行时间等）。

父进程可以通过调用wait或waitpid得到它的退出状态同时彻底清除掉这个进程。

wait()和waitpid()函数的功能是一样的，区别在于，wait()函数会阻塞，waitpid()可以设置不阻塞，waitpid()还可以指定等待哪个子进程结束。

注意：

​	**一次wait或waitpid调用只能清理一个子进程，清理多个子进程应使用循环。**

### 2.wait函数

注意：**只有父子进程存在回收关系**。“爷孙进程、兄弟进程、叔侄进程”等都不行，不存在回收关系，意味着他们不能调用wait函数，即调用wait函数的只能是父进程。

```c
#include <sys/types.h>
#include <sys/wait.h>
	pid_t wait(int *wstatus);
功能：
    1.阻塞等待子进程退出（终止），就是父进程阻塞等待它的子进程退出，然后去回收。
    2.回收子进程残留在内核的pcb，防止产生僵尸进程
    3.获取子进程的退出状态（正常、异常）——————使用传出参数wstatus获取的。
    	总结话语：等待任意一个子进程结束，如果任意一个子进程结束了，此函数会回收子进程的资源。
参数：
    - wstatus:是个传出参数，能传出进程退出时的状态信息，如果传NULL，代表只回收子进程资源，不获取退出状态，如果传有效指针：可以通过一系列宏来解析退出状态
返回值：
    成功：返回已经结束的子进程的进程ID
    失败：如果没有子进程了，返回-1，设置errno为ECHILD
```

wait回收的示例：wait(NULL)

```c
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char const *argv[])
{
    int i = 0;
    // 循环创建3个子进程
    for(i = 0;i < 3;i++){
        pid_t pid = fork();
        if(pid == 0){
            break;// 子进程退出循环
        }
    }
    if(i == 3){
        // 父进程
        while(1){
            printf("父进程pid=%d\n",getpid());
            pid_t ret = wait(NULL);// 死等，父进程阻塞等待所有子进程死亡
            if(ret == -1){
                break;// 没有子进程或者回收完了子进程返回-1
            }
            printf("子进程pid=%d已死\n",ret);
            sleep(10);
        }
    }else{
        // 子进程
        while(1){
            printf("子进程，pid=%d\n",getpid());
            sleep(10);
        }
    }
    
    return 0;// exit(0)
}

```

运行结果如下：

可以发现父进程pid只执行了一次，执行到wait阻塞等待所有子进程执行完退出然后父进程进行回收

![image-20261218182605879](assets/image-20261218182605879.png)

杀死一个子进程

![image-20261218182709095](assets/image-20261218182709095.png)

进程2826已被杀死

![image-20261218182803889](assets/image-20261218182803889.png)

再把剩下两个子进程杀死

![image-20261218182904330](assets/image-20261218182904330.png)

再来演示wait函数回收子进程---获取退出状态（示例）

| 宏函数                     | 功能                        | 返回值        |
| -------------------------- | --------------------------- | ------------- |
| **`WIFEXITED(status)`**    | 判断进程是否**正常退出**    | 真(非0)/假(0) |
| **`WEXITSTATUS(status)`**  | 获取进程**退出状态码**      | 0-255         |
| **`WIFSIGNALED(status)`**  | 判断进程是否**被信号终止**  | 真/假         |
| **`WTERMSIG(status)`**     | 获取**终止进程的信号编号**  | 信号编号      |
| **`WCOREDUMP(status)`**    | 判断是否**生成了core文件**  | 真/假         |
| **`WIFSTOPPED(status)`**   | 判断进程是否**被暂停**      | 真/假         |
| **`WSTOPSIG(status)`**     | 获取**暂停进程的信号编号**` | 信号编号      |
| **`WIFCONTINUED(status)`** | 判断进程是否**被继续执行**  | 真/假         |

```c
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
```

运行结果如下

![image-20261219141150083](assets/image-20261219141150083.png)

再来写个错误状态码，通过上面学的exec函数族来做

```c
#include<stdio.h>

int main(){

    printf("触发段错误测试\n");
    char *p = "test";  // 只读字符串,指针p存在栈上，里面存的是test在只读数据区的首地址
    p[0] = 'h';        // 这里会触发SIGSEGV（11）

    return 56;

}
```

![image-20261219141618875](assets/image-20261219141618875.png)

将这个异常错误交给子进程处理，返回信号编号

```c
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

```

![image-20261219143858178](assets/image-20261219143858178.png)

### 3.waitpid函数

```c
#include <sys/types.h>
#include <sys/wait.h>

函数原型：
    pid_t waitpid(pid_t pid, int *wstatus, int options);
功能：
    等待指定的子进程终止，如果子进程终止了，此函数会回收子进程的资源，防止僵尸进程。比 wait() 更灵活：可以指定具体进程、非阻塞等待等
参数：
	- pid:
		>0:回收特定子进程
            // 只等待PID为1234的子进程
			waitpid(1234, &status, 0);
         0:回收 与父进程 属于同一个进程组的所有子进程
              	---子进程创建成功后，默认，会自动加入父进程进程组
         -1:回收所有子进程
             // 回收任意子进程（与wait(NULL)功能相同）
			waitpid(-1, &status, 0);
         <-1:回收任何一个进程组ID等于pid绝对值的子进程。
             // 等待进程组ID为1000的任意子进程
			waitpid(-1000, &status, 0);
          
    - wstatus:(传出参数)，用于回收子进程的状态，和wait的用法一样
    - options:
		WNOHANG（would not hang）---指定回收方式为 非阻塞
         0：同 wait()，阻塞父进程，等待子进程退出。
返回值：
    >0:表示成功回收的进程id
    -1：失败
    0:函数调用时参3指定了WNOHANG，子进程没有结束
```

```c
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
```

![image-20261219145316636](assets/image-20261219145316636.png)

再来演示waitpid回收N个子进程

```c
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

```

![image-20261219145659790](assets/image-20261219145659790.png)

可以发现这个回收是创建一个子进程然后回收一个子进程

```c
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
```

![image-20261219150232028](assets/image-20261219150232028.png)

这个就不是一个接一个的回收了。

看下流程：

**瞬间创建**：父进程极快连续 `fork` 5 次，**5 个子进程全部创建完毕**。此时子进程分别进入最后的else语句执行 `sleep(0) ~ sleep(4)`。

**循环回收**：此时i= 5，父进程进入 `while`，每秒用 `waitpid(WNOHANG)` 非阻塞检查一次。

**错峰退出**：

- t=0s：子1 睡醒打印并退出 → 父进程回收子1
- t=1s：子2 睡醒打印并退出 → 父进程回收子2
- t=2s：子3 睡醒打印并退出 → 父进程回收子3
- t=3s：子4 睡醒打印并退出 → 父进程回收子4
- t=4s：子5 睡醒打印并退出 → 父进程回收子5

**全部完成**：5个全部回收，打印“回收了所有的子进程”，父进程结束。

### 4.总结

**一次wait或waitpid调用，只能回收一个子进程！！！**

要想回收多个子进程------将wait、waitpid调用放于循环中。

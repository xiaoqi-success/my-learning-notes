# 📌 C 语言核心机制：时间处理完整详解

**📂 项目路径**：`C/time`

**🎯 项目背景：**
C 语言本身没有内置的"时间"类型，而是通过 `<time.h>` 提供了一套基于 `time_t`、`struct tm` 和 `clock_t` 的标准接口。

其核心逻辑是：用 `time_t` 表示从某个纪元（通常是 1970-01-01 UTC）起经过的秒数，用 `struct tm` 表示拆分后的年月日时分秒，用 `clock_t` 测量程序消耗的处理器时间。

做日志、定时器、超时判断都绕不开这套接口，而嵌入式板子上的时区、RTC、2038 问题又是高频踩坑点。

## 🌍 一、典型使用场景

1. **日志打时间戳**：`time()` + `localtime` + `strftime` 拼出 `2026-12-20 14:30:00` 这样的前缀，写进日志。
2. **测量代码耗时**：用 `clock()` 或 `clock_gettime(CLOCK_MONOTONIC)` 算一段代码跑了多久。
3. **定时器超时判断**：用单调时钟算时间间隔，避免系统时间被 NTP（网络时间协议） 改动导致逻辑错乱。

## 🛠️ 二、核心知识点拆解

### 1. 三种核心时间类型

C 标准定义了三种主要的时间表示方式，用途和精度各不相同。

**`time_t`：日历时间（秒级）**

标准里定义：从 `1970-01-01 00:00:00 UTC`（Epoch，纪元）到现在经过的**秒数**，类型是 `time_t`。

- `time_t` 本质一般是 `long` / `long long`，是一个整数；
- 它是 UTC（全世界统一的基准时间，不受时区、夏令时影响） 的值，不是本地时间。

一个历史遗留问题是 **2038 年问题**：如果 `time_t` 是 32 位有符号整数，它将在 2038 年 1 月 19 日溢出。现代 64 位系统已普遍使用 64 位 `time_t` 来避免此问题。

**`struct tm`：拆分时间（年月日时分秒）**

拆成年、月、日、时、分、秒、星期等，存在 `struct tm` 里面。分两种：

- UTC 分解时间：`gmtime` 系列
- 本地时区分解时间：`localtime` 系列

```c
struct tm {
    int tm_sec;   /* 秒 0~60，60 是闰秒 */
    int tm_min;   /* 分 0~59 */
    int tm_hour;  /* 时 0~23 */
    int tm_mday;  /* 当月日期 1~31 */
    int tm_mon;   /* 月份：0 = 一月，0~11 【重点坑】 */
    int tm_year;  /* 年份偏移：减去 1900，要 +1900 才是真实年份 */
    int tm_wday;  /* 星期：0 = 周日，0~6 */
    int tm_yday;  /* 一年中的第几天，0~365 */
    int tm_isdst; /* 夏令时标记：>0 生效，0 不生效，负数未知 */
};
```

**`clock_t`：处理器时间**

`clock_t` 用于测量程序自身消耗的 CPU 时间，而非日历时间。它的单位是"时钟 tick"，每秒的 tick 数由宏 `CLOCKS_PER_SEC` 定义。

将 `clock()` 的返回值除以 `CLOCKS_PER_SEC`，即可得到近似的秒数。

它适合用来测量一段代码的执行耗时，**但起点是程序启动，且不包含程序阻塞等待的时间。**

### 2. 标准 C 时间函数（C89/C99）

**`time()`：获取时间戳**

```c
time_t time(time_t *tloc);
```

- 如果 `tloc != NULL`：结果同时存到这个指针指向的变量；
- 如果是NULL就只靠返回值拿结果；
- 返回值：当前 Epoch 秒数（UTC）；
- 示例两种写法等价：

```c
time_t t;
t = time(NULL);
// 或者
time(&t);
```

坑：`time_t` 只有秒粒度；想要毫秒、微秒标准 C 没有，要用 POSIX 扩展。



**`localtime()`：时间戳 → 本地时间 struct tm**

```c
struct tm *localtime(const time_t *timer);
```

输入 `time_t` 时间戳，输出**本地时区**的分解时间。

**超级大坑（嵌入式面试高频）**：`localtime` 使用一个静态全局缓冲区！多线程同时调用会互相覆盖，不是线程安全。配套线程安全版本（POSIX）：`localtime_r`，自己提供缓冲区。



**`gmtime()`：时间戳 → UTC 时间 struct tm**

```c
struct tm *gmtime(const time_t *timer);
```

同样返回静态缓冲区，拿到的是 0 时区的时间，不受本机时区设置影响。线程安全版：`gmtime_r`。

|            | `localtime`                        | `gmtime`                            |
| ---------- | ---------------------------------- | ----------------------------------- |
| 输入       | `time_t *`                         | `time_t *`                          |
| 输出       | `struct tm *`                      | `struct tm *`                       |
| 时区       | **本地时区**（受系统时区设置影响） | **UTC（0 时区）**，不受本机时区影响 |
| 线程安全   | 否，返回静态缓冲区                 | 否，返回静态缓冲区                  |
| 线程安全版 | `localtime_r`                      | `gmtime_r`                          |

中国是东 8 区，UTC+8，所以：

```c
time_t t = 0;   // UTC 1970-01-01 00:00:00

struct tm *utc = gmtime(&t);      // tm_hour = 0
struct tm *loc = localtime(&t);   // tm_hour = 8（因为 UTC+8）
```



**`mktime()`：struct tm（本地时间） → time_t**

反向转换：把填好的本地 `struct tm` 换算成 Epoch 时间戳。注意：它会自动规范化 tm 成员，比如 `tm_mday = 32` 会自动进位到下个月。



**`asctime()`：struct tm → 固定格式字符串**

```c
char *asctime(const struct tm *tm);
```

输出固定样子：`Sun Dec 20 14:30:00 2026\n`。同样用静态缓冲区，不推荐产品代码用，格式固定不好改。



**`ctime()`：time_t → 固定格式本地时间串**

```c
char *ctime(const time_t *timer);
```

等价于 `asctime(localtime(timer))`，也是静态缓冲区、格式固定。



**`strftime()`：格式化时间（工程首选）**

自己定义输出格式，比 `asctime`/`ctime` 灵活得多。

```c
size_t strftime(char *s, size_t max, const char *format, const struct tm *tm);
```

`format` 常用占位：

| 格式 | 含义           |
| ---- | -------------- |
| `%Y` | 4 位年         |
| `%m` | 两位月份 01~12 |
| `%d` | 两位日期       |
| `%H` | 24 小时制      |
| `%M` | 分钟           |
| `%S` | 秒             |
| `%A` | 星期英文全称   |

示例：

```c
char buf[64];
strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
```



**`difftime()`：计算两个 time_t 的时间差**

```c
double difftime(time_t time1, time_t time0);
```

返回 `time1 - time0` 的秒数。标准规定用这个而不是直接减，因为某些平台 `time_t` 不一定是算术类型。

```c
double d = difftime(t2, t1);
long secs = (long)d;

long h = secs / 3600;
long m = (secs % 3600) / 60;
long s = secs % 60;
printf("%ld 小时 %ld 分 %ld 秒\n", h, m, s);
```

### 3. POSIX 扩展（Linux 常用，嵌入式必看）

标准 C 只有秒，做延时、计时、高精度日志就要下面这些。

**`gettimeofday`（老接口，不推荐新代码）**

```c
int gettimeofday(struct timeval *tv, struct timezone *tz);
struct timeval {
    time_t      tv_sec;  /* 秒 */
    suseconds_t tv_usec; /* 微秒 */
};
```

可以拿到微秒。man 手册提示：新程序优先用 `clock_gettime`。

**`clock_gettime`（推荐高精度时间）**

```c
int clock_gettime(clockid_t clk_id, struct timespec *ts);
struct timespec {
    time_t tv_sec;
    long   tv_nsec; /* 纳秒 */
};
```

常用 `clk_id`：

- `CLOCK_REALTIME`：墙上时间（系统时间，可以被用户 /ntp 修改，会跳变），日志打时间一般用这个；
- `CLOCK_MONOTONIC`：单调时钟，开机开始递增，**不受系统时间修改影响**，用来计算时间间隔、超时判断；(monotonic单一变化的)
- `CLOCK_BOOTTIME`：包含休眠时间的单调时钟（新版 Linux）。

区分重点：

- 打日志、给用户看时间：`CLOCK_REALTIME`
- 计算一段代码耗时、定时器超时：`CLOCK_MONOTONIC`，避免系统调时间导致逻辑错乱。

**`clock()` 函数（标准 C，CPU 时间）**

```c
clock_t clock(void);
```

返回进程占用的 CPU 时间，不是墙上时间！适合评估一段代码消耗多少 CPU，不是看现实过了多久。除以 `CLOCKS_PER_SEC` 得到秒。

```c
clock_t start = clock();
// 要测的代码
func();
clock_t end = clock();
// 计算消耗的 CPU 秒数
// `end - start`：得到两次之间进程占用的时钟滴答数
// 除以 `CLOCKS_PER_SEC`：换算成秒
// `CLOCKS_PER_SEC` 是宏，代表一秒有多少个时钟滴答，固定为 1000000（绝大多数平台）
double cpu_sec = (double)(end - start) / CLOCKS_PER_SEC;
```

### 4. 线程安全版本汇总

标准函数返回静态缓冲区，多线程日志会乱掉：

- `localtime_r`

  ```c
  #include <time.h>
  // **第 1 个参数 `timer`**：指针，指向 `time_t` 类型，存的是自 Epoch（1970‑01‑01 UTC）以来的秒数
  // **第 2 个参数 `result`**：指针，指向你自己提供的一块 `struct tm` 内存，函数把拆分后的年、月、日、时、分、秒填进去
  struct tm *localtime_r(const time_t *restrict timer,
                         struct tm *restrict result);
  ```

- `gmtime_r`

- `asctime_r`

用法示例：

```c
time_t now = time(NULL);
struct tm tm_buf;
localtime_r(&now, &tm_buf);
```

`tm_buf` 是你自己栈上或者堆上分配的，不会被别的线程覆盖。

## ⚠️ 三、实战避坑与进阶指南

### 🚨 坑点 1：localtime 非线程安全，多线程日志时间错乱

- **现象**：多线程同时调 `localtime`，各线程拿到的 `tm` 内容互相覆盖，时间错乱。
- **原因**：`localtime` 返回静态全局缓冲区，所有线程共用同一块内存。
- **✅ 解决方案**：用 `localtime_r(&now, &tm_buf)`，缓冲区自己提供。

### 🚨 坑点 2：tm_mon 和 tm_year 不是直觉值

- **现象**：打印出来月份少 1，年份是 126 这种怪数。
- **原因**：`tm_mon` 是 0~11（0 = 一月），`tm_year` 是减去 1900 的偏移。
- **✅ 解决方案**：输出时 `tm_mon + 1`、`tm_year + 1900`。

### 🚨 坑点 3：只有秒，没有毫秒

- **现象**：想要 `2026-12-20 14:26:11.123` 这种带毫秒的日志，`time + localtime` 做不到。
- **原因**：`time_t` 只有秒粒度，标准 C 没有毫秒接口。
- **✅ 解决方案**：用 `clock_gettime(CLOCK_REALTIME, &ts)`，`ts.tv_nsec / 1000000` 取毫秒。

### 🚨 坑点 4：用 CLOCK_REALTIME 算耗时，系统改时间后逻辑错乱

- **现象**：NTP 校时后，超时判断突然提前触发或永不触发。
- **原因**：`CLOCK_REALTIME` 是墙上时间，会被用户/NTP 修改，会跳变。
- **✅ 解决方案**：算间隔、超时判断用 `CLOCK_MONOTONIC`；打日志给用户看才用 `CLOCK_REALTIME`。

### 🚨 坑点 5：嵌入式板子没有 RTC、没有时区文件

- **现象**：断电重启后时间变成 1970；`localtime` 出来一直是 UTC，不是本地时间。
- **原因**：开发板没有 RTC 断电时间丢失，根文件系统经常没有 zoneinfo。
- **✅ 解决方案**：需要 NTP 同步或手动设置时间；没有时区文件时要么自己处理时区偏移，要么直接用 UTC 打日志。

### 🚨 坑点 6：2038 年问题

- **现象**：32 位 `time_t` 在 2038-01-19 溢出。
- **原因**：32 位有符号整数最大只能表示到 2038 年。
- **✅ 解决方案**：新交叉工具链大多用 64 位 `time_t`，确认工具链配置即可。

## 💻 四、核心代码实现

### 1. 标准 C：获取时间戳并格式化输出

```c
time_t now = time(NULL);           // 获取 Epoch 秒数
struct tm *tm = localtime(&now);   // 转本地分解时间（注意非线程安全）

char buf[64];
strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm); // 工程首选格式化
printf("当前时间：%s\n", buf);
```

### 2. 时间差计算

```c
double d = difftime(t2, t1);
long secs = (long)d;

long h = secs / 3600;
long m = (secs % 3600) / 60;
long s = secs % 60;
printf("%ld 小时 %ld 分 %ld 秒\n", h, m, s);
```

### 3. 项目 variable_para 日志代码里的坑与改进

原代码

```c
time_t now = time(NULL);
struct tm *tm = localtime(&now);
```

问题：

1. 多线程下，别的线程调用 `localtime`，`tm` 指向的静态内容会被改写，时间错乱；
2. `localtime` 依赖系统时区文件，板子没有配置时区时，时间可能不是预期本地时间；
3. 只有秒，没有毫秒，如果想要 `2026-12-20 14:26:11.123` 这种带毫秒的日志，`time + localtime` 不够，要 `clock_gettime`。

改一个安全、带毫秒的版本：

```c
#include <stdio.h>
#include <stdarg.h>
#include <time.h>

static void log_print(log_level_t level, const char *fmt, va_list ap)
{
    const char *lvl_str[] = {"DBG","INF","WRN","ERR"};
    struct timespec ts;
    struct tm tm_buf;
    clock_gettime(CLOCK_REALTIME, &ts);   // 纳秒级墙上时间
    localtime_r(&ts.tv_sec, &tm_buf);     // 线程安全，自己提供缓冲区

    char tmp[256];
    snprintf(tmp, sizeof(tmp),
             "[%04d-%02d-%02d %02d:%02d:%02d.%03d] %s ",
             tm_buf.tm_year + 1900,
             tm_buf.tm_mon + 1,
             tm_buf.tm_mday,
             tm_buf.tm_hour,
             tm_buf.tm_min,
             tm_buf.tm_sec,
             (int)(ts.tv_nsec / 1000000),
             lvl_str[level]);

    fputs(tmp, level == LOG_ERR ? stderr : stdout);
    vfprintf(level == LOG_ERR ? stderr : stdout, fmt, ap);
}
```

流程：

1. `clock_gettime(CLOCK_REALTIME, &ts)` 拿到秒 + 纳秒；
2. `localtime_r(&ts.tv_sec, &tm_buf)` 用自己栈上的 `tm_buf` 存分解时间，线程安全；
3. `snprintf` 拼前缀，`tm_year + 1900`、`tm_mon + 1` 修正偏移，`ts.tv_nsec / 1000000` 取毫秒；
4. `fputs` 输出前缀，`vfprintf` 输出正文，错误级别走 stderr。

## 五、一张对比表（面试常问）

| 函数                             | 粒度   | 是否可被系统修改 | 用途              | 线程安全（原生） |
| -------------------------------- | ------ | ---------------- | ----------------- | ---------------- |
| `time()`                         | 秒     | 是               | 获取墙上时间戳    | 安全（只返回值） |
| `localtime`                      | 秒     | 是               | 转本地分解时间    | 否，静态缓冲区   |
| `gmtime`                         | 秒     | 是               | 转 UTC 分解时间   | 否               |
| `clock_gettime(CLOCK_REALTIME)`  | 纳秒   | 是               | 高精度墙上时间    | 安全             |
| `clock_gettime(CLOCK_MONOTONIC)` | 纳秒   | 否               | 计时、超时        | 安全             |
| `clock()`                        | 看平台 | 无关             | 进程 CPU 耗时统计 | 一般安全         |

## 六、补充嵌入式板上额外问题

1. 开发板没有 RTC：断电后时间丢失，启动时间是 1970；需要 NTP 同步或者手动设置时间；
2. 时区：嵌入式根文件系统经常没有 zoneinfo，`localtime` 一直是 UTC；这时要么自己处理时区偏移，直接用 UTC 打日志；
3. 闰秒：绝大多数业务不用关心，内核会平滑处理；
4. 时间溢出：老 32 位 `time_t` 会遇到 2038 年问题，现在新交叉工具链大多用 64 位 `time_t`。

## 七、示例代码

```c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h> // gettimeofday 需要 

// 日志级别 + 线程安全带毫秒日志封装
typedef enum{
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERR
}log_level_t;

static void log_print(log_level_t level,const char *fmt,va_list ap){
    const char *lvl_str[] = {"DBG","INF","WRN","ERR"};// 级别文字映射表
    struct timespec ts; // 存放带纳秒的时间，tv_sec是秒，tv_nsec是纳秒
    struct tm tm_buf;// 存放拆分后的年月日时分秒
    clock_gettime(CLOCK_REALTIME,&ts);// 获取墙上真实事件（系统时间）
    localtime_r(&ts.tv_sec,&tm_buf);// 线程安全，把epoch秒转为本地时区时间，结果存入tm_buf
    char tmp[256];
    snprintf(tmp,sizeof(tmp),
            "[%04d-%02d-%02d %02d:%02d:%02d.%03d] %s ",
             tm_buf.tm_year + 1900,                         // tm_year 是减去 1900 的偏移，还原成真实年份
             tm_buf.tm_mon + 1,                             // tm_mon 范围 0~11，+1 转为 1~12 月份
             tm_buf.tm_mday,                                // 当月几号，范围 1~31，不用偏移
             tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec, // 时、分、秒
             (int)(ts.tv_nsec / 1000000),                   // 纳秒除以 1000000，换算成毫秒
             lvl_str[level]);                               // 拼接日志级别字符串)
    FILE *out = (level == LOG_ERR ? stderr : stdout);// 错误输出stderr，其余stdout
    fputs(tmp,out);// 输出时间前缀字符串
    vfprintf(out,fmt,ap);// 解析可变参数，输出日志内容，会消费ap
}
/**
 * @brief 调试日志对外接口
 * @param fmt 格式化字符串
 */
void log_dbg(const char *fmt,...){
    va_list ap;// 定义可变参数列表变量
    va_start(ap,fmt);// ap指向fmt后面第一个可变参数
    log_print(LOG_DEBUG,fmt,ap);// 调用底层打印函数    
    va_end(ap);// 清理可变参数列表，收尾
}
/**
 * @brief 信息日志对外接口
 * @param fmt 格式化字符串
 */
void log_info(const char *fmt,...){
    va_list ap;
    va_start(ap,fmt);
    log_print(LOG_INFO,fmt,ap);
    va_end(ap);
}
/**
 * @brief 警告日志对外接口
 * @param fmt 格式化字符串
 */
void log_warn(const char *fmt, ...){
    va_list ap;
    va_start(ap, fmt);
    log_print(LOG_WARN, fmt, ap);
    va_end(ap);
}
/**
 * @brief 错误日志对外接口
 * @param fmt 格式化字符串
 */
void log_err(const char *fmt, ...){
    va_list ap;
    va_start(ap, fmt);
    log_print(LOG_ERR, fmt, ap);
    va_end(ap);
}
/* ============ 1. time / localtime / gmtime / strftime ============ */
/**
 * @brief 演示基础时间函数：time、localtime、gmtime、strftime、asctime、ctime
 */
static void demo_basic_time(void){

    log_info("===== 1. time / localtime / gmtime / strftime =====\n");

    time_t now = time(NULL);// 获取时间戳，从1970-01-01 UTC开始的秒数
    struct tm *loc = localtime(&now);// 转为本地时区时间，非线程安全，使用静态缓冲区
    struct tm *utc = gmtime(&now);// 转为UTC 0时区时间，同样非线程安全

    char buf[64];
    strftime(buf,sizeof(buf),"%Y-%m-%d %H:%M:%S",loc);
    log_info("localtime:%s\n",buf);

    strftime(buf,sizeof(buf),"%Y-%m-%d %H:%M:%S",utc);
    log_info("gmtime   :%s(UTC)\n",buf);
    log_info("tm_year=%d(真实=%d) tm_mon=%d(真实=%d) tm_wday=%d\n",
                loc->tm_year,loc->tm_year + 1900,
                loc->tm_mon,loc->tm_mon + 1,
                loc->tm_wday);

    log_info("asctime(localtime):%s",asctime(loc));// 把tm结构体转为固定格式字符串
    log_info("ctime(now)        :%s",ctime(&now));// 时间戳直接转本地时间字符串
}
/* ============ 2. 线程安全版本 localtime_r / gmtime_r ============ */
/**
 * @brief 演示带 _r 的可重入（线程安全）时间转换函数
 */
static void demo_thread_safe(void){

    log_info("===== 2. localtime_r / gmtime_r =====\n");

    time_t now = time(NULL);
    struct tm tm_local,tm_utc;// 自己定义两个缓冲区，交给_r函数填充

    localtime_r(&now,&tm_local);// 线程安全，输出到自己提供的tm_local
    gmtime_r(&now,&tm_utc);// 线程安全，输出到自己提供的tm_utc

    char b1[64],b2[64];// 两个缓冲区，分别放本地、UTC时间串
    strftime(b1, sizeof(b1), "%Y-%m-%d %H:%M:%S", &tm_local);
    strftime(b2, sizeof(b2), "%Y-%m-%d %H:%M:%S", &tm_utc);
    log_info("localtime_r: %s\n", b1);
    log_info("gmtime_r   : %s\n", b2);
}
/* ============ 3. mktime + difftime ============ */
/**
 * @brief 演示 mktime（本地时间转时间戳）、difftime（求时间差）
 */
static void demo_mktime_difftime(void){

    log_info("===== 3. mktime / difftime =====\n");

    struct tm t = {0};              // 初始化 tm 结构体清零
    t.tm_year = 2026 - 1900;        // 年份赋值：减去 1900
    t.tm_mon  = 12 - 1;             // 12 月，填 11
    t.tm_mday = 20;                 // 日期 20 号
    t.tm_hour = 14;                 // 小时 14
    t.tm_min  = 30;                 // 分钟 30
    t.tm_sec  = 0;                  // 秒 0
    t.tm_isdst = -1;                // -1：交给系统自动判断是否夏令时

    time_t t2 = mktime(&t);         // 本地 tm 结构 → 转为 epoch 时间戳
    log_info("mktime(2026-12-20 14:30:00) = %ld\n", (long)t2);

    time_t t1 = time(NULL);         // 获取当前时刻时间戳
    double d = difftime(t2, t1);    // 计算两个时间戳差值，返回 double
    long secs = (long)d;            // 转为整数秒
    if (secs < 0) { secs = -secs; } // 取绝对值，不管时间在前还是在后
    long h = secs / 3600;           // 换算小时
    long m = (secs % 3600) / 60;    // 换算分钟
    long s = secs % 60;             // 换算剩余秒
    log_info("与当前时间差约：%ld 小时 %ld 分 %ld 秒\n", h, m, s);

    struct tm bad = {0};            // 演示 mktime 自动归一化
    bad.tm_year = 2026 - 1900;
    bad.tm_mon  = 0;
    bad.tm_mday = 32;               // 1 月 32 号，非法日期，mktime 会自动进位
    bad.tm_isdst = -1;
    mktime(&bad);                   // 自动规范化日期
    log_info("mktime 规范化 tm_mday=32 -> %04d-%02d-%02d\n",
             bad.tm_year + 1900, bad.tm_mon + 1, bad.tm_mday);
}
/* ============ 4. gettimeofday（老接口，微秒） ============ */
/**
 * @brief 演示 gettimeofday，旧接口，获取微秒级墙上时间
 */
static void demo_gettimeofday(void)
{
    log_info("===== 4. gettimeofday =====\n");
    struct timeval tv;              // tv_sec 秒，tv_usec 微秒
    if (gettimeofday(&tv, NULL) == 0) { // 获取时间，第二个参数时区传 NULL
        log_info("tv_sec=%ld tv_usec=%ld\n",
                 (long)tv.tv_sec, (long)tv.tv_usec);
    }
}
/* ============ 5. clock_gettime：REALTIME vs MONOTONIC 测耗时 ============ */
/**
 * @brief 演示 clock_gettime 两个常用时钟：墙上时间、单调时钟（适合计时）
 */
static void demo_clock_gettime(void){
    log_info("===== 5. clock_gettime =====\n");
    struct timespec r1,r2;
    clock_gettime(CLOCK_REALTIME,&r1);// 获取墙上事件，可被修改
    clock_gettime(CLOCK_MONOTONIC,&r2);// 单调时钟：开机后一直递增，不受系统改时间影响
    log_info("CLOCK_REALTIME :%ld.%09ld\n",(long)r1.tv_sec,r1.tv_nsec);
    log_info("CLOCK_MONOTONIC :%ld.%09ld(开机后单调递增)\n",(long)r2.tv_sec,r2.tv_nsec);

    struct timespec s,e;
    clock_gettime(CLOCK_MONOTONIC,&s);// 计时起点，优先单调时钟
    volatile long sum = 0;// volatile防止编译器循环优化删掉
    for(long i = 0;i < 10000000;i++)
        sum += i;
    clock_gettime(CLOCK_MONOTONIC,&e);// 计时终点
    double cost = (e.tv_sec - s.tv_sec) + (e.tv_nsec - s.tv_nsec) / 1e9;// 计算总耗时（秒）
    log_info("循环耗时（CLOCK_MONOTONIC）：%.6f 秒\n",cost);
}
/* ============ 6. clock()：进程 CPU 时间 ============ */
/**
 * @brief 演示 clock()，统计进程占用 CPU 的时间（不是墙上流逝时间）
 */
static void demo_clock(void)
{
    log_info("===== 6. clock() CPU 时间 =====\n");

    clock_t c1 = clock();           // 记录进程 CPU 时间起点
    volatile long sum = 0;
    for (long i = 0; i < 20000000; i++) 
        sum += i;
    clock_t c2 = clock();           // 记录进程 CPU 时间终点

    double cpu_sec = (double)(c2 - c1) / CLOCKS_PER_SEC; // 换算成秒
    log_info("CLOCKS_PER_SEC=%ld, CPU 耗时=%.6f 秒\n",(long)CLOCKS_PER_SEC, cpu_sec);
}
/* ============ 7. 多线程同时打日志，验证 localtime_r 线程安全 ============ */
/**
 * @brief 线程入口函数，循环打印日志
 * @param arg 传入线程编号指针
 * @return 线程返回值
 */
static void *thread_log(void *arg){
    int id = *(int *)arg;           // 取出线程编号
    for (int i = 0; i < 3; i++) {   // 循环打印 3 条日志
        log_info("thread-%d 第 %d 条日志\n", id, i);
        // usleep(1000);  // 废弃，注释掉
        struct timespec ts_sleep = {0, 1000 * 1000}; // 1ms = 1000000 纳秒
        nanosleep(&ts_sleep, NULL);
    }
    return NULL;
}
/**
 * @brief 启动多条线程并发打印日志，验证 _r 系列可重入安全
 */
static void demo_multithread_log(void){
    log_info("===== 7. 多线程日志（localtime_r 线程安全） =====\n");
    pthread_t th[4];                // 存放 4 个线程 ID
    int ids[4];                     // 给每个线程单独保存编号，避免指针覆盖问题
    for (int i = 0; i < 4; i++) {
        ids[i] = i + 1;
        pthread_create(&th[i], NULL, thread_log, &ids[i]); // 创建线程
    }
    for (int i = 0; i < 4; i++) {
        pthread_join(th[i], NULL);  // 主线程等待子线程全部结束
    }
}

int main(void)
{

    demo_basic_time();
    demo_thread_safe();
    demo_gettimeofday();
    demo_clock_gettime();
    demo_clock();
    demo_multithread_log();

    log_info("===== 全部演示结束 =====\n");
    
    return 0;
}

```

![image-20261220170254977](assets/image-20261220170254977.png)
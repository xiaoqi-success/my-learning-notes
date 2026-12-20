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

#include <linux/module.h> // 任何内核模块都必须包含，提供MODULE_LICENSE宏
#include <linux/platform_device.h> // 平台设备驱动框架（用于和设备树匹配）
#include <linux/fs.h> // 文件系统相关，包含file_operations结构体
#include <linux/gpio/consumer.h> // GPIO消费者接口（即gpiod_系列函数）
#include <linux/uaccess.h> // 提供copy_from_user等函数，用于内核与用户空间的数据交互
#include <linux/cdev.h>

// 全局变量，这些变量在驱动的整个生命周期内都存在
static dev_t devno; // 设备号（包含主设备号和次设备号）
static struct cdev myled_cdev; // 字符设备结构体，代表我们注册的字符设备
static struct class *myled_class; // 设备类，用在/sys/class下自动创建设备节点（比如/dev/myled）
static struct gpio_desc *led_gpiod; // GPIO描述符指针，用于指向我们从设备树获取的LED引脚

// 文件操作函数集：当用户空间操作 /dev/myled 时，内核会调用这里面对应的函数

/*
 * myled_write: 当应用程序调用 write(/dev/myled, ...) 时触发
 * @file: 文件指针
 * @buf: 用户空间传进来的数据缓冲区（用户空间的地址，内核不能直接读！）
 * @count: 用户请求写入的字节数
 * @ppos: 文件偏移量（这里用不到）
 * 返回值：成功返回写入的字节数，失败返回负的错误码
 */
static ssize_t myled_write(struct file *file,const char __user *buf,size_t count,loff_t *ppos){
    // 规定一次只能写一个字符（'0'或者'1'），多写少写都不行
    char val;// 用于存放从用户空间拷贝过来的那个字符
    // 最核心的一步：把数据从用户空间拷贝到内核空间
    // 绝对不能直接读buf，因为用户空间内存不受内核信任
    if(copy_from_user(&val,buf,1)){
        return -EFAULT; // EFAULT 意思是 Bad address（错误的地址）
    }
    // 根据用户传进来的字符，控制GPIO电平
    if(val == '0'){
        // 因为设备树里写了GPIO_ACTIVELOW(低电平有效)
        // gpio_set_value会自动处理极性，传入0意味着逻辑低，物理上会输出高电平（灭灯）
        gpiod_set_value(led_gpiod,0);
    }else if(val == '1'){
        // 传入1代表着逻辑高，物理上会输出低电平（亮灯）
        gpiod_set_value(led_gpiod,1);
    }
    // 告诉用户空间，你发来的这个1字节，我成功处理了
    return count;
}

/* 当应用程序调用 open("/dev/myled", ...) 时触发 */
static int myled_open(struct inode *inode, struct file *file)
{
    // 这里我们不需要做任何特殊的初始化工作，直接返回成功即可
    return 0;
}

/* 当应用程序调用 close("/dev/myled") 时触发 */
static int myled_release(struct inode *inode, struct file *file)
{
    return 0;
}

// 设置字符设备驱动的灵魂，把上面写的各个操作函数挂载到这个结构体上
// 内核在收到用户对/dev/myled的操作时，就是查这个表来决定调用哪个函数
static struct file_operations myled_fops = {
    .owner = THIS_MODULE, // 固定填THIS_MODULE，防止模块在使用时被卸载
    .open = myled_open, // 绑定open函数
    .write = myled_write, // 绑定write函数，也就是说在C程序使用write函数的时候会自动绑定到myled_write函数上进行操作
    .release = myled_release, // 绑定close函数
};

// 平台驱动核心函数：当设备树匹配成功后，内核自动调用 probe 函数

/*
 * myled_probe: 设备树里 compatible = "imx6ull,myled" 与驱动匹配时，此函数被内核调用
 * @pdev: 指向平台设备的指针（代表设备树里那个具体的 myled 节点）
 */
 static int myled_probe(struct platform_device *pdev){
    int ret;// 用于接收各种函数的返回值，判断是否出错
    // 【重要】从设备树节点中提取名为led的GPIO，并申请所有权
    // 第二个参数led对应设备树立的led-gpio属性（去掉-gpios后缀）
    // 第三个参数GPIO_OUT_HIGH表示申请成功后，立即把引脚设置为逻辑输出高（初始化状态）
    led_gpiod = devm_gpiod_get(&pdev->dev,"led",GPIOD_OUT_HIGH);
    if(IS_ERR(led_gpiod)){
        // 如果提取失败（比如引脚被别的驱动占用了），打印错误信息
        dev_err(&pdev->dev,"获取gpio失败\n");
        return PTR_ERR(led_gpiod);// 把错误码返回给内核
    }
    // 动态分配设备号（内核自动帮我们找空闲的主设备号，次设备号从0开始，分配1个）
    ret = alloc_chrdev_region(&devno,0,1,"myled");
    if (ret < 0)
        return ret; // 分配失败，直接返回错误码
    // 初始化cdev结构体，将它们与我们的文件操作函数集绑定
    cdev_init(&myled_cdev,&myled_fops);
    // 把字符设备添加到内核中，让系统知道有这么一个设备
    cdev_add(&myled_cdev,devno,1);
    // 创建设备类（会在/sys/class目录下生成myled_class目录）
    // 老式内核用class_create(THIS_MODULE,"myled_class"),新式内核要求使用class_create("myled_class")
    myled_class = class_create(THIS_MODULE,"myled_class");
    if(IS_ERR(myled_class)){
        // 如果创建失败，需要把之前申请的cdev和设备号都释放掉，避免资源泄露
        cdev_del(&myled_cdev);
        unregister_chrdev_region(devno,1);
        return PTR_ERR(myled_class);
    }
    // 在/dev目录下自动创建名为myled的设备节点
    // 这一操作依赖于udev/mdev机制，它们看到class和device的信息后会自动帮你mknod
    device_create(myled_class,NULL,devno,NULL,"myled");
    // 在系统日志里打印一句成功信息（可以用dmsg看到）
    dev_info(&pdev->dev,"myled probe ok\n");
    
    return 0;
 }

 /*
 * myled_remove: 当驱动被卸载（rmmod）或设备被拔出时，内核自动调用此函数
 */
 static int myled_remove(struct platform_device *pdev){
    // 清理顺序与probe中初始化的顺序正好相反（栈式清理）
    device_destroy(myled_class,devno);// 销毁设备节点
    class_destroy(myled_class);// 销毁设备类
    cdev_del(&myled_cdev);// 注销字符设备
    unregister_chrdev_region(devno,1);// 释放设备号
    // 注意：用devm_gpio_get申请的资源会被内核自动释放，不需要我们再手动调用gpiod_out
    dev_info(&pdev->dev,"myled remove\n");

    return 0;
 }

 // 驱动匹配与注册：告诉内核“我是谁”以及“我该跟谁匹配”
 /*
 * myled_of_match: 设备树匹配表
 * 内核在解析设备树时，如果发现某个节点的 compatible 字符串等于 "imx6ull,myled"，
 * 就会让这个驱动来接管这个设备，并执行 probe 函数。
 */
 static const struct of_device_id myled_of_match[] = {
    {.compatible = "imx6ull,myled"},// 这里的字符串必须与.dts文件里完全一致
    {} // 结束标记，必须留个空的
 };
 // 想模块系统声明这个匹配表，让depmod工具能找到它
 MODULE_DEVICE_TABLE(of,myled_of_match);

 /*
 * myled_driver: 平台驱动结构体，把驱动各要素组装在一起
 */
 static struct platform_driver myled_driver = {
    .probe = myled_probe,// 挂载prob函数
    .remove = myled_remove,// 挂载remove函数
    .driver = {
        .name = "myled_platform",// 驱动名字（内核外部使用）
        .of_match_table = myled_of_match,// 指定设备树匹配表
    },
 };

 // 宏：相当于在模块加载时，自动调用 platform_driver_register，
 // 模块卸载时自动调用 platform_driver_unregister
 module_platform_driver(myled_driver);

 // ============================================================================
 // 模块声明信息
 // ============================================================================
 MODULE_LICENSE("GPL");                    // 必须写 GPL，否则内核会“鄙视”你，很多接口用不了
 MODULE_AUTHOR("study");                   // 作者名字，随意写
 MODULE_DESCRIPTION("i.MX6ULL myled char driver"); // 模块描述，随便写
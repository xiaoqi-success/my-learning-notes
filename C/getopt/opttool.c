#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>// getopt 及 optarg/optind/opterr/optopt的声明

// 解析结果配置结构体
typedef struct{
    const char *in_dir;// -r输入目录
    const char *out_dir;// -o输出目录
    const char *text;// -p水印文字
    long max_count;// -n最多处理张数（0 = 不限）
    int verbose;// -v是否打印进度
}config_t;

// 打印帮助信息
static void print_help(const char *prog){
    fprintf(stderr,
            "用法：%s -r <输入目录> -o <输出目录> -p <水印文字> [选项]\n"
            " -r <dir>      输入图片目录（必填）\n"
            " -o <dir>      输出目录（必填）\n"
            " -p <text>     水印文字（必填）\n"
            " -n <num>      最多处理张数（默认 0 = 不限）\n"
            " -v            打印处理进度\n"
            " -h            显示帮助\n"
            "\n"
            "选项说明:\n"
            "  开关选项(-v/-h)不带值；带值选项(-r/-o/-p/-n)必须跟值。\n"
            "  支持 -o dir 与 -odir 两种写法；支持 -vh 合并开关。\n"
            "  -- 之后全部当作普通参数。\n",
            prog);

}
/*
 * 参数解析函数
 * 返回值：
 *   0 = 成功
 *   1 = 已打印帮助（-h），调用方正常退出
 *   2 = 参数错误
 */
static int parse_args(int argc,char * const argv[],config_t *cfg){
    int opt;// 必须用 int，不能用 char：要能装 -1
    memset(cfg,0,sizeof(*cfg));
    /*
     * opterr：出错时是否自动打印错误
     *   - 默认 1：getopt 遇到未知选项/缺值自动往 stderr 打英文错误。
     *   - 设 0  ：getopt 不打印，错误通过 '?'/':' 返回，由我们自定义中文提示。
     * 这里选"自己报错"，所以显式关掉自动打印。
     *
     * optstring 开头的 ':' 是 GNU 静默模式（与 opterr 配合）：
     *   - 缺值单独返回 ':'（否则未知/缺值都返回 '?'，无法区分）。
     *   - 同时也不自动打印。
     */
    opterr = 0; 
    /*
     * optstring = ":r:o:p:n:vh"
     *   ':' 开头  → 静默模式，缺值返回 ':'，未知返回 '?'，不自动打印
     *   r: o: p: n: → 带值选项（字母后有冒号），值进 optarg
     *   v h        → 开关选项（字母后无冒号），不带值
     *
     * 循环：getopt 每次解析一个选项并推进 optind，返回 -1 表示没有更多选项。
     */
    while((opt = getopt(argc,argv,":r:o:p:n:vh")) != -1){
        switch(opt){
            case 'r':cfg->in_dir = optarg;break;// 带值：optarg是-r后面的值
            case 'o':cfg->out_dir = optarg;break;
            case 'p':cfg->text = optarg;break;
            case 'v':cfg->verbose = 1;break;// 开关：不读optarg
            case 'n':{
                // 带值选项的值是字符串，需自己校验为非负整数
                char *end = NULL;
                errno = 0;
                // 把字符串 optarg 按十进制转成 long 整数，存进 v；end 用来检查"是否整个字符串都是数字"
                long v = strtol(optarg,&end,10);
                if(errno || end == optarg || *end != '\0' || v < 0){
                    fprintf(stderr,"参数错误：-n 需非负整数，收到 '%s'\n",optarg);
                    return 2;
                }
                cfg->max_count = v;
                break;
            }
            case 'h':
                print_help(argv[0]);
                return 1;// 特殊返回码：帮助已打印，正常退出
            case ':':
                fprintf(stderr,"参数错误：-%c 缺少参数\n",optopt);
                return 2;
            case '?':   // 未知参数，如：-z
                fprintf(stderr,"参数错误：位置选项 -%c\n",optopt);
                return 2;
            default:
                return 2;
        }
    }
    /*
     * 循环结束后 optind 指向第一个非选项参数。
     * 注意：GNU getopt 默认会重排 argv，把选项挪到前面、非选项挪到后面，
     *       所以即使命令行写成 "a.txt -v"，循环后 optind 也能正确指向 a.txt。
     *       若想保持原始顺序，可用 "+..." 的 optstring 或设 POSIXLY_CORRECT。
     */
    // 必填检查
    if(!cfg->in_dir || !cfg->out_dir || !cfg->text){
        fprintf(stderr,"缺少必填参数(-r/-o/-p都需要)\n");
        print_help(argv[0]);
        return 2;
    }
    // 剩余非选项参数：本工具不接受，警告并列出
    if(optind < argc){
        fprintf(stderr,"警告：忽略了多余参数：");
        for(int i = optind;i < argc;i++){
            fprintf(stderr,"%s",argv[i]);
        }
        fprintf(stderr,"\n");
    }
    return 0;// 成功
}


int main(int argc, char * const argv[])
{

    config_t cfg;
    int rc = parse_args(argc,argv,&cfg);
    if(rc == 1){
        return 0;// -h：已打印帮助
    }
    if(rc != 0){
        return rc;// 解析失败
    }
    if(cfg.verbose){
        fprintf(stderr,"输入 = %s 输出 = %s 水印 = %s 上限 = %ld\n",cfg.in_dir,cfg.out_dir,cfg.text,cfg.max_count);
    }
    // 真正遍历图片加水印的地方（不写了，需要引入第三方图像库或者字节解析PNG等图片）

    
    return 0;
}

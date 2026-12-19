#include<stdio.h>

int main(){

    printf("触发段错误测试\n");
    char *p = "test";  // 只读字符串,指针p存在栈上，里面存的是test在只读数据区的首地址
    p[0] = 'h';        // 这里会触发SIGSEGV（11）

    return 56;

}
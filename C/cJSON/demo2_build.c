#include <stdio.h>
#include "cJSON.h"
#include <stdlib.h>

int main(void)
{
    // 创建根对象
    cJSON *root = cJSON_CreateObject();
    if (root == NULL)
    {
        printf("create root object failed\n");
        return 1;
    }

    // 添加字符串字段
    cJSON_AddStringToObject(root, "name", "Awesome 4K");
    // 添加数字字段
    cJSON_AddNumberToObject(root, "width", 1920);

    // 创建数组
    cJSON *arr = cJSON_CreateArray();
    if (arr == NULL)
    {
        printf("create array failed\n");
        cJSON_Delete(root);
        return 1;
    }

    // 第一个分辨率对象
    cJSON *obj1 = cJSON_CreateObject();
    if (obj1)
    {
        cJSON_AddNumberToObject(obj1, "width", 1280);
        cJSON_AddNumberToObject(obj1, "height", 720);
        cJSON_AddItemToArray(arr, obj1);
    }

    // 第二个分辨率对象
    cJSON *obj2 = cJSON_CreateObject();
    if (obj2)
    {
        cJSON_AddNumberToObject(obj2, "width", 1920);
        cJSON_AddNumberToObject(obj2, "height", 1080);
        cJSON_AddItemToArray(arr, obj2);
    }

    // 把数组挂到根节点
    cJSON_AddItemToObject(root, "resolutions", arr);
    // 添加布尔值，规范使用 cJSON_True
    cJSON_AddBoolToObject(root, "enabled", cJSON_True);
    // 添加 null 字段
    cJSON_AddNullToObject(root, "note");

    // ========== 方式一：cJSON_Print ==========
    // 库内部 malloc，带缩进换行，适合调试查看
    char *fmt_buf = cJSON_Print(root);
    if (fmt_buf != NULL)
    {
        printf("===== cJSON_Print（格式化带缩进）=====\n");
        printf("%s\n", fmt_buf);
        free(fmt_buf);   // 库分配的字符串，需要手动 free
    }

    // ========== 方式二：cJSON_PrintUnformatted ==========
    // 库内部 malloc，紧凑无换行空格，网络报文常用
    char *unfmt_buf = cJSON_PrintUnformatted(root);
    if (unfmt_buf != NULL)
    {
        printf("===== cJSON_PrintUnformatted（压缩无格式）=====\n");
        printf("%s\n", unfmt_buf);
        free(unfmt_buf);
    }

    // ========== 方式三：cJSON_PrintPreallocated ==========
    // 缓冲区由调用者预先提供，库不调用 malloc，嵌入式常用
    // 第四个参数：1=格式化带缩进，0=压缩一行
    char pre_buf[1024];
    int ret = cJSON_PrintPreallocated(root, pre_buf, sizeof(pre_buf), 0);
    if (ret)
    {
        printf("===== cJSON_PrintPreallocated（预分配缓冲区）=====\n");
        printf("%s\n", pre_buf);
    }
    else
    {
        printf("cJSON_PrintPreallocated 缓冲区不足，输出失败\n");
    }

    // 递归释放整棵树，所有子节点自动释放
    cJSON_Delete(root);

    return 0;
}

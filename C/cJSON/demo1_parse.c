#include "cJSON.h"
#include <stdio.h>

int main(void)
{
    // JSON 常量字符串（手写，不是代码序列化生成）
    const char *json =
    "{"
    "  \"name\": \"Awesome 4K\","
    "  \"width\": 1920,"
    "  \"resolutions\": ["
    "    {\"width\":1280,\"height\":720},"
    "    {\"width\":1920,\"height\":1080}"
    "  ],"
    "  \"enabled\": true,"
    "  \"note\": null"
    "}";

    printf("原始JSON字符串：%s\n", json);

    // 反序列化：把JSON文本解析为 cJSON 节点树
    cJSON *root = cJSON_Parse(json);
    if (!root)
    {
        // 解析失败，打印出错位置
        printf("parse failed near :%s\n", cJSON_GetErrorPtr());
        return 1;
    }

    // 读取 name 字符串字段
    cJSON *name = cJSON_GetObjectItemCaseSensitive(root, "name");
    // 先判断节点存在 + 类型是字符串 + 字符串内容非空
    if (name != NULL && cJSON_IsString(name) && name->valuestring != NULL)
    {
        printf("name = %s\n", name->valuestring);
    }

    // 读取 width 数字字段
    cJSON *width = cJSON_GetObjectItemCaseSensitive(root, "width");
    if (width != NULL && cJSON_IsNumber(width))
    {
        // 规范读取：使用 cJSON_GetNumberValue
        double val = cJSON_GetNumberValue(width);
        printf("width = %d (double = %g)\n", (int)val, val);
    }

    // 读取 resolutions 数组
    cJSON *res = cJSON_GetObjectItemCaseSensitive(root, "resolutions");
    if (res != NULL && cJSON_IsArray(res))
    {
        int arr_size = cJSON_GetArraySize(res);
        printf("resolutions count = %d\n", arr_size);

        cJSON *item;
        // 遍历数组每一个元素
        cJSON_ArrayForEach(item, res)
        {
            cJSON *w = cJSON_GetObjectItemCaseSensitive(item, "width");
            cJSON *h = cJSON_GetObjectItemCaseSensitive(item, "height");

            int w_val = 0;
            int h_val = 0;
            if (w != NULL && cJSON_IsNumber(w))
            {
                w_val = (int)cJSON_GetNumberValue(w);
            }
            if (h != NULL && cJSON_IsNumber(h))
            {
                h_val = (int)cJSON_GetNumberValue(h);
            }
            printf("  %dx%d\n", w_val, h_val);
        }
    }

    // 读取 enabled 布尔字段
    cJSON *enabled = cJSON_GetObjectItemCaseSensitive(root, "enabled");
    if (enabled != NULL)
    {
        printf("enabled is true: %d\n", cJSON_IsTrue(enabled));
    }

    // 读取 note 字段，判断是否为 null
    cJSON *note = cJSON_GetObjectItemCaseSensitive(root, "note");
    if (note != NULL)
    {
        printf("note is null: %d\n", cJSON_IsNull(note));
    }

    // 释放 cJSON 解析树，防止内存泄漏
    cJSON_Delete(root);

    return 0;
}

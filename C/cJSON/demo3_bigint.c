// demo3_bigint.c
// 演示：超过 2^53 的整数在 double / cJSON 数字中的精度丢失问题
// 方案：大整数 ID 作为字符串传输，保证 uint64_t 全程精确
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>   // 用于 PRIu64，uint64_t 格式化宏
#include "cJSON.h"

int main(void) {
    // 2^53 + 1 = 9007199254740993
    // double 尾数只有 52 位，无法精确表示这个整数
    uint64_t id = 9007199254740993ULL;

    // 创建根 JSON 对象
    cJSON *root = cJSON_CreateObject();

    // 方案 A：放进 cJSON 数字节点
    // cJSON 数字底层存 double，大于 2^53 的整数会丢失精度
    cJSON_AddNumberToObject(root, "id_double", (double)id);

    // 方案 B：转为字符串存放，保证大整数精确传输
    char idstr[32];
    // PRIu64 是标准宏，适配不同平台 uint64_t，避免 %llu 平台不匹配
    snprintf(idstr, sizeof(idstr), "%" PRIu64, id);
    cJSON_AddStringToObject(root, "id_string", idstr);

    // 序列化为无格式紧凑 JSON
    char *out = cJSON_PrintUnformatted(root);
    if (out) {
        printf("serialized: %s\n", out);
        free(out);   // cJSON_Print 分配的内存需要手动释放
    }
    cJSON_Delete(root); // 释放 cJSON 树

    // 模拟接收方：解析一段 JSON 字符串
    const char *json =
        "{\"id_double\":9007199254740993,\"id_string\":\"9007199254740993\"}";
    cJSON *r2 = cJSON_Parse(json);
    if (!r2) {
        fprintf(stderr, "cJSON parse error\n");
        return 1;
    }

    // 取出两个字段
    cJSON *d = cJSON_GetObjectItemCaseSensitive(r2, "id_double");
    cJSON *s = cJSON_GetObjectItemCaseSensitive(r2, "id_string");

    // 解析数字版本：只能用来演示精度丢失，业务不可靠
    if (d) {
        printf("id_double parsed back: %f -> %" PRIu64 "\n",
               d->valuedouble, (uint64_t)d->valuedouble);
    }

    // 解析字符串版本：安全方案，先判断节点并且确认是字符串类型
    if (s && cJSON_IsString(s)) {
        // 字符串转 uint64_t
        uint64_t val = strtoull(s->valuestring, NULL, 10);
        printf("id_string parsed back: %" PRIu64 "\n", val);
    }

    cJSON_Delete(r2);
    return 0;
}

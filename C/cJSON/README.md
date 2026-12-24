# 📌 cJSON使用指南

**📂 项目路径**：`C/cJSON`

**🎯 项目背景：**
cJSON 用一棵 `struct cJSON` 树来表示任意 JSON 数据。它代码规模小、单文件集成成本极低，非常适合配置解析、网络协议数据交换、嵌入式设备等场景。理解“一切皆 `cJSON` 节点”的数据结构，是正确使用 cJSON、避免内存泄漏和崩溃的关键。

## 🌍 一、典型使用场景

1. **配置文件解析**：读取 JSON 格式的本地配置，解析后按 key 查找字段并做类型检查。
2. **网络协议数据交换**：将业务结构序列化为 JSON 字符串发送，接收端解析为 `cJSON` 树后取值。
3. **嵌入式/资源受限项目**：代码体积敏感、集成成本敏感，希望“拷两个文件即可使用”的轻量 JSON 库。
4. **快速构建 JSON 输出**：通过 `cJSON_AddStringToObject`、`cJSON_AddNumberToObject` 等辅助函数快速生成响应报文。

## 🛠️ 二、核心知识点与底层原理拆解

### 1. 数据结构：一切皆 `cJSON` 节点

cJSON 用一棵 `struct cJSON` 树来表示任意 JSON 数据，核心定义（简化）如下：

```c
typedef struct cJSON {
    struct cJSON *next, *prev;   // 兄弟节点双向链表
    struct cJSON *child;         // 子节点链表头（对象/数组）
    int type;                    // 节点类型
    char *valuestring;           // type == String 时的值
    int valueint;                // type == Number 时的整数值
    double valuedouble;          // type == Number 时的浮点值
    char *string;                // 若节点是对象的成员，此处为 key 名
} cJSON;
```

关键设计要点：

- **兄弟链与子链**：同一个对象/数组下的成员通过 `next`/`prev` 构成双向链表；`child` 指向该对象/数组的第一个成员。`child` 节点的 `prev` 恒为 `NULL`，其 `next` 继续串联后续兄弟。
- **类型标记 `type`**：决定如何解读联合体中有效的字段。cJSON 内部用 `cJSON_True`、`cJSON_False`、`cJSON_NULL`、`cJSON_Number`、`cJSON_String`、`cJSON_Array`、`cJSON_Object` 等位标志区分类型。
- **数值统一存储为 `double`**：这是 cJSON 最重要的设计约束之一，`valueint` 是 `valuedouble` 的截断结果，写入 `valueint` 时 `valuedouble` 也会被同步更新。
- **对象的 key 存放在 `string` 字段**：`cJSON_GetObjectItem` 系列函数通过遍历 `child` 链表，逐节点 `strcmp(node->string, key)` 来查找成员。这意味着对象成员查找是 **O(n)** 的。

### 2. API 工作流：解析、操作、生成

#### 解析（反序列化）

| 函数                                           | 用途                                       | 关键点                              |
| ---------------------------------------------- | ------------------------------------------ | ----------------------------------- |
| `cJSON_Parse(str)`                             | 解析以 `\0` 结尾的 JSON 字符串             | 最常用；返回根节点，失败返回 `NULL` |
| `cJSON_ParseWithLength(str, len)`              | 解析指定长度的缓冲区                       | 适用于非 `\0` 结尾的数据            |
| `cJSON_ParseWithOpts(str, &end, require_null)` | 可控制尾部数据是否报错，并返回解析结束位置 | **线程安全**的错误定位方式          |

解析成功后，**调用方拥有整棵树的所有权**，必须在使用完毕后调用 `cJSON_Delete(root)`。

#### 访问与遍历

- **对象成员查找**：`cJSON_GetObjectItemCaseSensitive(root, "key")` 区分大小写；`cJSON_GetObjectItem` 不区分。二者均为链表线性遍历。
- **数组访问**：`cJSON_GetArraySize(arr)` + `cJSON_GetArrayItem(arr, index)`。
- **统一遍历**：`cJSON_ArrayForEach(item, array)` 宏可同时用于数组和对象（对象中 `item->string` 为 key）。
- **类型安全检查**：**永远不要直接读取 `valuestring` 或 `valueint`**，应先 `cJSON_IsString(node)` / `cJSON_IsNumber(node)` 确认类型，再取值。直接访问未校验的字段是崩溃和未定义行为的常见来源。

#### 构建与生成（序列化）

两种构建风格并存：

**手动风格**（精细控制，显式管理所有权）：

```c
cJSON *root = cJSON_CreateObject();
cJSON *name = cJSON_CreateString("Awesome 4K");
cJSON_AddItemToObject(root, "name", name);  // 所有权转移给 root
```

**辅助函数风格**（一行完成创建 + 添加，更简洁）：

```c
cJSON_AddStringToObject(root, "name", "Awesome 4K");
cJSON_AddNumberToObject(root, "width", 1920);
cJSON *arr = cJSON_AddArrayToObject(root, "resolutions");
```

生成字符串：

- `cJSON_Print(root)`：带缩进的格式化输出，返回堆分配的 `char *`，**调用方必须 `free` / `cJSON_free`**。
- `cJSON_PrintUnformatted(root)`：紧凑输出，减少传输体积。
- `cJSON_PrintPreallocated(root, buf, len, fmt)`：**完全避免动态分配**，将输出写入调用方提供的缓冲区，适合内存受限或实时性要求高的场景。

### 3. 内存管理模型（最易出错的部分）

cJSON **没有垃圾回收，没有引用计数，没有智能指针**。所有内存都由显式的所有权规则支配。

#### `cJSON_Delete` 与 `cJSON_free` 的分工

| 函数                     | 释放对象                                                     | 典型场景                                                     |
| ------------------------ | ------------------------------------------------------------ | ------------------------------------------------------------ |
| **`cJSON_Delete(node)`** | 整棵子树（当前节点 + 所有 `child` + 兄弟链 + 各节点 `valuestring`） | 释放 `cJSON_Parse` 返回的根、`cJSON_Create*` 创建的独立节点树 |
| **`cJSON_free(ptr)`**    | 单个独立内存块                                               | 释放 `cJSON_Print` / `cJSON_PrintUnformatted` 返回的字符串   |

**绝对不要混用**：用 `cJSON_Delete` 释放 `cJSON_Print` 的字符串、或用 `cJSON_free` 直接释放节点指针，都会导致泄漏或野指针崩溃。

#### 所有权转移与查询节点的陷阱

- **`cJSON_AddItemToObject/Array(parent, item)` 转移所有权**：调用后 `item` 的生命周期由 `parent` 接管。此后**不应再单独 `cJSON_Delete(item)`**，否则 `parent` 释放时会重复释放。
- **查询接口返回的节点指针是“借用”**：`cJSON_GetObjectItem` / `cJSON_GetArrayItem` 返回的指针归根节点所有，**不需要也不应该单独释放**；根节点 `cJSON_Delete` 时会统一回收。单独释放子节点会导致后续根节点释放时崩溃。
- **C++ 场景的隐蔽泄漏**：`std::string s = cJSON_Print(root);` 看似自动管理，实则 `cJSON_Print` 返回的原始 `char *` 已被拷贝走但**未被释放**，每调用一次泄漏一块与 JSON 等大的堆内存。正确写法是先接住原始指针，构造 `std::string` 后立刻 `free(原始指针)`。

#### 自定义分配器（`cJSON_InitHooks`）

cJSON 默认使用 `malloc`/`free`。在嵌入式 RTOS 或需要内存池的场景中，可在**任何 cJSON 操作之前**通过 `cJSON_InitHooks` 全局替换：

```c
cJSON_Hooks hooks = { .malloc_fn = my_malloc, .free_fn = my_free };
cJSON_InitHooks(&hooks);
```

此后 `cJSON_Parse`、`cJSON_Create*`、`cJSON_Print` 全部经由自定义分配器。若之后传入 `NULL` 可恢复默认 libc 分配器。**`cJSON_InitHooks` 本身不是线程安全的**，必须在多线程使用 cJSON 之前完成调用。

## ⚠️ 三、实战避坑与进阶指南

### 🚨 坑点 1：数值精度——`double` 的 53 位天花板

JSON 规范不区分整数与浮点数，cJSON 统一用 `double` 存储所有数字。这意味着：

- **大于 2^53（约 9×10¹⁵）的整数会丢失低位精度**。`uint64_t` 时间戳、雪花 ID 等大整数直接 `cJSON_AddNumberToObject` 后，序列化再解析回来的值可能已经改变。
- **规避方式**：将大整数**作为字符串**存入 JSON（如 `"id": "1234567890123456789"`），接收方按字符串读取后再用 `strtoull` 还原。
- 官方仅保证 IEEE754 `double` 实现下的行为正确性，其他浮点格式不在支持范围内。

### 🚨 坑点 2：线程安全——默认不安全

cJSON 的内部链表结构**没有锁保护**，多线程并发读写（尤其是并发修改）会破坏链表指针，导致遍历崩溃或输出损坏。官方给出的“有条件线程安全”场景是：

- 从不调用 `cJSON_GetErrorPtr`（使用 `cJSON_ParseWithOpts` 的 `return_parse_end` 替代，避免全局错误状态）；
- `cJSON_InitHooks` 只在任何线程使用 cJSON **之前**调用一次。

除此之外，**对同一棵树的并发修改必须由调用方用互斥锁或临界区保护**。仅保护“复制”操作而放任“写入”操作并发，并不能避免读到不完整结构。

### 🚨 坑点 3：递归深度与栈溢出

`cJSON_Parse` 和 `cJSON_Delete` 内部以**递归**方式处理嵌套结构。`CJSON_NESTING_LIMIT` 默认限制为 **1000** 层，但解析时的实际递归深度仍可能耗尽嵌入式任务有限的栈空间。在 MCU 上解析较大或较深的 JSON 时，**将解析缓冲区放在堆上而非栈上**是必要的防御措施。

此外，`cJSON_Compare()` 在历史版本中存在**指数级时间复杂度**缺陷：对结构相同的深度嵌套对象，比较耗时随嵌套深度呈指数增长，可被利用造成拒绝服务。若使用 `cJSON_Compare`，应确保版本已包含深度保护修复。

### 🚨 坑点 4：释放责任混乱

- 每个 `cJSON_Parse` / `cJSON_Create*` 的根节点，生命周期结束时必有一个 `cJSON_Delete`，不论中间走了哪个分支。
- `cJSON_Print` 的返回值用 `free` / `cJSON_free` 释放，与 `cJSON_Delete` 严格区分。
- 查询得到的子节点不释放；`AddItem` 之后不再持有原指针的释放责任。

### 🚨 坑点 5：未做类型检查直接取值

**永远不要直接解引用 `valuestring` 或 `valueint`**。必须先 `cJSON_IsString(node)` / `cJSON_IsNumber(node)` 确认类型，再取值。直接访问未校验字段是崩溃和未定义行为的常见来源。

## 💻 四、核心代码实现

### 1. 解析 + 遍历 + 类型安全检查

```c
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
```

![image-20261224163459602](assets/image-20261224163459602.png)

### 2.构建 + 三种输出 + 正确释放

```c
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

```

![image-20261224193719370](assets/image-20261224193719370.png)

### 3.大整数 `double` 精度丢失的实证

```c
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

```

![image-20261224194825569](assets/image-20261224194825569.png)

## 📊 五、选型对比与适用边界

| 维度           | cJSON                      | Jansson                          | json-c     |
| -------------- | -------------------------- | -------------------------------- | ---------- |
| 代码规模       | ~2k 行，单文件             | ~6k 行，多文件                   | 较大       |
| 集成复杂度     | **极低**（拷两个文件即可） | 中等                             | 中等       |
| 功能完备性     | 核心解析/生成              | 更丰富（流式、Unicode 完整支持） | 功能丰富   |
| 内存占用       | 每节点一次 `malloc`        | 每对象一次 `malloc`              | 视实现     |
| 大输出（>2GB） | 不适用                     | 支持                             | 存在硬限制 |
| 线程安全       | 默认不安全                 | 设计上更友好                     | 视版本     |

cJSON 的胜出场景非常明确：**代码体积敏感、集成成本敏感、JSON 结构不深、数值范围在 `double` 精度内、由单一执行流操作**。当需求超出这些边界——例如需要处理超大整数、深层嵌套、流式解析、多线程并发——Jansson 或 json-c 是更稳妥的选择。

## ✅ 六、实践要点速查

1. **每个 `cJSON_Parse` / `cJSON_Create\*` 的根节点，生命周期结束时必有一个 `cJSON_Delete`**，不论中间走了哪个分支。
2. **`cJSON_Print` 的返回值用 `free` / `cJSON_free` 释放**，与 `cJSON_Delete` 严格区分。
3. **查询得到的子节点不释放**；`AddItem` 之后不再持有原指针的释放责任。
4. **大整数一律走字符串**，不要依赖 `double` 的整数精度。
5. **多线程访问同一棵树必须加锁**；`cJSON_GetErrorPtr` 在多线程中不可用。
6. **嵌入式场景将 JSON 缓冲区放在堆上**，并为 `cJSON_Parse` 的递归调用留足栈空间。
7. **解析后先做类型检查再取值**，永远不要直接解引用 `valuestring` 或 `valueint`。












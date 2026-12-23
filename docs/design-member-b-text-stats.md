# 成员B模块设计：文本分析与统计排序

## 1. 文档信息

| 项目 | 内容 |
|---|---|
| 编写成员 | 张子宸（zzc063，成员B） |
| 编写日期 | 2026-12-23 |
| 对应阶段 | M2 基础实现 → M3 完整实现 |
| 依据 | `docs/M1-scenario.md` 第 8、10 节 |

本文件记录成员B在动手实现前的接口与规则设计。实现过程中如果调整了接口，应同步更新本文件和对应头文件。

## 2. 负责边界

成员B负责以下文件和功能：

- `include/text_analysis.h`、`src/text_analysis.c`：字母与单词统计、大小写互换、结点指标重算、任意行分析交互。
- `include/stats.h`、`src/stats.c`：汇总统计、按四种字段稳定排序、排序交互。
- 在主程序中接入菜单7、8、9；更新 Dev-C++ 工程文件。
- 编写上述模块的测试和真实开发日志。

不修改组员D已经完成的查询、显示全部等业务函数；共用数据结构以 `include/record.h` 为准。

## 3. 统计规则

1. 仅 ASCII `A`～`Z`、`a`～`z` 算英文字母，逐个按 `unsigned char` 判断，避免把中文或其他非 ASCII 字节误判为字母。
2. 连续的一段 ASCII 英文字母算一个单词；数字、下划线、标点、空白、中文均作为分隔符。例如 `don't` 是两个单词，`abc123def` 也是两个，`state-of-the-art` 是四个。
3. 大小写互换只改变 ASCII 英文字母，其他字节原样复制；原字符串不变，返回新分配的字符串。
4. 新增、加载或修改原文后，三项指标统一由 `record_recompute` 调用 `text_analyze` 重新计算；不让排序或统计模块自行保留另一份计数。

## 4. 文本分析接口

```c
typedef struct TextMetrics {
    int upper_count;
    int lower_count;
    int word_count;
} TextMetrics;

TextMetrics text_analyze(const char *text);
int text_count_upper(const char *text);
int text_count_lower(const char *text);
int text_count_words(const char *text);
char *text_swap_case_copy(const char *text);
void record_recompute(Record *record);
TextAnalysisStatus text_analysis_command(FILE *in, FILE *out);
```

- `text_analyze(NULL)` 返回三个 0；空串同样返回 0。
- 三个单项函数是同一分析逻辑的封装，不各自维护不同规则。
- `text_swap_case_copy(NULL)` 返回 `NULL`；空串返回一个可 `free` 的 `"\0"` 缓冲区。
- `record_recompute(NULL)` 不做任何事；`record->text == NULL` 时把三项指标置 0。
- 任意行分析通过传入的 `in/out` 流交互，便于单元测试，不直接依赖全局 `stdin/stdout`。
- 任意输入行长度不设固定上限，初始缓冲区不足时按倍数扩容，并区分正常 EOF、内存不足和读错误。

## 5. 统计与排序接口

```c
typedef enum StatsSortField {
    STATS_SORT_BY_ID = 1,
    STATS_SORT_BY_WORDS = 2,
    STATS_SORT_BY_UPPER = 3,
    STATS_SORT_BY_LOWER = 4
} StatsSortField;

typedef struct SummaryStats {
    int record_count;
    long long total_upper;
    long long total_lower;
    long long total_letters;
    long long total_words;
    double average_words;
    int max_words;
    int max_words_id;
} SummaryStats;

void stats_compute(const Record *head, SummaryStats *summary);
int stats_sort_records(Record **head, StatsSortField field, int ascending);
StatsCommandStatus stats_command_sort(Record **head, FILE *in, FILE *out);
int stats_command_summary(const Record *head, FILE *out);
```

### 5.1 汇总统计

- 记录数、大小写总数、单词总数、平均每记录词数、最多词记录。
- `total_letters = total_upper + total_lower`。
- 空表：数值字段和平均值均为 0；汇总命令输出无记录提示。
- 最多词记录出现并列时，取当前链表中第一条，输出结果稳定可预期。
- 累计值使用 `long long`，避免多条长文本相加溢出 `int`。

### 5.2 稳定插入排序

- 支持按编号、单词数、大写数、小写数四种字段升序或降序。
- 只重排单链表结点的 `next` 指针，不交换节点数据、不重新申请节点、不改变原文与统计值的对应关系。
- 插入时关键字相等的元素排在其原有位置之后，因此排序稳定。
- 时间复杂度 O(n²)，额外空间 O(1)；空表或单结点是有序的，返回成功且不改变链表。
- 非法字段时返回 0，链表保持不变。

### 5.3 交互状态

- 排序命令接受 `0` 取消，接受 `1`～`4` 选择字段，方向直接回车默认升序，`A/a` 升序，`D/d` 降序；非法字段、非法方向或超长选项不改变链表。
- 输入流在字段或方向提示处结束属于 `INPUT_CLOSED`，主程序据此正常结束，不进入死循环。
- 排序成功返回成功，由主程序决定是否显示排序后结果。

## 6. 测试设计

- 纯函数测试覆盖：空串/NULL、纯大写、纯小写、混合英文、数字、下划线、连字符、撇号、中文、全角字母、空行、长行。
- 排序测试：四种字段的升/降序、关键字相等的稳定性、空表、单结点、非法字段、排序后原文和指标仍属于同一结点。
- 交互测试：使用临时流代替键盘和屏幕，覆盖正常排序、默认升序、取消、非法输入、EOF、超长选项、汇总输出。
- 编译使用 `-std=c99 -Wall -Wextra -Wpedantic -Werror -O2`，每次提交前在本地实际编译运行。

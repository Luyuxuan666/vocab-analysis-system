# 成员B报告素材草稿（文本分析与统计排序）

> 用途：供张子宸（zzc063）在最终《课程设计报告》中撰写本人负责部分时摘用。
> 状态：Markdown 草稿，尚未并入正式 Word/PDF；最终报告须与合并后的真实程序和完整测试记录核对。
> 已生成的可编辑送审稿与个人讲解材料位于 `deliverables/member-b/`；本Markdown保留为便于协作修改的源稿。

## 1. 负责范围

成员B负责“统计什么、怎样计算、怎样排序和汇总”，对应文件为：

- `include/text_analysis.h`、`src/text_analysis.c`
- `include/stats.h`、`src/stats.c`
- 主程序菜单7“排序”、菜单8“统计汇总”、菜单9“任意行分析”的接入
- 本模块测试、设计说明、开发日志和报告素材

共享结点 `Record`、单链表底层、查询、增删改、文件读写等由其他成员完成；成员B负责的菜单7/8/9及指标重算已与队友实现完成单元、会话和完整文件流程联调，最终全系统验证见 7.5 节。

## 2. 统计规则

1. 仅 ASCII `A`～`Z`、`a`～`z` 分别计入大写、小写字母。程序先把 `char` 转成 `unsigned char`，再与 ASCII 范围比较，不使用受区域设置影响的字母分类，也不是“只要 `isalpha` 为真就算英文”。
2. 连续的一段 ASCII 英文字母算一个单词，其余字节都是分隔。因此 `don't` 是两个单词，`state-of-the-art` 是四个，`abc123def` 是两个；中文、全角字母不参与英文单词。
3. 大小写互通按互换处理：大写变小写、小写变大写，其他字节原样复制，且不修改原字符串。
4. 每条记录的大写数、小写数、单词数由同一个分析函数计算；原文被修改后必须重算，避免旧统计值与新原文不一致。
5. 排序稳定性指关键字相等的记录保持排序前的相对先后次序。例如词数同为 6 的 #1 与 #5，在降序结果中仍保持 #1 在 #5 前。

## 3. 数据结构

```c
typedef struct TextMetrics {
    int upper_count;
    int lower_count;
    int word_count;
} TextMetrics;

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
```

`TextMetrics` 是分析结果的值类型；`SummaryStats` 是汇总结果。统计和排序都不另外建立一条“统计链表”，记录仍以 `Record` 单链表结点为准，排序直接重连 `next`。

## 4. 函数列表及功能

### 4.1 文本分析

| 函数 | 功能 | 参数与返回 |
|---|---|---|
| `TextMetrics text_analyze(const char *text)` | 一次扫描同时求大写数、小写数、单词数 | `text` 为 `NULL` 时返回全 0 |
| `int text_count_upper(const char *text)` | 取大写字母数 | 返回 `text_analyze(text).upper_count` |
| `int text_count_lower(const char *text)` | 取小写字母数 | 返回对应小写指标 |
| `int text_count_words(const char *text)` | 取单词数 | 返回对应单词指标 |
| `char *text_swap_case_copy(const char *text)` | 复制文本并只互换 ASCII 字母大小写 | 返回新分配字符串，调用者 `free`；`NULL`/失败返回 `NULL` |
| `void record_recompute(Record *record)` | 调用 `text_analyze(record->text)` 并把三项指标写回结点 | `record` 为 `NULL` 时忽略；文本为 `NULL` 时指标清零 |
| `TextAnalysisStatus text_analysis_command(FILE *in, FILE *out)` | 菜单9：读任意行，输出大写数、小写数、单词数及互换文本 | 返回完成、输入结束或错误状态 |

内部辅助函数：`is_ascii_upper`、`is_ascii_lower` 负责 ASCII 范围判断；`read_dynamic_line` 负责动态读行、兼容 CRLF 和区分 EOF/错误。它们不对外暴露，避免主程序绕过统一规则。

### 4.2 汇总与排序

| 函数 | 功能 | 参数与返回 |
|---|---|---|
| `void stats_compute(const Record *head, SummaryStats *summary)` | 遍历链表求记录数、大小写总数、总字母数、单词总数、平均词数、最多词记录 | `summary` 为 `NULL` 忽略；空表给出全零汇总 |
| `int stats_sort_records(Record **head, StatsSortField field, int ascending)` | 对单链表稳定插入排序，只修改 `next` | 合法请求返回 1；字段非法或 `head` 空返回 0 且不改链 |
| `StatsCommandStatus stats_command_sort(Record **head, FILE *in, FILE *out)` | 菜单7：选字段和方向，成功后重排链表 | 1 成功、2 取消/非法、0 输入结束、-1 参数错误 |
| `int stats_command_summary(const Record *head, FILE *out)` | 菜单8：按统一格式输出汇总 | 1 成功、0 空表、-1 输出流为空 |

内部辅助函数：`sort_value` 提取关键字并转成 `long long` 比较；`compare_records` 根据字段和方向返回大小关系；`read_option_line` 限长读取并丢弃超长行剩余部分；`trim_option` 去掉首尾空白。

## 5. 关键算法描述

### 5.1 单次扫描完成三项指标

输入字符串，输出三个计数。设 `inside_word` 表示上一字节是否处于连续英文字母串中，初值 0，依次读取每个字节：

```text
若字节在 A..Z：upper++，is_letter = true
否则若字节在 a..z：lower++，is_letter = true
否则：is_letter = false

若 is_letter：
    若 inside_word 为 false：words++，inside_word = true
否则：
    inside_word = false
```

状态只在“非字母 → 字母”时增加一个词，因此一串连续字母只计一次。时间复杂度 O(L)，额外空间 O(1)，L 为字节长度。`NULL`、空串、仅分隔符返回全 0。

### 5.2 大小写互换

先 `strlen` 求字节数并申请“长度 + 1”的新缓冲区；逐字节判断 ASCII 范围：大写字母加 `('a'-'A')`，小写字母减同一差值，其他值原样写入，最后补 `'\0'`。只读原串，所以转换后原记录文本不变。时间 O(L)，额外空间 O(L)。中文等多字节字符的每个字节原样复制，不会破坏原编码。

### 5.3 任意行动态读行

菜单9的原文可能远长于普通菜单选项，因此不把输入固定保存在 128 字节数组中：

1. 初始申请 128 字节，结束符始终预留一个位置；
2. 逐字符读入，遇到 `'\n'` 结束；
3. 写入前若空间不足，将容量成倍扩大（128→256→512→…）；扩大失败则释放已有缓冲并报内存错误；
4. 去掉行末可能遗留的 `'\r'`，兼容 CRLF；
5. 读到 EOF 且已有字符时仍是合法一行；未读入任何字符即 EOF 才是输入结束；`ferror` 单列为读错误。

读入后调用同一套 `text_analyze` 和 `text_swap_case_copy`，保证菜单9与记录指标的统计口径一致。时间 O(L)，空间 O(L)。

### 5.4 单链表稳定插入排序

把原链表看成“待处理部分”，建立空的“已排序部分”。每次从待处理部分摘下首结点，保留其后继地址，再在已排序链表中寻找插入点：

```text
remaining = *head; ordered = NULL
while remaining 非空:
    following = remaining->next
    if ordered 为空或 remaining 应排在 ordered 之前:
        remaining->next = ordered
        ordered = remaining
    else:
        cursor = ordered
        while cursor->next 非空
              且 remaining 应排在 cursor->next 之后或与它相等:
            cursor = cursor->next
        remaining->next = cursor->next
        cursor->next = remaining
    remaining = following
*head = ordered
```

“相等时仍向后走”保证新结点插到所有相等结点之后；因为按原链表顺序逐个摘取，所以相等元素保持原次序。只改变有限个 `next` 指针，不分配节点，不交换结点内容，原文、编号和指标自然保持属于同一结点。最坏时间 O(n²)，额外空间 O(1)。空表或单结点直接返回成功。

### 5.5 汇总统计

遍历一次，记录数从 0 累加；大小写、总字母数、词数用 `long long` 累加；平均词数等于 `total_words / record_count`（记录数大于 0）；最多词记录初始取第一条，之后只在严格大于当前最大值时替换，所以并列时保留先遇到的一条。空表平均值与所有数值为 0。时间 O(n)，额外空间 O(1)。

## 6. 函数调用关系

```mermaid
flowchart TD
    main --> stats_command_sort
    main --> stats_command_summary
    main --> text_analysis_command
    main --> crud_show_all

    stats_command_sort --> read_option_line
    stats_command_sort --> trim_option
    stats_command_sort --> stats_sort_records
    stats_sort_records --> sort_value
    stats_sort_records --> compare_records
    crud_show_all --> list_count
    crud_show_all --> crud_print_record

    stats_command_summary --> stats_compute
    text_analysis_command --> read_dynamic_line
    text_analysis_command --> text_analyze
    text_analysis_command --> text_swap_case_copy
    record_recompute --> text_analyze

    text_count_upper --> text_analyze
    text_count_lower --> text_analyze
    text_count_words --> text_analyze
```

报告正式排版时，可将本图重绘为 Word 图4-x“成员B函数调用关系”。排序成功后由 `main` 再调用已有的 `crud_show_all`，不在统计模块复制显示代码。

## 7. 测试与结果

### 7.1 测试环境

- 本地编译：Windows 11，Dev-C++ 自带的 TDM-GCC 4.9.2；`-std=c99 -Wall -Wextra -Wpedantic -Werror -O2`。
- 实际执行：GitHub Actions `ubuntu-latest`，GCC 15.2.0；同一组严格警告选项。
- 执行提交：`12d4b31`；运行 [51358542434](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/51358542434)，最终状态 `completed / success`。
- 说明：当前自动化 Windows 环境的应用控制策略阻止直接执行新生成的 `.exe`（`WinError 4551`）；本地只确认编译链接成功，不记为运行通过。远程工作流实际编译并执行两套测试和菜单烟雾测试，日志出现两条 `PASS`。这不是伪造的无依据截图。
- 加强验证：提交 `4a3722e` 又增加 `gcc-c99-sanitizers` 作业，以 AddressSanitizer 和 UndefinedBehaviorSanitizer 重新编译并执行两套测试及完整主程序烟雾路径；运行 [51359235141](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/51359235141) 最终 `completed / success`，两个作业全部成功，实际日志再次出现两条 `PASS`，未见 sanitizer 报错。

### 7.2 文本分析测试

测试文件 `tests/test_text_analysis.c`，以下断言均包含在通过的工作流测试程序中：

| 类别 | 代表输入 | 预期结果 |
|---|---|---|
| NULL/空串 | `NULL`、`""` | 三个指标全 0 |
| 普通英文 | `Hello, world! I am learning C.` | 大写 3、小写 19、单词 6 |
| 中英混合 | `UPPER and lower 123, plus 中文!` | 大写 5、小写 12、单词 4 |
| 标点和全角 | `don't STOP_123abc 中国ＡＢＣ` | 大写 4、小写 7、单词 4 |
| 连字符 | `state-of-the-art` | 大写 0、小写 13、单词 4 |
| 字母数字相邻 | `abc123def` | 大写 0、小写 6、单词 2 |
| 非 ASCII | `你好，世界！123 ---`、`ＡＢＣ１２３` | 全 0，全角字母不算 ASCII |
| 任意行交互 | `Hello, 世界! I have 2 books.` | 计数 2/13/4，输出 `hELLO, 世界! i HAVE 2 BOOKS.` |
| 空行/CRLF/无末尾换行 | `"\n"`、`ABC xyz\r\n`、`abc XYZ` | 空行全 0；后两种分别为 3/3/2，互换输出 `abc XYZ` / `ABC xyz` |
| EOF | 无输入即 EOF | 返回输入结束并给出取消提示，不崩溃 |
| 长行 | 5000 个小写 a + 空格 + Z | 大写 1、小写 5000、单词 2；互换结果 5000 个 A + 空格 + z，无截断 |
| 指标重算 | 结点先填错误指标再调用 `record_recompute` | 改为原文真实值；空串或空文本归零 |

### 7.3 汇总和排序测试

测试文件 `tests/test_stats.c`，使用可预测的六结点/七结点夹具，覆盖：

1. 汇总：七条样例指标合计大写 17、小写 92、总字母 109、单词 30、平均 4.29、最多词 #4 有 9 词；空表全 0；最多词并列取当前链表第一条；两个结点的 `INT_MAX` 计数累计不溢出。
2. 排序：四种字段升/降序均得到预期编号顺序，特意设置多组相等关键字验证相对次序不变，且每个结点原文标签仍与自己的编号对应。
3. 边界：空表、单结点、非法字段、空 `head` 指针。
4. 菜单7交互：输入 `2 → D` 按词数降序成功；`2 → 空行`默认升序；允许选项首尾空白和 CRLF；`0` 取消；非法字段、非法方向、超长选项不改链表；在字段或方向提示处 EOF 返回输入结束；空表提示无记录可排序。
5. 菜单8输出：空表提示不可用；有记录时输出记录数、三项字母总计、总词数、平均词数、最多词编号与词数。

工作流最后从完整 `main.c` 启动控制台程序，以标准输入依次调用菜单9、菜单8、菜单0，实际输出匹配：

```text
Uppercase letters (A-Z): 1
Lowercase letters (a-z): 14
Words (runs of ASCII letters): 3
Swap-case output: hELLO, WORLD! 2 BOOKS.
No records. Statistics unavailable.
```

### 7.4 与新增、删除功能的端到端联调（2026-12-24）

组员D在提交 `2781b41`、`6e4645d` 中增加了菜单4“增加记录”和菜单5“删除记录”，该分支以成员B提交 `d99f9a9` 为祖先。成员B快进整合后新增 `tests/test_member_b_integration.py`，用标准输入完整驱动编译后的 `vocab_analysis`，不再只调用内部函数。

测试先通过菜单4依次新增六条记录：

| 自动编号 | 原文 | 大写 | 小写 | 单词 |
|---:|---|---:|---:|---:|
| 1 | `banana Apple 42` | 1 | 10 | 2 |
| 2 | `Hello, world!` | 1 | 9 | 2 |
| 3 | `ABC abc xyz` | 3 | 6 | 3 |
| 4 | 空行 | 0 | 0 | 0 |
| 5 | `don't STOP_123abc 中国ＡＢＣ` | 4 | 7 | 4 |
| 6 | `A B C` | 3 | 0 | 3 |

实际断言和结果：

- 新增时自动编号依次为 1～6，加入后菜单2显示顺序为 `1,2,3,4,5,6`；含中文/全角字母的记录能原样显示，且指标由 `record_recompute` 得到 4/7/4。
- 菜单7选择“词数、降序”后，实际显示顺序为 `5,3,6,1,2,4`；词数相同的 #3/#6、#1/#2 保持此前相对顺序，程序正常退出且标准错误为空。
- 另一轮从同样插入顺序选择“小写数、升序”，实际显示顺序为 `4,6,3,5,2,1`，验证小写字段排序及同为 0 或 3 时的稳定性。
- 菜单8在删除前输出：记录数 6、大写 12、小写 32、总字母 44、单词 14、平均 2.33、最多词 #5（4 词）；菜单5输入编号 2 并确认 `y` 后提示剩余 5 条，菜单2显示编号 `1,3,4,5,6`；再次菜单8输出记录数 5、大写 11、小写 23、总字母 34、单词 12、平均 2.40、最多词 #5。删除前后的变化与记录 #2 的指标完全对应。
- 添加一条记录后在排序方向提示处结束输入，实际返回 0，输出 `Input closed; sort cancelled.` 与 `Input closed. Exiting.`，没有死循环或崩溃。
- 提交 `a056f60`、`82b6f22` 的 GitHub Actions 运行 [51598521284](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/51598521284) 最终 `completed / success`。普通 GCC 作业与 ASan/UBSan 作业都运行了端到端测试，实际日志各为 **27 passed, 0 failed**；同一工作流还实际执行了组员D的显示、查询、新增、删除四套测试，日志均出现 `PASS`。这是对已实现的“增加→重算→显示→排序／汇总→删除→再汇总”真实程序路径的验证，但仍是自动化文字记录，不是人工截图。

### 7.5 最新系统的最终全流程验证（2026-12-27）

最新主分支已经接入成员D的修改功能（`149ca92`）和成员A补齐的文件读写（`ae8f450`）。在成员C最新测试、夹具与文档分支基础上，成员B把自己的端到端脚本扩展了80行、新增19项断言，专门用真实样例数据文件验证此前尚未覆盖的“加载→汇总→稳定排序→保存→重读”和“加载→修改→重算→汇总→排序”。

1. **真实样例文件的完整闭环。** 菜单1选择 `data/sample_text.txt`，实际加载7条记录并重新计算指标，例如 #1 为 3/19/6，#8 含额外制表符仍为 1/26/5；菜单8输出记录数7、大写17、小写92、总字母109、单词30、平均4.29、最多词 #4（9词）。菜单7按词数降序后实际显示编号 `4,1,5,8,2,3,6`，其中同为6词的 #1 仍在 #5 前。菜单10把排序后的7条记录保存到临时文件，逐字节检查为规范 UTF-8、LF 和当前排序；另起一个进程菜单1重读该文件，菜单2和菜单8确认顺序、原文及全部汇总值保持一致。
2. **真实样例文件上的修改与指标重算。** 菜单1加载后，菜单6把 #4 改为 `ABC abc XYZ`，界面立即显示大写6、小写3、单词3；此时菜单8输出记录数7、大写22、小写66、总字母88、单词24、平均3.43，最多词仍为6个，并列时按当前链表先遇到 #1。随后菜单7按词数降序得到 `1,5,8,2,4,3,6`，反映 #4 的新词数并使其余相等项保持稳定。
3. **实际运行证据。** 新分支 `feature/member-b-final-verification` 的提交 `055a29e` 对应 GitHub Actions 运行 [52121829263](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/52121829263)，最终状态 `completed / success`，普通 GCC 和 ASan/UBSan 两个作业全部成功。实际日志中：
   - 成员B文本分析、统计排序的C单元测试继续 `PASS`；
   - 扩展后的成员B端到端脚本：**46 passed, 0 failed**，普通和 sanitizer 构建结果相同；
   - 成员D的CRUD端到端脚本：**99 passed, 0 failed**；
   - 整机文件读写端到端脚本：**108 passed, 0 failed**；
   - sanitizer 日志没有地址、未定义行为或泄漏报错。

上述新场景是自动化测试实际读取了真实样例文件、驱动完整控制台菜单并比较输出和保存字节，不是只对纯函数做夹具断言；但日志仍属于文字记录，不能冒充手工截屏。

### 7.6 当前证据边界

- 已实际验证成员B纯函数、流式交互、增加/删除会话、真实样例文件加载、修改重算、排序、汇总、保存和重读；最新普通GCC与ASan/UBSan完整联调通过。
- 自动化输出和保存字节检查不能代替正式排版所需的人工运行截图；最终报告不能把CI日志写成手工截图。
- 本地 Windows `.exe` 被环境策略阻止，若需要个人机器截图，应在允许运行 `.exe` 的环境（如本机 Dev-C++ 正常运行或教师认可环境）真实操作后补充。

## 8. 报告第6章可用的真实问题记录边界

本次确实遇到了“编译成功但自动运行环境阻止自编译程序执行”的构建验证问题，解决方式是保留本地编译检查、不虚报通过，并增加 GitHub Actions 在独立 GCC 环境实际运行。该问题属于工程环境/测试流程，不应当作程序逻辑 bug 凑报告要求的“至少5个真实问题及解决过程”。

目前没有为了凑数编造算法 bug、崩溃或调试经历。后续联合调试时要真实记录：复现输入、现象、定位手段、根因、修改位置和回归验证。可重点观察而不是预设结论的方向包括：空表与单结点、排序关键字相等、长输入扩容边界、CRLF/无换行、修改原文后是否重算、EOF能否退出。

## 9. 总结草稿要点

- 用状态变量一次扫描完成三项指标，比分别扫描三次更清楚，也减少统计口径不一致的风险；关键是明确“只有 ASCII 字母”和“连续字母为一个单词”。
- 稳定插入排序适合已经要求使用单链表的场景，难点是摘结点时先保存后继，以及相等时仍向后走才能稳定；只改指针也避免了数据与统计字段错配。
- 统计汇总使用更宽的累计类型并明确空表、并列的规则，让边界行为可解释、可测试。
- 把输入输出流作为参数使交互逻辑可自动测试；不能把“能编译”当作“测试通过”，环境阻止执行时应该保留真实边界并用独立运行环境取得证据。

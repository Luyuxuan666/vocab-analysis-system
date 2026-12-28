# 成员D交互模块设计说明：crud_ui

## 1. 模块目标与边界

成员D（赵子煜，zhao371326）负责主菜单选项 2～6 的交互层，源文件为 `include/crud_ui.h`、`src/crud_ui.c`。模块负责：

1. 显示全部文本记录及单项详情；
2. 按编号查询；
3. 自动编号并新增记录；
4. 预览、确认并按编号删除；
5. 按编号修改原文；
6. 交互输入解析、取消、EOF、错误提示与失败时不破坏已有数据。

边界如下：

- 结点的内存分配、取得编号、尾插、按编号查找、编号分配、正文替换与删除由 `list.h` 提供；
- 大写、小写、单词数由 `text_analysis.h` 的 `record_recompute` 统一重算；
- 文件加载、保存和格式校验由成员C的 `file_io` 模块提供；
- `crud_ui` 不直接访问磁盘，不复制统计规则，不使用 STL 容器；
- 主程序只负责菜单分派和遇到输入结束后的统一退出。

## 2. 接口设计

| 接口 | 作用 | 关键返回状态 |
|---|---|---|
| `void crud_print_record(FILE *out, const Record *record)` | 按统一字段格式输出一条记录 | 空参数不输出 |
| `int crud_show_all(const Record *head, FILE *out)` | 按当前链表顺序显示全部记录 | 非负为显示条数；`-1` 为参数错误 |
| `CrudStatus crud_query_by_id(const Record *head, FILE *in, FILE *out)` | 显示全部/查询子流程中的单条编号查询 | `OK`、`NOT_FOUND`、`CANCELLED`、`INPUT_CLOSED` |
| `CrudStatus crud_add_record(Record **head, FILE *in, FILE *out)` | 新增记录并尾插 | `OK`、`INPUT_CLOSED`、`OUT_OF_MEMORY`、`IO_ERROR`、`ID_EXHAUSTED` |
| `CrudStatus crud_delete_by_id(Record **head, FILE *in, FILE *out)` | 预览、二次确认后删除 | `OK`、`NOT_FOUND`、`CANCELLED`、`INPUT_CLOSED` |
| `CrudStatus crud_modify_record(Record *head, FILE *in, FILE *out)` | 定位并替换原文后重算指标 | `OK`、`NOT_FOUND`、`CANCELLED`、`INPUT_CLOSED`、`OUT_OF_MEMORY`、`IO_ERROR` |

设计原因：

- **显式传入输入/输出流**：正常运行时使用 `stdin/stdout`，单元测试可用文件模拟输入并捕获输出，测试与生产共用同一函数。
- **状态与界面分离**：底层只返回状态，取消提示由各操作输出，避免删除或修改在复用查询编号读取函数时误显示“Query cancelled”。
- **最小权限指针**：只读操作接受 `const Record *`；修改只接受 `Record *`，因为它不能改头结点或链接；只有新增、删除接受 `Record **`，因为可能改 `head`。

## 3. 统一输入校验

### 3.1 编号解析

`parse_record_id` 和 `read_record_id` 被查询、删除、修改共用：

1. 跳过开头空白；空行或非数字开头立即判为非法；
2. 只接受 ASCII 数字，拒绝 `-1`、`+1`、`1.0`、`12abc`；
3. 每读一位前检查 `value > (INT_MAX - digit) / 10`，溢出前即拒绝，避免有符号整数溢出；
4. 数字后只允许空白，保证整行都被使用，避免 `1 2` 被当成合法 ID；
5. `0` 仅表示取消；正整数才是查询/删除/修改的键；
6. 行缓冲为 128 字节；没有读到换行且流未结束时，把该行剩余字符全部丢弃，再按整行非法处理，防止残余字符影响下一轮；
7. 每个非法输入都重新提示；遇 `fgets == NULL` 返回 `CRUD_STATUS_INPUT_CLOSED`。

编号语义：`0` 不可能是有效记录编号，因为 `record_create` 与 `list_next_id` 只产生正整数。

### 3.2 原文读取

`read_text_line` 专用于新增和修改的正文：

- 初始分配 128 字节，使用 `fgetc` 逐字节读取，空间不足时按倍增长，因此支持超过固定缓冲区的任意实际可用长度输入；
- 正常以 `\n` 停止；若最后一行没有换行，读到 EOF 且已读字节时仍成功；
- 仅移除行结束的 `\n` 和 CRLF 中的 `\r`，保留首尾空格、正文内制表符、中文和标点；
- 空行返回非空分配的 `""`，表示合法的零长度文本；
- 一个字节未读就 EOF 返回 `INPUT_CLOSED`；分配失败/读错误返回不同错误状态，调用者不会继续创建或替换。

### 3.3 确认输入

`read_confirmation` 只接受整行去除前后空白后的单个 `y/Y` 或 `n/N`。其他答案（空行、单词、混合字符、超长行）输出 `Invalid confirmation.` 并继续询问；在确认处 EOF 返回 `INPUT_CLOSED`。`EOF` 不等价于同意。

## 4. 五个操作的流程与不变量

### 4.1 显示与查询

`crud_show_all` 按 `next` 遍历，不改任何指针或字段，非空输出总数和逐条详情；空表返回 0 并提示空表。

`crud_query_by_id` 先检查空表，避免让用户输入必然失败的编号；非空时读取合法正整数后调用 `list_find_by_id`。找到才输出详情，找不到输出包含所请求编号的提示。整个查询不分配结点、不修改链表。

复杂度：显示全部、按编号查找均为 `O(n)`，额外空间 `O(1)`（不含输出）。

### 4.2 新增

顺序：

1. 参数检查；
2. `list_next_id(*head)` 计算可分配编号：空表为 1，否则当前最大编号加 1；返回 `-1` 即 `INT_MAX` 已占用，直接拒绝；
3. 显示预分配编号并读取原文；
4. `record_create(id, text)` 分配结点并复制原文；
5. 立即 `record_recompute(node)`，使指标与原文一致；
6. `list_append(head, node)` 追加到尾部；
7. 输出成功信息和新增记录详情。

不变量与回滚：

- 预分配编号只是提示，读出文本并成功创建、追加之前不会改变链表；
- 文本读取失败：链表不变；
- `record_create` 失败：原文临时缓冲已由调用者释放，链表不变；
- `list_append` 失败：`record_destroy(node)` 释放结点及其副本，链表不变；
- 成功：已有结点指针、编号和相对顺序不变，只把原尾结点的 `next` 指向新结点。

编号按“当前最大编号加 1”而不是结点数加 1，因此删除中间记录留下的编号空缺不会被错误复用。尾插需遍历到尾部，新增的时间复杂度为 `O(n + L)`，其中 `L` 为原文长度；统计为 `O(L)`。

### 4.3 删除

顺序：空表检查 → 严格读编号 → `list_find_by_id` → 输出待删详情 → 确认 → `list_delete_by_id` → 输出剩余条数。

不变量：

- 编号读取取消/EOF、未找到、预览后拒绝、非法确认后 EOF：均没有任何结点被释放或改链；
- 仅当明确 `y/Y` 后才调用链表删除；
- 实际解链与 `record_destroy` 集中在 `list_delete_by_id`，本模块不重复释放，避免 double free；
- 覆盖删除头结点、中间结点、尾结点、唯一结点；删空后 `*head == NULL`，统计为 0。

时间复杂度：查找 `O(n)`，链表删除 `O(n)`（含遍历），结点释放 `O(1)`（正文长度已由 `free` 管理）。

### 4.4 修改

顺序：空表检查 → 严格读编号 → 定位 → 输出旧记录 → 读取新原文 → `record_set_text` → `record_recompute` → 输出新记录。

不变量：

- 只改目标结点的 `text` 与三个指标；编号、`head`、`next` 与相对顺序不变；
- `record_set_text` 先分配并复制新串，成功后才释放旧串；失败时旧原文未被破坏；
- 替换失败立即返回，不调用重算，因此旧原文仍配旧指标；
- 替换成功后立即重算，因此不会长期存在“新原文配旧指标”；
- 支持新原文为空；支持比输入缓冲区长得多的原文；保留空格/制表符等原始字节。

时间复杂度：按编号查找 `O(n)`，复制正文和处理指标 `O(L)`，不改变结点位置。

## 5. 状态与主菜单衔接

- 正常完成：主程序继续显示菜单；
- `NOT_FOUND/CANCELLED/OUT_OF_MEMORY/IO_ERROR/ID_EXHAUSTED`：已给出针对性提示，回到菜单等待下一条命令；
- `INPUT_CLOSED`：主程序输出 `Input closed. Exiting.`、退出循环，统一 `list_free(&head)` 后返回 0；
- 菜单输入本身由主程序的 `read_menu_choice` 校验，`crud_ui` 只处理进入各功能后的子交互。

## 6. 测试设计对应关系

| 层次 | 工具 | 验证目标 |
|---|---|---|
| 单元/交互 | 五个 `tests/test_crud_*.c` | 直接以文件流驱动函数，验证返回状态、输出片段、链表结构、原文与指标 |
| 菜单端到端 | `tests/test_crud_integration.py` | 启动真实可执行程序，经 stdin/stdout 验证选项 2～6、取消、EOF、超长行与统计联动 |
| 文件持久化边界 | `tests/test_crud_persisted_edges.py` | 加载真实数据文件后执行增删改查并保存、重读，检查字节级保留与编号上界 |
| 跨成员回归 | `test_member_b_integration.py`、`test_file_io_integration.py` | 验证 CRUD 与统计、排序、文件读写的接口兼容 |

测试使用显式 `build/` 子目录中的临时文件（已被 `.gitignore` 忽略），避免依赖某些 Windows MinGW 运行库不可用的 `tmpfile()`。

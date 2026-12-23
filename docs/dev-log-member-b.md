# 成员B开发日志

记录人：张子宸（zzc063，成员B）

记录范围：文本分析、汇总统计、稳定排序及菜单7/8/9集成。这里只记录本次真实发生的设计、编译、测试和问题；不把参考实现的经验写成自己的经历。

## 2026-12-23

### 1. 阅读团队资料并确定接口（22:30 左右）

- 查看了 `docs/M1-scenario.md`、组长已有的 `record.h/list.h/list.c/main.c`，以及组员D分支中的 `crud_ui.h`。
- 组员D已有 `crud_show_all(head, stdout)`，所以排序菜单完成后可以直接调用它显示排序结果，不在成员B模块重复实现打印记录。
- 团队当前 `main.c` 的菜单7、8、9仍是占位提示，接口确定后由成员B只改这三项的接入，不改组员D已经完成的查询、显示全部。
- 写成 `docs/design-member-b-text-stats.md`，明确四个指标、返回状态和测试边界。

设计选择：

1. 字符分类不使用依赖区域设置的 `ctype` 大写/小写判断，而是把字节转成 `unsigned char` 后明确比较 ASCII 范围，防止中文或全角字母被误计数。
2. 排序采用直接重排结点指针的稳定插入排序。相等关键字继续向后查找插入点，使新结点落在已有相等结点之后；排序不复制原文，也不交换字段。
3. 汇总的累计值使用 `long long`，并单独保存 `total_letters = total_upper + total_lower`，同时满足分项查看和总字母数查看。
4. 交互函数通过 `FILE *in/out` 参数收发，不写死 `stdin/stdout`，从而可以使用临时流做自动测试，也方便主程序继续使用标准输入输出。
5. 任意行分析可能比 127 字节长很多。若用固定长度 `fgets` 缓冲区会截断或把一行拆成两次分析，因此给菜单9单独写了动态读行：初始 128 字节，容量不足时成倍扩大，并处理 CRLF、末行无换行和 EOF。

### 2. 实现文本分析并严格编译（22:35）

- 实现 `text_analyze`、三个单项统计封装、`text_swap_case_copy`、`record_recompute`、`text_analysis_command`。
- 增加 `tests/test_text_analysis.c`，包含空串/NULL、英文混合、数字下划线、撇号、连字符、中文、全角字符、空行、CRLF、无末尾换行、EOF、5002 字节长行等输入。
- 使用本机 Dev-C++ 自带的 `TDM-GCC 4.9.2`：

  ```text
  gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude
  ```

  编译 `tests/test_text_analysis.c + src/text_analysis.c`，退出码 0，无编译警告。

### 3. 实现统计排序并严格编译（22:36）

- 实现 `stats_compute`、`stats_sort_records`、`stats_command_sort`、`stats_command_summary`。
- 增加 `tests/test_stats.c`，覆盖：
  - 一组七条记录的汇总：大写 17、小写 92、总字母 109、单词 30、平均 4.29、最多词 #4 有 9 词；
  - 最多词并列取当前链表第一条；
  - `int` 边界累计不溢出；
  - 四个字段的升序和降序，以及相等关键字的原始相对顺序；
  - 空表、单结点、非法字段；
  - 排序后每个结点的原文标签仍与自己的编号对应；
  - 交互取消、非法字段/方向、超长选项、默认升序、CRLF 和输入结束。
- 同一严格编译选项下编译链接 `test_stats.c + stats.c + text_analysis.c + list.c`，退出码 0，无编译警告。
- 排序交互的方向直接回车时先判断空串，不再访问空串下标 `answer[1]`；字段和方向都先去掉首尾空白并校验整串，`A`/`a`/`D`/`d` 之外的文本不会误改链表。

### 4. 接入主菜单与 Dev-C++ 工程（22:36）

- `main.c` 菜单7调用 `stats_command_sort`，成功后调用已有的 `crud_show_all` 显示结果；在提示处遇到 EOF 时与组员D的查询逻辑一致，打印输入结束并退出。
- 菜单8调用 `stats_command_summary`。
- 菜单9调用 `text_analysis_command`，遇到 EOF 也正常结束。
- `vocab_analysis.dev` 从 3 个编译单元增加到 5 个，加入 `src/text_analysis.c`、`src/stats.c`。
- 使用同样严格选项把五个 `.c` 源文件全部编译链接成控制台程序，退出码 0，无编译警告。

### 5. 本机运行测试遇到的问题与解决（22:37 左右）

问题现象：编译生成测试程序成功，但在当前自动化环境用 PowerShell 启动生成的 `.exe` 时，Windows 返回“应用程序控制策略已阻止此文件”（`WinError 4551`）。这不是 C 断言失败，也不是源码编译错误；尝试运行参考包中的程序时也出现同一环境限制。

处理：

1. 没有把“编译成功”写成“测试通过”，本机运行结论明确记为“未执行成功”。
2. 在分支加入 `.github/workflows/member-b-tests.yml`，由 GitHub Actions 的 Ubuntu GCC 环境重新从提交源码编译并执行两个测试程序，再运行完整控制台程序的菜单烟雾测试。
3. 推送提交 `12d4b31` 后，Actions 运行 [51358542434](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/51358542434) 的作业 `gcc-c99-tests` 结论为 `success`，实际日志包含：

   ```text
   PASS: text analysis tests
   PASS: statistics and stable-sort tests
   Uppercase letters (A-Z): 1
   Lowercase letters (a-z): 14
   Words (runs of ASCII letters): 3
   Swap-case output: hELLO, WORLD! 2 BOOKS.
   No records. Statistics unavailable.
   ```

   说明：该环境问题属于构建/运行环境限制，不冒充课程要求的“程序调试 bug”；课程报告第6章仍需在后续真实开发中记录至少5个实际发现并修复的程序问题。

### 6. 当前交付状态

- 成员B负责的代码、测试、设计说明和真实开发日志已提交到 `feature/member-b-text-stats` 分支并推送到 GitHub。
- 截至本日志提交前，共 6 笔本分支独立提交（设计、文本分析、统计排序、菜单接入、README、CI），作者均为 `zzc063`，时间均为真实操作时间；本日志本身形成第 7 笔提交。
- 仍需后续真实完成：与文件加载/保存、增加/删除/修改分支整合后在完整数据上手工测试排序和汇总，补充运行截图与报告章节，录制个人讲解视频。过程性要求中的“至少6次提交且分布在至少3个真实日期”当前只满足提交次数，不满足3个日期，不能通过补写历史日期解决。

### 7. 补充：报告素材与内存检测（22:42–22:43）

- 形成 `docs/report-member-b-draft.md`（提交 `9887cbd`），整理可并入正式 Word 的接口表、算法步骤、调用关系、测试记录和总结；其中明确标注属于草稿，联调截图和5个真实程序 bug 仍需后续补齐。
- 给工作流增加 `gcc-c99-sanitizers` 作业（提交 `4a3722e`），用 `-fsanitize=address,undefined` 重新编译文本分析测试、统计排序测试以及完整主程序，在启用地址检测、未定义行为检测和泄漏检测的情况下执行相同用例及菜单8/9烟雾路径。
- 运行 [51359235141](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/51359235141) 的最终状态为 `completed / success`，两个作业均成功；实际日志再次出现 `PASS: text analysis tests`、`PASS: statistics and stable-sort tests`，且没有 AddressSanitizer 或 UndefinedBehaviorSanitizer 报错。该结果只说明已覆盖用例在这些检测器下未发现问题，不等同于形式化证明所有可能输入都内存安全。

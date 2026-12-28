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

## 2026-12-24

### 1. 接力组员D的新增、删除代码

- 刷新远端后发现 `feature/crud-interaction` 已前进到 `6e4645d`，新增 `2781b41 feat(add): 实现新增记录交互与自动编号`、`6e4645d feat(delete): 实现按编号删除的确认交互`。这两笔提交以我 12 月 23 日的 `d99f9a9` 为祖先，因此本地成员B分支可以无冲突快进整合。
- 检查了更新的 `crud_ui.h/c` 和 `main.c`：菜单4新增时调用我的 `record_recompute(node)` 计算指标，菜单5删除需要确认，菜单7/8/9调用保持正常。新增/删除函数由组员D编写，我没有冒名改写其提交。
- 使用本机 TDM-GCC 4.9.2 和 `-std=c99 -Wall -Wextra -Wpedantic -Werror -O2` 重新编译显示、查询、新增、删除四套测试和集成后的完整程序，全部编译链接成功。

### 2. 增加真实菜单会话测试（提交 `a056f60`）

新增 `tests/test_member_b_integration.py`。此前单元测试直接调用成员B函数；本次改为真正启动编译出的 `vocab_analysis`，通过标准输入逐项输入菜单编号和数据，检查输出、标准错误和退出码：

1. 菜单4连续新增六条记录（含空行、中文/全角字母、混合标点）。验证自动编号 1～6、原文不被改写、新增后指标由共用分析函数计算并显示。
2. 菜单7按词数降序，结果应为 `5,3,6,1,2,4`；其中同词数的 #3/#6 与 #1/#2 顺序保持。再独立启动一轮按小写数升序，结果为 `4,6,3,5,2,1`。
3. 菜单8在删除前应为 6 条、大写12、小写32、总字母44、单词14、平均2.33、最多词 #5；菜单5删除 #2 并确认后剩5条，再汇总为大写11、小写23、总字母34、单词12、平均2.40、最多词仍为 #5。
4. 菜单7选字段后在方向提示处 EOF，应输出取消并正常退出，不陷入菜单循环。

### 3. 在 CI 中执行端到端联调（提交 `82b6f22`）

- 工作流正常作业增加：运行组员D的 `test_crud_show_all/query/add/delete` 四套测试，再运行新的完整会话测试。
- ASan/UBSan 作业也对消毒器构建出的完整程序运行同一份端到端测试，同时启用泄漏检测。
- 运行 [51598521284](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/51598521284) 最终 `completed / success`，普通和消毒器两个作业的全部步骤成功。实际日志中：
  - 两份新集成测试日志均为 `Summary: 27 passed, 0 failed`；
  - 组员D的测试日志为 `PASS: show-all tests`、`PASS: query tests`、`PASS: add tests`、`PASS: delete tests`；
  - 没有 AddressSanitizer / UndefinedBehaviorSanitizer 报错。

本轮验证了“菜单4新增 → `record_recompute` → 显示 → 菜单7排序 → 菜单8汇总 → 菜单5删除 → 再汇总”的实现路径，没有观察到需要修复的成员B逻辑 bug，因此没有虚构调试问题。菜单1/10文件读写和菜单6修改在该提交仍为占位功能，待对应成员合入后继续；自动化的会话输出是实际文字记录，但不能冒充在本机图片中的截图。

截至 2026-12-24，我名下的真实提交已经分布在 12 月 23 日、12 月 24 日两个日期，还需至少一个后续真实日期（不能是伪造的日期）以及最终联合调试、真实程序问题和报告整合。

## 2026-12-27

### 1. 在最新完整系统上做最终联调

- 刷新远端后确认：`main` 已到达 `f6025f9`，其中已包含成员B全部提交、成员D的修改原文与重算实现 `149ca92`、成员A补齐的文件读写实现 `ae8f450`；成员C的最新提交 `92bc765`、`2b786db`、`d83202b`、`3bef7f1` 又在其上增加了数据格式文档、边界夹具、独立文件读写单元测试和文档。
- 新建工作分支 `feature/member-b-final-verification`，基于 `origin/feature/file-io`，把主分支和成员C最新测试材料一起纳入验证；没有改写其他成员的提交或作者。
- 检查了最新 `main.c`：菜单1、10调用 `file_io`，菜单2/3/4/5/6调用 `crud_ui`，菜单7/8/9调用成员B函数。此前实验中“文件读写和修改尚为占位”的状态已经结束，故把报告素材和README中过时的“尚待集成／五个源文件”表述更新为当前真实状态。

### 2. 扩展成员B端到端脚本（本日新增工作）

原脚本共27项断言，已覆盖菜单4新增、菜单7排序、菜单8汇总、菜单5删除和EOF。本次增加 `test_loaded_sample_sort_summary_and_round_trip`、`test_loaded_sample_modify_recompute_summary_and_sort` 及对应检查，共80行，使断言总数增加到46项。新增内容不是重复纯函数夹具，而是启动完整程序、从真实 `data/sample_text.txt` 加载数据并检查整个流程：

1. 加载7条；#1指标3/19/6、空记录3为全0、含额外制表符的#8为1/26/5；汇总17/92/109/30，平均4.29，最多词#4（9词）。
2. 按词数降序：`4,1,5,8,2,3,6`，相等词数稳定；保存到临时文件后逐字节比较为规范UTF-8和LF且按当前排序，重新启动程序读取该保存文件，显示顺序和汇总保持一致。
3. 加载后菜单6修改#4为 `ABC abc XYZ`，三项指标变为大写6、小写3、单词3；汇总更新为大写22、小写66、总字母88、单词24、平均3.43、最多词变为当前链表先遇到的#1（6词）；再按词数降序得 `1,5,8,2,4,3,6`，反映新的指标且稳定。
4. 新增的排序、汇总、保存、重读断言全部进入普通GCC及ASan/UBSan作业，不是只在本机编译。

### 3. 实际运行结果

- 远端分支 `feature/member-b-final-verification` 上本次测试提交的SHA为 `055a29e`（推送直连 GitHub 时连接被重置，改用 GitHub Git Data API 上传同一文件树、原作者身份与真实提交时间，远端提交由 GitHub 规范化时区后显示该SHA）。
- GitHub Actions 运行 [52121829263](https://github.com/Luyuxuan666/vocab-analysis-system/actions/runs/52121829263) 最终 `completed / success`，`gcc-c99-tests` 和 `gcc-c99-sanitizers` 两个作业全部步骤成功。
- 实际日志：
  - `PASS: text analysis tests`
  - `PASS: statistics and stable-sort tests`
  - 成员B端到端：`Summary: 46 passed, 0 failed`（普通及 sanitizer 构建各一次）；
  - 成员D的端到端：`Summary: 99 passed, 0 failed`；
  - 整机文件读写端到端：`Summary: 108 passed, 0 failed`；
  - 未出现 AddressSanitizer、UndefinedBehaviorSanitizer 或泄漏检测报错。
- 本次新增的是联调覆盖与验证证据，没有发现需要修改的成员B算法缺陷，因此仍不编造调试 bug。成员B真实提交目前已经分布在 **2026-12-23、2026-12-24、2026-12-27** 三个日期，满足至少3个真实日期的过程要求；代码、测试、报告素材仍以真实作者和实际结果记录。

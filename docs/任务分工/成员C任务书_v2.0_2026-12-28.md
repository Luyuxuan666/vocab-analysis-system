# 课程设计任务书（2026-12-28 反馈修订版）

## 成员C：数据格式、文件读写测试与讲解材料

| 项目 | 内容 |
|---|---|
| 项目名称 | 基于单链表的英语文本统计与管理系统（词汇分析系统） |
| 课程名称 | C语言程序设计（强）（课程编号：GBK2200005） |
| 小组成员 | 鲁宇轩（成员A/组长）、张子宸（成员B）、张鹏通（成员C）、赵子煜（成员D） |
| 接收人 | 成员C（张鹏通，学号：____________） |
| 发出人 | 成员A（组长，鲁宇轩，学号：____________） |
| 关联分支 | `feature/file-io`（C 的提交分支；截至核实时间 head 为 `303cb2f`） |
| 依据文件 | 2026-12-18 课程文件、《课程设计参考资料包》、2026-12-28 仓库反馈 |
| 发出日期 | 2026年12月22日 |
| 修订日期 | 2026年12月28日 |
| 文档版本 | v2.0（替代 v1.0；v1.0 作为实现阶段参考存档为 `同学C任务书_v1.0_实现阶段参考.md`） |
| 当前阶段 | 六次提交已完成；待并入 `main`、核对最终报告与视频、完成最终交付 |

> **使用说明**：本文件是组内分工文件，不是课程官方文件。若组内最终分工、接口或截止日期与本文件不同，以群内确认的最新决定为准，并同步修改本文件。资料包中的参考代码只能用于对照学习，不能整段复制后当作自己的开发成果提交。代码、提交、测试、报告和讲解视频必须一致。

> **角色更正（按 2026-12-28 反馈）**：文件读写模块 `include/file_io.h`、`src/file_io.c` 的实现和最终整合由成员A完成（A 的提交 `ae8f450` 等）。成员C不再把该模块的代码实现作为自己的任务或成果；C 的真实贡献是数据格式说明、样例与边界夹具、文件读写 C 单元测试、测试接入 CI、开发日志、报告素材和讲解材料。

> **核实时间**：2026-12-28 21:16（Asia/Shanghai）。执行前请先 `git fetch origin` 核对最新 `main` 与 `feature/file-io`；如果远端已经继续前进，以执行时的远端状态为准，并在本文件中更新记录。

## 0. 2026-12-28 反馈与当前仓库状态

### 0.1 当前事实

- 远端 `main` 截至核实时间为 `5e5b2b2eed4b55cc7e85dc542b92677ac38d5b09`，提交信息为 `docs(report): 完成课程设计报告终稿并补充文件模块成员分工`；该提交新增了 `deliverables/final-report/课程设计报告_英语文本统计与管理系统_终稿.docx` 和同名 `.pdf`，并在 README/M1 中补上了成员C的分工行。截图中提到的 `aec0619` 之后，`main` 又前进了 2 个提交到 `5e5b2b2`。
- 成员C的 `feature/file-io` 分支 head 为 `303cb2fa1c94c13d6b7e9c06885df78c3aa9a715`；六次提交均已完成，工作区干净。
- PR #3 标题为 `test(member-b): 完成最新全系统联调并补齐最终验证记录`，当前为 **Open Draft**，head 是成员B的 `feature/member-b-final-verification`（`2963af2`），不是 `feature/file-io`。PR #3 的提交中包含 C 的前四次提交 `92bc765`、`2b786db`、`d83202b`、`3bef7f1`，但**不包含** C 后两次提交 `e1c756c`（UTF-8 路径测试）和 `303cb2f`（README 与视频提纲）。
- 目前没有以 `feature/file-io` 为 head 的 Pull Request；`main` 上也尚未合入 C 的独立文件（`docs/数据文件格式.md`、`tests/test_file_io.c`、`data/fixtures/`、`docs/dev-log-member-c.md` 等）。
- 本地克隆的 `main` 仍停在旧提交 `f6025f9`，截至核实时间落后远端 `main` **9 个提交**；`feature/file-io` 本地分支在 `303cb2f`，与远端分支一致。网络直连 GitHub 偶有超时/重置，需要时可重试或使用 GitHub Desktop，不要通过改写历史来“同步”。
- `main` 的 README 与 `docs/M1-scenario.md` 现在都已包含成员C的分工行。README 当前写成“在 `feature/file-io` 分支提交……”，M1 当前写成“数据文件格式说明、测试夹具、文件模块验证材料与讲解提纲”。分工行可以作为基础，但“负责”关系还需要按第 7 节建议核对措辞：C 负责文件模块文档、测试与讲解材料，A 负责实现和最终整合。
- 最终报告终稿已经在 `main` 上；实际个人讲解视频尚未录制，仓库里只有 C 的视频提纲。最终可执行程序、源码压缩包、编译运行说明、样例数据和报告/视频的超星提交仍未完成，按课程通知由组长统一提交，C 负责核对本人材料是否齐套。

### 0.2 反馈逐项对照

| 反馈项 | 截至 2026-12-28 21:16 的状态 | 下一步（负责人） |
|---|---|---|
| 本地 `main` 落后远端 | 本地 `main` 在 `f6025f9`；远端 `main` 在 `5e5b2b2`，落后 9 个提交 | C 先 `git fetch origin`，再更新本地 `main`；不要 rebase/强制推送（C） |
| PR #3 仍是打开草稿 | PR #3 为 B 的最终验证分支，Open Draft 未合并 | A/B 决定何时撤下 Draft 并合并；C 不直接修改 B 的分支（A/B） |
| C 最近两次提交未包含在 PR #3 | `e1c756c`、`303cb2f` 只在 `feature/file-io`，不在 PR #3 | A/B 决定更新 PR #3 还是为 `feature/file-io` 另开 PR；C 提供分支并配合解决冲突（A/B/C） |
| `feature/file-io` 没有独立 PR | 当前没有以该分支为 head 的 PR | 先合并/同步最新 `main`，再开 PR 或并入 PR #3；保留六次提交，不要 squash（A/B/C） |
| README/M1 成员名单 | `main` 的 `5e5b2b2` 已补回 C 的分工行；README 措辞偏被动 | C 按第 7 节建议核对并提给 A；A 更新 `main`（A/C） |
| 最终交付物未齐套 | 最终报告终稿已在 `main`；视频尚未录制；最终打包/超星提交未完成 | A 负责终稿/最终提交，C 录制视频并核对本人材料（A/C） |
| C 的任务边界 | 原 v1.0 按“C 实现 file_io”编写，不符合现状 | 本 v2.0 已更正为：C 文档、夹具、测试、CI、日志、报告和讲解材料；A 实现和最终整合（C） |

## 1. C 的最终任务

你负责文件读写模块的**数据格式、样例与边界夹具、独立 C 单元测试、CI 接入、开发日志、报告素材和讲解材料**，不负责 `file_io` 的代码实现。当前阶段的最终任务是：

1. 配合 A/B 把 `feature/file-io` 的六次提交完整并入 `main`，特别是 C 的 `e1c756c` 和 `303cb2f`；保持原作者、原日期和提交顺序，不把六次提交压缩成一次。
2. 核对 `main` 上的最终报告、README 和 M1 是否准确包含 C 的工作，并确保成员分工写明：C 负责文件模块文档、测试与讲解材料，A 负责实现和最终整合。
3. 在 `docs/video-outline-member-c.md` 基础上录制 3～5 分钟个人讲解视频；视频必须能对应到真实文件、提交、测试输出和 C 实际发现的问题。
4. 配合组长完成最终交付核对：报告 PDF、源码压缩包、可执行程序、编译运行说明、样例数据和视频是否齐套，再按课程通知在超星提交。

**验收口径**：`main` 上能看到 C 的六次提交（或 PR 合并结果）和 C 的实际文件；C 的测试与 CI 结果可复核；最终报告/M1/README 的成员分工与实现归属一致；个人视频已录并内容一致；最终交付物中包含 C 的数据格式、夹具、测试和讲解材料。

## 2. 已经完成的 C 交付

### 2.1 六次提交

| 次数 | 实际日期 | 提交 | 内容 | 验证 |
|---:|---|---|---|---|
| 1 | 2026-12-26 | `92bc765a685f4ce50cce663e1b484442db15301a` | `docs/数据文件格式.md`、`data/fixtures/`（20 个夹具、README、生成脚本） | 数据/文档类；后续测试加载全部夹具 |
| 2 | 2026-12-26 | `2b786db44e64945b32087ce07799823866aa767d` | `tests/test_file_io.c`：读行、加载、坏文件行号、重复编号、失败原子性 | 本地通过；GitHub Actions `51892665992` success |
| 3 | 2026-12-27 | `d83202b1b45c44edd738c81174b83a3c10c18429` | 保存/重读、空表、错误路径、菜单路径引号/取消/EOF；`.gitattributes` 与两个 CRLF 夹具修复 | 本地通过；GitHub Actions `52047270380` success |
| 4 | 2026-12-27 | `3bef7f1837f496cfe9edd2571dd80847c0d7a637` | `docs/dev-log-member-c.md`、`docs/report-member-c-draft.md` | 文档提交；无新 CI |
| 5 | 2026-12-28 | `e1c756cde9084a02b00df3c76a6ea74f781e8b15` | `tests/test_file_io.c`：UTF-8 中文/空格路径保存重读、命令包装引号路径 | 本地通过；GitHub Actions `52189187984` success |
| 6 | 2026-12-28 | `303cb2fa1c94c13d6b7e9c06885df78c3aa9a715` | `README.md` 成员分工/测试命令、`docs/video-outline-member-c.md` | 文档提交；无新 CI |

六次提交分布在 **2026-12-26、2026-12-27、2026-12-28** 三个日期，每天两次，作者均为 `zhangpengtong <3448427928@shu.edu.cn>`。前四次提交已出现在 PR #3 的历史中；后两次仍只在 `feature/file-io` 分支。

### 2.2 C 实际负责的文件

| 文件或目录 | 归属 | 状态与说明 |
|---|---|---|
| `docs/数据文件格式.md` | C | 已完成；格式、规则、样例、20 个夹具索引 |
| `data/fixtures/` | C | 已完成；20 个夹具、README、`make_fixtures.py` |
| `tests/test_file_io.c` | C | 已完成；读行/加载/保存/菜单/UTF-8 路径测试 |
| `.gitattributes` | C | 已完成；样例 `eol=lf`、夹具 `-text`，保护 CRLF/CR 夹具字节 |
| `docs/dev-log-member-c.md` | C | 已完成；真实提交、失败、修正与验证记录 |
| `docs/report-member-c-draft.md` | C | 已完成；供最终报告摘用的 C 部分素材 |
| `docs/video-outline-member-c.md` | C | 已完成提纲；实际视频尚未录制 |
| `README.md` / `docs/M1-scenario.md` 的 C 分工行 | A/C | `main` 已补回 C；C 核对措辞，A 控制 `main` 更新 |
| `.github/workflows/member-b-tests.yml` 的 C 测试接入 | C/组内共用 | 已接入普通 GCC 与 ASan/UBSan 任务 |
| `data/sample_text.txt` | 共用 | 7 条公共样例；C 在文档中补充指标说明 |
| `include/file_io.h`、`src/file_io.c` | A | **不是 C 的实现**；A 完成实现和最终整合 |
| `tests/test_file_io_integration.py` | A | A 的整机文件读写回归；C 的单元测试与其互补 |

### 2.3 测试与 CI 证据

本地运行：

```text
gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude tests/test_file_io.c src/file_io.c src/list.c src/text_analysis.c -o build/test_file_io.exe
.\build\test_file_io.exe
All file I/O read/load/save tests passed.
```

覆盖范围：`file_read_line` 的 0/1/127/128/129/5000 字节、空行、EOF、嵌入 NUL、CR 保留；`file_load_records` 的正常夹具、CRLF/末行无换行、空文件、坏文件行号、重复编号、缺失文件、加载失败原子性；`file_save_records` 的样本往返、空表 0 字节、错误路径、当前顺序、`saved_count`；`file_load_command`/`file_save_command` 的引号路径、空行取消、EOF；UTF-8 中文/空格路径；CRLF 夹具原始字节。

C 单元测试的两个真实问题已经写入开发日志和报告草稿：

1. F07 长行夹具预期指标原本误写为大写 5000、小写 5000、单词 2；实际正文全为小写，正确为大写 0、小写 10000、单词 2。
2. Windows `autocrlf` 曾把 `valid_crlf_no_final_lf.txt`、`invalid_cr_only_line.txt` 提交成 LF；通过 `.gitattributes` 和重新暂存修正，并验证仓库对象字节为 16/2 字节且各含一个 CRLF。

## 3. 角色边界

- **A**：`include/file_io.h`、`src/file_io.c` 的实现与菜单1/10接入（包括 `ae8f450`）；最终整合、最终报告终稿、README/M1 和 `main` 的维护；最终交付提交。
- **C**：文件模块的数据格式文档、样例/夹具、独立测试、CI 接入、开发日志、报告草稿、视频提纲和视频；核对最终报告与成员分工中的 C 部分；配合 A/B 合并自己的提交。
- **B**：统计/分析模块和 PR #3 的最终验证分支；A/B 共同决定 PR 合并顺序。
- **D**：查询/增删改交互和持久化边界回归；D 的模块与报告素材已在 `main` 的其他提交中并入。

C 不应该：把 A 的 `file_io` 代码说成自己手写；直接修改 `main`；直接改动 B 的 PR #3 分支；用 rebase、force push、改作者、改日期或 squash 把六次提交伪装成别的历史。需要改主分支或 B 的分支时，由对应负责人操作，C 提供材料、提交和验证结果。

## 4. 文件读写接口（实际）

以下接口以仓库当前 `include/file_io.h` 为准。实现由 A 完成；C 的测试调用这些接口验证行为。

```c
typedef enum FileIoStatus {
    FILE_IO_OK = 0,
    FILE_IO_CANCELLED = 1,
    FILE_IO_INPUT_CLOSED = 2,
    FILE_IO_ERR_ARGUMENT = -1,
    FILE_IO_ERR_OPEN = -2,
    FILE_IO_ERR_MEMORY = -3,
    FILE_IO_ERR_FORMAT = -4,
    FILE_IO_ERR_DUPLICATE_ID = -5,
    FILE_IO_ERR_READ = -6,
    FILE_IO_ERR_WRITE = -7
} FileIoStatus;

char *file_read_line(FILE *in, size_t *length, int *error);
const char *file_status_message(FileIoStatus status);
FileIoStatus file_load_records(const char *path, Record **head,
                               int *loaded_count, int *error_line);
FileIoStatus file_save_records(const char *path, const Record *head,
                               int *saved_count);
FileIoStatus file_load_command(Record **head, FILE *in, FILE *out);
FileIoStatus file_save_command(const Record *head, FILE *in, FILE *out);
```

关键语义：`file_read_line` 动态读一行，空行返回长度 0 的非空缓冲区，正常 EOF 返回 NULL 且 `*error=0`；`file_load_records` 用临时链表加载，失败不修改旧链表，格式/重复错误通过 `error_line` 报告行号；`file_save_records` 按当前顺序保存，空表写 0 字节文件，通过 `saved_count` 返回条数；两个命令包装函数实现菜单1/10的路径输入、空行取消和 EOF。更完整的实现阶段规则见存档 `同学C任务书_v1.0_实现阶段参考.md` 和仓库 `docs/数据文件格式.md`。

数据格式要点：`正整数编号<TAB>正文<LF>`；编号唯一；正文可空、可以含额外 TAB 和中文；读取兼容 CRLF 和末行无换行；保存统一 LF；空文件按 0 条记录加载；空行、缺 TAB、编号 0/负数/字母/溢出、重复编号、嵌入 NUL 判错；默认不支持 UTF-8 BOM。

## 5. 最终报告核对

`main` 当前已有终稿：

- `deliverables/final-report/课程设计报告_英语文本统计与管理系统_终稿.docx`
- `deliverables/final-report/课程设计报告_英语文本统计与管理系统_终稿.pdf`

C 需要以 `docs/report-member-c-draft.md` 为依据核对终稿，至少确认：

1. 1.1 数据文件格式：格式、字段、行尾、编码、空文件、BOM、前导零、重复编号、嵌入 NUL、额外 TAB 等约定与 C 的文档一致。
2. 4.2.4 文件加载、校验与失败原子性：动态读行、编号解析、临时链表、原子替换、CRLF、NUL、行号；文字应如实说明实现由 A 完成、C 的测试验证了行为。
3. 4.2.5 保存部分：格式、按当前顺序逐项写入、`fflush`/`fclose`、空表、限制；不要写 C 实现了保存代码。
4. 5.2 测试用例表：T02、T15、T17～T20 与 C 的单元测试/夹具对应；实际结果必须能对应到仓库证据。
5. 第6章：C 的两个真实问题（F07 指标错误、CRLF 夹具被 autocrlf 改成 LF）是否写入；全组需要至少 5 个真实问题，其他问题由 B/D/A 的真实记录补足。
6. 附录 A.1 和附录 B：C 的讲解要点和文件清单是否包含 C 的数据格式、夹具、测试、开发日志和视频素材。
7. 成员贡献/分工表：C 负责文件模块文档、测试夹具、文件读写测试与讲解材料；A 负责文件读写实现和最终整合。两者不能混写。

若终稿缺少上述 C 的内容，或分工表述不准确，C 应把具体段落、建议文字和证据发给 A，由 A 修改最终报告；C 不自行改写 `main` 上的终稿或 `main` 的提交历史。

## 6. 个人讲解视频

- 提纲文件：`docs/video-outline-member-c.md`（已在 `303cb2f` 提交中）。
- 实际视频尚未录制；课程要求 3～5 分钟、本人出镜或真实录音、能对应代码/提交/测试。
- 视频必须说明：`include/file_io.h`、`src/file_io.c` 的实现由 A 完成；C 的贡献是数据格式、夹具、测试、CI、开发日志、报告和讲解材料。
- 展示内容：`tests/test_file_io.c` 的测试命令与输出、C 的六次提交、F07 指标问题和 CRLF 夹具修复的定位/修改/验证。
- 录屏时不要展示或泄露账号、令牌、密码和他人隐私；不要只放幻灯片。
- 视频按老师要求的渠道提交（如超星），并在本任务书的回执中登记视频文件名/链接和提交日期。

## 7. 成员名单与 README/M1 同步建议

`main` 的 `5e5b2b2` 已经补回 C 的 README/M1 分工行；但 README 现行写法偏“分支提交记录”，建议 A 在后续文档修订中改成主动职责表述，并保持 A 的实现归属。建议文字：

- README 成员表 C 行：
  `| 张鹏通 | zhangpengtong | 负责文件模块文档、样例与测试夹具、文件读写C单元测试、CI接入、开发日志、报告素材与讲解提纲；文件模块代码实现与最终整合由A完成 |`
- README 成员表 A 行可保留并明确：`……补齐文件读写模块（代码实现）并完成最终整合`。
- M1 成员表 C 行：`张鹏通 | 数据文件格式说明、测试夹具、文件模块文档/测试与讲解材料`。
- 文件读写模块章节可补充：`tests/test_file_io.c` 是 C 的单元测试，`file_io` 实现归属 A。
- C 的分支 README 已有 C 的分工/test 命令；合并时若与 `main` 的最终报告章节冲突，保留 `main` 的最终报告/成员行，再补入 C 的测试命令和职责措辞，不要整段回退 `main`。

这些修改需要 A 在 `main` 上确认或合并；C 可以把建议文字和 diff 发给 A，不直接修改 `main`。

## 8. 合并与 PR 处理

当前 PR #3 是 B 的最终验证 PR，且包含 C 的前四次提交；C 的后两次提交还只在 `feature/file-io`。建议 A/B 在以下两种方式中选择一种，C 配合：

1. **更新 PR #3**：由 B 将 C 的 `e1c756c`、`303cb2f` 并入 B 的最终验证分支（或由 B 确认其他不破坏历史的做法），再撤下 Draft、合并 PR #3。C 提供分支、提交和冲突解决建议，不直接改动 B 的分支。
2. **单独为 `feature/file-io` 开 PR**：C 先在本地同步最新 `main`，把 `main` 合并进 `feature/file-io`（用 merge，不用 rebase/force），解决 README 等冲突并跑测试，再开一个以 `feature/file-io` 为 head、`main` 为 base 的 PR；由 A 合并。若 PR #3 先合并，这个 PR 可能只需要带上后两次提交，Git 会自动识别已存在的前四次提交。

无论哪种方式，都要保证：

- `main` 最终包含 C 的 `e1c756c`、`303cb2f` 以及 C 的前四次提交，且保留原提交作者和日期；
- 不使用 squash 把六次提交压成一次；
- 不把 C 的代码成果和 A 的实现混写在提交信息/报告中；
- 合并前重新运行 C 的测试，至少确认 `All file I/O read/load/save tests passed.`。

C 的本地同步和检查命令（网络可用时）：

```powershell
git fetch origin
git switch main
git pull --ff-only
git switch feature/file-io
git status
git log --oneline --decorate -8
```

如果 `git fetch` 失败，先重试或使用 GitHub Desktop；不要用修改作者/日期、强制推送或删除历史记录的方式绕过网络问题。当前截图显示本地 `main` 已落后远端 7 个提交；实际核实为落后 9 个提交，执行前以当时 `origin/main` 为准。

## 9. 最终交付物核对

组长/负责人最终需要提交的课程交付物通常包括：统一排版的报告 PDF、源码压缩包、可执行程序、编译运行说明、样例数据、个人讲解视频和仓库链接/提交记录。C 需要核对以下与本人有关的部分：

- 数据格式文档在最终源码包/仓库中；
- 20 个夹具、`make_fixtures.py`、`.gitattributes` 和样例数据完整；
- `tests/test_file_io.c` 及 CI 工作流在最终仓库中，测试可运行；
- 开发日志、报告 C 部分、视频提纲和实际视频；
- README/M1 和最终报告中的 C 分工与 A 的实现归属准确；
- 反馈中提到的“工作母版/最终报告统一排版/超星提交”由 A/组长负责，C 不代填 A 的个人部分，但要提醒并核对 C 自己的材料。

## 10. 剩余任务清单

| 优先级 | 任务 | 负责人 | 状态 |
|---:|---|---|---|
| 1 | 将 C 的 `e1c756c`、`303cb2f` 及前四次提交完整并入 `main`（更新 PR #3 或新开 `feature/file-io` PR） | A/B 主导，C 配合 | 待办 |
| 2 | 核对 `main` 最终报告是否包含 C 的 1.1/4.2.4/4.2.5/5.2/第6章/附录 A.1/B 与正确分工；缺则把文字发给 A | C 核对，A 修终稿 | 待办 |
| 3 | 核对 README/M1 的 C 分工措辞（C 负责文档/测试/讲解，A 负责实现/整合） | C 提建议，A 更新 `main` | 部分完成：main 已有 C 行，措辞待优化 |
| 4 | 录制 3～5 分钟个人讲解视频并按老师要求提交 | C | 待办 |
| 5 | 确认源码包、可执行程序、编译运行说明、样例数据、报告 PDF 和视频齐套 | A/组长提交，C 核对本人材料 | 待办 |
| 6 | 同步本地 `main` 与远端（当前本地落后 9 个提交） | C | 待办 |
| 7 | 继续保留 C 的六次提交原记录，不修改作者/日期，不 squash | 全体 | 已完成，合并时必须保持 |

## 11. 完成定义（最终阶段）

| 状态 | 完成项 |
|---|---|
| 已完成 | C 的六次提交已完成，分布在 2026-12-26、2026-12-27、2026-12-28 三个日期 |
| 已完成 | C 的 C 单元测试覆盖读行、加载、失败原子性、保存、菜单路径、UTF-8 路径和 CRLF 夹具 |
| 已完成 | 数据格式文档、20 个夹具、`.gitattributes`、开发日志、报告草稿和视频提纲已提交到 `feature/file-io` |
| 待办 | C 的后两次提交 `e1c756c`、`303cb2f` 已在 `main` 上可见（当前尚未） |
| 待办 | C 的全部六次提交已进入 `main` 或已有一个明确待合并的 PR（当前 PR #3 只含前四次） |
| 待办 | 最终报告的 C 部分和成员分工已核对，A 的实现归属与 C 的文档/测试/讲解归属一致 |
| 待办 | README/M1 的 C 分工措辞已按建议核对/更新 |
| 待办 | 3～5 分钟个人视频已录制并登记提交 |
| 待办 | 最终交付物已按课程通知在超星提交，C 的材料齐套 |
| 待办 | 本地 `main` 已同步到最新远端（当前落后 9 个提交） |

---

**提醒**：本任务书 v2.0 的作用是纠正“C 实现 file_io”的旧计划，并把反馈中的整合、报告、视频和最终交付事项落到 C 的任务上。C 的贡献是真实可查的文档、夹具、测试、CI 和讲解材料；不要为了把任务写满而把 A 的实现说成自己的。实现阶段的详细格式/接口/测试规范仍可在存档的 v1.0 和仓库文件中查阅。

## 附录 A：2026-12-28 反馈核对回执

| 反馈项 | 核实结果 | 负责人 | 完成日期/签名 |
|---|---|---|---|
| 本地仓库落后远端 | 本地 `main` 在 `f6025f9`，远端 `main` 在 `5e5b2b2`，落后 9 个提交 | C | ____________ |
| PR #3 状态 | Open Draft，B 的最终验证分支，未合并 | A/B | ____________ |
| C 的最近两次提交 | `e1c756c`、`303cb2f` 只在 `feature/file-io`，不在 PR #3 | A/B/C | ____________ |
| C 分支独立 PR | 当前没有以 `feature/file-io` 为 head 的 PR | A/B/C | ____________ |
| README/M1 成员名单 | `main` 5e5b2b2 已补回 C 的分工行；README 措辞待优化 | A/C | ____________ |
| 最终报告 | `main` 已有终稿 docx/pdf；C 需核对本人章节和分工 | C/A | ____________ |
| 个人视频 | 只有 `docs/video-outline-member-c.md`；实际视频未录制 | C | ____________ |
| 最终交付物/超星提交 | 尚未完成最终打包提交 | A/组长 | ____________ |

成员C签字/日期：____________

## 附录 B：C 最终交接检查

- [ ] 六次提交 hash、日期、作者与远端分支一致。
- [ ] `main` 或待合并 PR 中包含 C 的所有提交。
- [ ] 最终报告中 C 的章节与 C 的草稿一致，未把 A 的实现写成 C 的代码。
- [ ] README/M1/成员表中的 C 分工准确。
- [ ] `docs/数据文件格式.md`、`data/fixtures/`、`tests/test_file_io.c`、`.gitattributes`、开发日志、报告草稿、视频提纲和实际视频可找到。
- [ ] 最终源码包、可执行程序、编译运行说明、样例数据和报告 PDF 已核对。
- [ ] 超星提交由负责人完成，C 已确认本人材料被包含。

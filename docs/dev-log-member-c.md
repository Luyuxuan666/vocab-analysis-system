# 成员C开发日志：数据格式、夹具与文件读写测试

| 项目 | 内容 |
|---|---|
| 成员 | 张鹏通（zhangpengtong） |
| 模块 | 数据文件格式、样例/边界夹具、文件读写单元测试、测试文档 |
| 开发日期 | 2026-12-26 至 2026-12-27 |
| 分支 | `feature/file-io` |
| 编译环境 | MinGW-W64 GCC 14.2.0 / Windows； GitHub Actions 使用 Ubuntu GCC |
| 相关实现 | `include/file_io.h`、`src/file_io.c` 由成员A（Luyuxuan666）在 `ae8f450` 中补齐并接入菜单1/10 |

本日志只记录成员C实际完成的文档、夹具、测试和验证，不把成员A完成的 `file_io` 实现写成自己的代码。C 的提交是在 A 的实现基础上补充数据格式约定、边界夹具、独立测试和报告素材，并记录测试中实际发现的问题。

## 1. 提交批次总览

| 批次 | 实际日期 | 提交 | 内容 |
|---|---|---|---|
| 1 | 2026-12-26 | `92bc765` | `docs/数据文件格式.md`、`data/fixtures/`（20 个夹具、README、生成脚本） |
| 2 | 2026-12-26 | `2b786db` | `tests/test_file_io.c` 的读行/加载测试、CI 接入；修正 F07 长行指标 |
| 3 | 2026-12-27 | `d83202b` | 保存/重读/菜单路径测试；`.gitattributes` 与两个 CRLF 夹具修复 |
| 4 | 2026-12-27 | 包含本文件的提交 | 成员C开发日志与报告素材 |

前三次提交的作者和提交时间均为实际记录；实测 CI 结果见各批次的验证小节。

## 2. 与 A 实现的边界

- `include/file_io.h`、`src/file_io.c` 的实现和菜单1/10接入由 A 在 `ae8f450` 完成。C 没有重写这两个文件，不把其中的实现声称为自己的代码。
- C 的贡献是：数据格式文档、样例与边界夹具、独立的 C 单元测试、测试接入 CI、开发日志和报告素材。这些内容可以在 `feature/file-io` 的提交历史和测试文件中直接核对。
- 如果课程要求成员C手写文件读写核心代码，应与老师或组长沟通解决，不能用改写 A 的代码、改作者、改日期的方式补造个人实现。

## 3. 2026-12-26：数据格式与夹具（`92bc765`）

### 设计选择

- 先阅读仓库当前 `include/file_io.h`、`src/file_io.c`，按实际接口写文档：`FileIoStatus`、`file_load_records(..., int *loaded_count, ...)`、`file_save_records(..., int *saved_count)`、`file_load_command`、`file_save_command`，而不是照搬资料包中的旧接口。
- 数据格式约定为：每行一条记录，`正整数编号<TAB>正文<LF>`；编号在文件中唯一；读取兼容 CRLF 和末行无换行；保存统一 LF；正文可以为空，可以含额外 TAB；空物理行、缺 TAB、编号 0/负数/字母/溢出、重复编号、嵌入 NUL 均判为格式错误并报告行号。
- 空文件按 0 条记录成功加载，与 A 的 `file_load_records` 实现一致；文件默认无 BOM，文档中注明这一约定。
- 用 `data/fixtures/make_fixtures.py` 按原始字节生成 20 个夹具，覆盖：正常、CRLF/末行无换行、空正文、额外 TAB、前导零、最大编号、长行、空文件、尾部空格、正文中间 CR、空行、缺 TAB、0、负数、字母、溢出、重复编号、嵌入 NUL、前导空格、纯 CR 行。
- 夹具文件用原始字节生成，避免用文本编辑器保存时被换行符转换或插入/删除 NUL。

### 实际发现

- 本批文档和夹具 README 最初把 F07 长行的预期指标写成“大写 5000、小写 5000、单词 2”。该夹具正文实际是 5000 个小写 `a` 加一个空格加 5000 个小写 `z`，正确指标应为大写 0、小写 10000、单词 2。这个问题在第2批编写单元测试时暴露并修正。
- 在 Windows 工作区，Git 的 `core.autocrlf=true` 会把包含 CRLF 的夹具在提交时规范成 LF，导致 `valid_crlf_no_final_lf.txt` 和 `invalid_cr_only_line.txt` 在仓库对象中丢失 CRLF。这个问题在第3批做保存/重读测试时发现，并新增 `.gitattributes` 修复。

### 验证

- 数据格式文档与 A 的 `file_io` 实现逐项对照；第2、3批的单元测试加载并检查了本批全部夹具的状态码和行号。
- 第一次提交以文档和数据为主，没有触发代码测试工作流；后续 C 单元测试和 GitHub Actions 对读行、加载、保存和坏文件路径做了验证。

## 4. 2026-12-26：读行与加载测试（`2b786db`）

### 设计选择

- 新增 `tests/test_file_io.c`，直接调用 `file_read_line` 和 `file_load_records`，不通过菜单和 Python 脚本，以获得函数级的错误码、行号和内存所有权检查。
- `file_read_line` 覆盖长度 0、1、127、128、129、5000 字节，空行、EOF、嵌入 NUL、CR 保留、`NULL` 流以及 `length/error` 可为 `NULL` 的边界。长度 127～129 用于检查初始容量 128 的扩容边界。
- `file_load_records` 覆盖正常夹具、CRLF/末行无换行、空正文、额外 TAB、前导零、最大编号、长行、空文件、样例的 7 条指标，以及空行、缺 TAB、0、负数、字母、溢出、重复编号、嵌入 NUL、前导空格、纯 CR 行的错误状态和行号。
- 失败原子性：每次坏文件加载前先加载 `valid_basic.txt`，确认失败后旧链表仍有 3 条记录且内容不变，`loaded_count` 为 0。
- 把测试接入 `.github/workflows/member-b-tests.yml` 的普通 GCC 和 ASan/UBSan 任务。工作流原有的路径过滤也加入 `tests/test_file_io.c`。
- 测试中的长行检查使用 `strlen(text) == 10001` 和指标 5000/5000/2 修正为 0/10000/2；前者检查字节数，后者检查 `record_recompute` 是否正确。

### 实际失败与修正

- 第一次运行测试时“valid_long_line: ID 1 metrics”失败。检查夹具字节后确认 10000 个字母全是小写，指标应为大写 0、小写 10000、单词 2；错误在文档和测试预期，不在 `file_io` 实现。修正了夹具 README、数据格式文档和测试预期。
- 在 Windows 工作区直接比较保存文件与 `data/sample_text.txt` 的字节时失败，原因是工作区样例被 `autocrlf` 转为 CRLF；该问题在第3批通过 `.gitattributes`（样例 `eol=lf`）解决，未通过放宽测试断言来掩盖。

### 验证

- 本地运行 `tests/test_file_io.exe` 输出 `All file I/O read/load tests passed.`。
- GitHub Actions 运行 `51892665992`（提交 `2b786db`）完成，结论为 success。

## 5. 2026-12-27：保存、重读与菜单路径测试（`d83202b`）

### 设计选择

- 扩展 `file_save_records` 测试：加载 7 条样例→保存→逐字节比较输入和输出→重新加载核对 7 条记录和指标；空链表保存为 0 字节文件；空路径、缺失目录、`saved_count`；用 ID 2、1 的临时链表检查保存保持当前链表顺序而不是按编号排序。
- 扩展 `file_load_command`、`file_save_command` 测试：带引号的输入/输出路径、空行取消（`FILE_IO_CANCELLED`）、EOF（`FILE_IO_INPUT_CLOSED`），并清理所有临时文件。
- 新增原始字节测试：`valid_crlf_no_final_lf.txt` 必须是 16 字节、第一行末尾有 CRLF、末尾没有换行；`invalid_cr_only_line.txt` 必须是 2 字节 CRLF。
- 新增 `.gitattributes`：`data/sample_text.txt text eol=lf`，`data/fixtures/* -text`，避免 Windows 换行转换破坏夹具的 CRLF/CR 边界数据。

### 实际失败与修正

- 编译后“saved sample should match the input bytes”失败。检查发现样例文件在 Windows 工作区是 CRLF（仓库对象是 LF），而保存函数按约定写 LF。处理方式：增加 `eol=lf` 属性，并把工作区样例恢复为对象中的 LF；保存测试坚持按字节比较，没有改成只比较模糊内容。
- 检查 `git ls-files --eol` 发现两个 CRLF 夹具在索引中已经是 LF（`i/lf w/crlf attr/-text`），即此前的提交受 `autocrlf` 影响，仓库里实际没有 CRLF 夹具。处理方式：增加 `.gitattributes` 的 `-text` 规则，重新暂存两个夹具并确认索引字节为 16 字节/2 字节、各含一个 CRLF；随后 CI 上也核对到 16 字节和 1 个 CRLF。
- 本地测试最终输出 `All file I/O read/load/save tests passed.`；GitHub Actions 运行 `52047270380`（提交 `d83202b`）完成，结论为 success。

## 6. 2026-12-27：报告素材（包含本文件的提交）

- 新增 `docs/report-member-c-draft.md`，整理数据格式、加载/保存设计说明、测试用例与结果、调试问题、限制和附录讲稿要点，供最终课程设计报告摘用。
- 报告素材明确写明：`include/file_io.h`、`src/file_io.c` 由 A 实现；C 负责数据格式、夹具、测试和文档。报告的文字、仓库提交和讲解视频必须保持一致。

## 7. 遗留限制

- 数据文件默认不支持 UTF-8 BOM；如果文件带 BOM，第一行会被判为格式错误。是否支持 BOM 需要全组统一约定后同时修改代码、文档和测试。
- 保存采用覆盖写，不保证失败时目标文件的原子替换；加载失败的原子性由临时链表保证。两者在报告中应如实区分。
- 普通单元测试无法稳定模拟内存分配失败、磁盘写满和 `fclose` 失败；这些路径主要通过代码走查和已有集成测试覆盖，报告不应声称已经逐一实测。
- UTF-8 中文路径、带空格路径和完整菜单链路由 A 的 `tests/test_file_io_integration.py` 覆盖；C 的 C 单元测试重点覆盖 `file_io` 的 API 层行为，两者相互补充。

# 基于单链表的英语文本统计与管理系统

C语言程序设计（强）课程设计项目仓库。

**自选场景：**面向英语学习者或教师的多行文本记录管理。每条记录保存编号、原文、大写字母数、小写字母数和单词数；核心数据全部保存在自行实现的单链表中，不使用现成链表容器。

**当前进度：**菜单 1～10 已全部接入，文件加载/保存、显示、查询、增加、删除、修改、排序、汇总统计、任意行分析均可使用。

## 功能与菜单

| 菜单 | 功能 |
|---|---|
| 1 | 从文件加载记录；全部成功后替换内存旧数据，失败保留原数据 |
| 2 | 显示全部记录及统计指标 |
| 3 | 按编号查询，不存在有明确提示 |
| 4 | 增加一条文本记录，自动编号并重算指标 |
| 5 | 按编号确认删除 |
| 6 | 修改原文并重算指标 |
| 7 | 按编号、单词数、大写数或小写数稳定排序 |
| 8 | 显示记录数、字母总数、单词总数、平均词数等汇总 |
| 9 | 任意行分析：大小写计数、单词计数、大小写互换 |
| 10 | 将当前链表按当前顺序保存到文件 |
| 0 | 退出并释放整条链表 |

## 编译运行

完整程序由六个 `.c` 源文件组成。在仓库根目录，Windows PowerShell 可用本机 MinGW GCC：

```powershell
New-Item -ItemType Directory -Path build -Force | Out-Null
gcc -std=c99 -Wall -Wextra -Wpedantic -O2 -Iinclude `
  src/main.c src/list.c src/crud_ui.c src/file_io.c src/text_analysis.c src/stats.c `
  -o build/vocab_analysis.exe
.\build\vocab_analysis.exe
```

也可以直接用 Dev-C++ 5.11 打开根目录的 `vocab_analysis.dev`（已加入六个源文件），按 F9 编译、F10 运行。若 Dev-C++ 提示项目编译器配置改变，按当前 TDM-GCC 64 位 Release 保存即可。Linux/macOS 去掉 `.exe` 后缀并用 `./build/vocab_analysis` 运行。

运行后输入 `1`，再输入样例路径 `data/sample_text.txt` 加载7条记录；随后可选 `2` 显示、`3` 查询、`8` 统计、`9` 任意行分析、`10` 保存，`0` 退出。文件中有意留出编号缺口，最大编号为8，新增记录会分配9。

## 样例数据与文件格式

`data/sample_text.txt` 是 UTF-8 纯文本，每行一条记录，格式为“十进制正整数编号 + 一个制表符 + 原文”。正文可以为空，可以包含中文、空格、标点、数字和额外制表符。读取兼容 CRLF 和末行无换行，保存统一为 LF。空物理行、缺少制表符、编号非正整数/溢出、重复编号、嵌入 NUL 的文件会被拒绝并报告行号，且不破坏已经加载的链表。

统计口径：只把 ASCII `A-Z`、`a-z` 计入字母；连续的 ASCII 字母段算一个单词；大小写转换是大小写互换，其余字节原样保留。例如 `Hello, 世界! I have 2 books.` 大写2、小写13、单词4，互换为 `hELLO, 世界! i HAVE 2 BOOKS.`。

## 小组成员与分工

| 成员 | GitHub | 负责内容 |
|---|---|---|
| 鲁宇轩（组长） | Luyuxuan666 | 场景定义、单链表底层、编号分配、正文替换、主菜单框架与最终集成；补齐文件读写模块（代码实现）并完成最终整合 |
| 张子宸 | zzc063 | `text_analysis`、`stats`：ASCII 统计口径、大小写互换、单词计数、指标重算、稳定插入排序、汇总统计、菜单7～9接入及内存检测 |
| 张鹏通 | zhangpengtong | 负责文件模块文档、样例与边界夹具、文件读写 C 单元测试、CI 接入、开发日志、报告素材与讲解提纲；`file_io` 代码实现与最终整合由 A 完成 |
| 赵子煜 | zhao371326 | `crud_ui`：全部显示、查询、增加、确认删除、修改、严格输入校验、单元/端到端测试与开发记录 |

修改版说明未强制AI说明附录，不再以“AI使用说明”作为交付项；项目坚持记录真实作者、真实提交和可核验测试，不把自动生成内容伪造成个人经历。

## 文件读写模块（最终整合补齐）

`include/file_io.h`、`src/file_io.c` 提供动态读行、文件格式校验、加载原子替换、规范保存、状态信息和菜单1/10交互。Windows 下 UTF-8 路径转 UTF-16 后打开文件，支持中文及带空格路径；Linux/macOS 直接使用 UTF-8 路径。`tests/test_file_io_integration.py` 验证加载/显示/查询/增加/修改/删除/排序/统计/保存/重读的完整流程及取消、EOF、坏文件、长行、Unicode路径等，参考环境108项断言全部通过。

成员C（张鹏通）补充了 `docs/数据文件格式.md`、`data/fixtures/` 的20个夹具和 `tests/test_file_io.c` 的函数级单元测试，覆盖动态读行、加载失败原子性、保存/重读、菜单路径的引号/取消/EOF以及 UTF-8 中文/空格路径；`.gitattributes` 固定样例 LF 和夹具字节。文件读写代码实现由 A 完成，C 的文档与测试不改变这一归属。

## 自动化回归

完整程序编译后，可运行：

```powershell
python tests/test_member_b_integration.py build\vocab_analysis.exe
python tests/test_crud_integration.py build\vocab_analysis.exe
python tests/test_file_io_integration.py build\vocab_analysis.exe
```

文件读写 C 单元测试（在仓库根目录执行，测试读取 `data/fixtures/` 和 `data/sample_text.txt` 的相对路径）：

```powershell
gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude tests/test_file_io.c src/file_io.c src/list.c src/text_analysis.c -o build/test_file_io.exe
.\build\test_file_io.exe
```

GitHub Actions 工作流 `.github/workflows/member-b-tests.yml` 同时运行成员B/D的C单元测试、成员C的文件读写C单元测试、三套Python端到端回归以及 ASan/UBSan 联合回归。测试脚本与临时夹具不是最终提交给老师的全部测试证据，各成员仍应填写自己的真实运行记录。

## 成员B模块：文本分析与统计排序

成员B（张子宸，zzc063）负责以下文件：

| 文件 | 作用 |
|---|---|
| `include/text_analysis.h`、`src/text_analysis.c` | ASCII 大小写与单词统计、大小写互换、指标重算、菜单9任意行分析 |
| `include/stats.h`、`src/stats.c` | 汇总统计、四种字段的稳定插入排序、菜单7排序交互、菜单8汇总输出 |
| `tests/test_text_analysis.c` | 文本规则、边界输入、任意行分析和长行测试 |
| `tests/test_stats.c` | 汇总、排序稳定性、非法输入和交互测试 |
| `tests/test_member_b_integration.py` | 通过完整控制台程序联调新增、显示、排序、汇总、删除、真实样例文件加载、修改重算、保存重读和EOF处理 |
| `docs/design-member-b-text-stats.md` | 模块接口、算法和边界设计 |
| `deliverables/member-b/` | 成员B个人提交材料：可编辑报告送审稿Word/PDF、函数调用图、个人讲解提纲PPT、逐页讲稿、贡献与提交证据清单 |

统计只认 ASCII 英文字母，连续的 ASCII 字母串算一个单词，大小写转换采用互换。排序只调整单链表的 `next` 指针，关键字相等时保持原相对顺序。

### 单独编译并运行成员B测试

在仓库根目录执行（下面的 `gcc` 可替换为本机 MinGW 的完整路径）：

```powershell
mkdir build -Force | Out-Null
gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude tests/test_text_analysis.c src/text_analysis.c -o build/test_text_analysis.exe
.\build\test_text_analysis.exe
gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude tests/test_stats.c src/stats.c src/text_analysis.c src/list.c -o build/test_stats.exe
.\build\test_stats.exe
python tests/test_member_b_integration.py build\vocab_analysis.exe
```

Dev-C++ 工程已加入 `src/text_analysis.c`、`src/stats.c`、`src/crud_ui.c`、`src/file_io.c` 等全部六个 `.c` 源文件，菜单 1～10 已全部接入。上面的界面集成测试需先按“编译运行”一节的命令生成 `build\vocab_analysis.exe`。

## 成员D模块：查询与 CRUD 交互

成员D（赵子煜，zhao371326）负责以下文件：

| 文件 | 作用 |
|---|---|
| `include/crud_ui.h`、`src/crud_ui.c` | 记录统一展示、全部显示、按编号查询、新增、确认删除、修改原文、输入校验与错误提示 |
| `tests/test_crud_show_all.c` | 空表、记录顺序、字段显示与特殊字符展示测试 |
| `tests/test_crud_query.c` | 按编号查询、非法/超长编号、取消、未找到及只读性测试 |
| `tests/test_crud_add.c` | 自动编号、空文本、中英文标点、超长行、ID耗尽与失败回滚测试 |
| `tests/test_crud_delete.c` | 确认/拒绝/取消、非法回答、首中尾删空及EOF保护测试 |
| `tests/test_crud_modify.c` | 修改原文、指标重算、空文本、CRLF、超长文本、原数据保护测试 |
| `tests/test_crud_integration.py` | 通过真实菜单对选项2～6进行端到端会话回归，并核对修改后的汇总统计 |
| `docs/test-cases-member-d-crud.md` | 成员D功能测试用例表与实际执行结果 |
| `docs/dev-log-member-d.md` | 成员D设计选择、失败尝试、修改原因与验证记录 |

成员D的交互输入严格解析正整数编号，拒绝负数、混合字符、溢出和超长行；输入 `0` 可取消查询、删除或修改的编号选择。新增与修改都调用成员B的 `record_recompute` 重算大写字母数、小写字母数和单词数，核心链表始终使用小组自行实现的单链表。

### 单独运行成员D测试

在仓库根目录、已按上面的“编译运行”生成 `build\vocab_analysis.exe` 后执行：

```powershell
$tests = 'test_crud_show_all','test_crud_query','test_crud_add','test_crud_delete','test_crud_modify'
foreach ($name in $tests) {
    gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude `
      "tests\$name.c" src\crud_ui.c src\list.c src\text_analysis.c -o "build\$name.exe"
    if ($LASTEXITCODE -ne 0) { break }
    .\build\$name.exe
    if ($LASTEXITCODE -ne 0) { break }
}
python tests\test_crud_integration.py build\vocab_analysis.exe
```

# vocab-analysis-system

C语言程序设计（强）课程设计项目仓库。

当前进度：成员 B（文本分析、统计排序）与成员 D（查询及增删改交互）的模块已实现并集成；文件加载与保存（菜单 1、10）仍待集成。

后续由小组成员补充并维护：题目与自选场景、功能范围、数据文件格式、编译运行方法、成员分工、样例数据说明。

## 成员B模块：文本分析与统计排序

成员B（张子宸，zzc063）负责以下文件：

| 文件 | 作用 |
|---|---|
| `include/text_analysis.h`、`src/text_analysis.c` | ASCII 大小写与单词统计、大小写互换、指标重算、菜单9任意行分析 |
| `include/stats.h`、`src/stats.c` | 汇总统计、四种字段的稳定插入排序、菜单7排序交互、菜单8汇总输出 |
| `tests/test_text_analysis.c` | 文本规则、边界输入、任意行分析和长行测试 |
| `tests/test_stats.c` | 汇总、排序稳定性、非法输入和交互测试 |
| `tests/test_member_b_integration.py` | 通过完整控制台程序联调新增、显示、排序、汇总、删除和EOF处理 |
| `docs/design-member-b-text-stats.md` | 模块接口、算法和边界设计 |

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

Dev-C++ 工程已加入 `src/text_analysis.c`、`src/stats.c` 和 `src/crud_ui.c`，并已接入菜单 2～9：显示、查询、新增、删除、修改、排序、汇总统计、任意行分析。文件加载保存（菜单 1、10）仍待集成。上面的界面集成测试需先按“五个 `.c` 源文件”编译生成 `build\vocab_analysis.exe`。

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

在仓库根目录、已按上面的五个 `.c` 源文件生成 `build\vocab_analysis.exe` 后执行：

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

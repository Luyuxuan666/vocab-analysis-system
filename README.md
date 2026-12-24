# vocab-analysis-system

C语言程序设计（强）课程设计项目仓库。

当前进度：M1 设计阶段启动。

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

Dev-C++ 工程已加入 `src/text_analysis.c` 和 `src/stats.c`，并已把菜单7、8、9接入主程序。2026-12-24 已基于组员D的菜单4新增、菜单5删除实现完成端到端会话测试；文件加载保存（菜单1、10）和修改（菜单6）仍由对应成员继续实现和集成。上面的界面集成测试需先按“五个 `.c` 源文件”编译生成 `build\vocab_analysis.exe`。

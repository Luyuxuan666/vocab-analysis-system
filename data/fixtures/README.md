# data/fixtures 测试夹具说明

本目录是数据文件格式的边界和异常夹具，对应 `docs/数据文件格式.md` 第 8 节。文件按**原始字节**生成，`<TAB>`（0x09）、`<LF>`（0x0A）、`<CR>`（0x0D）、`<NUL>`（0x00）都是可见标记，实际文件中是对应字节。

## 1. 夹具清单

| 编号 | 文件 | 构造 | 预期结果 |
|---:|---|---|---|
| F01 | `valid_basic.txt` | 3 条正常记录，含额外 TAB | 加载 3 条；正文和 TAB 保留 |
| F02 | `valid_crlf_no_final_lf.txt` | 两条 CRLF，最后一行无 LF | 加载 2 条；正文不残留行尾 CR |
| F03 | `valid_empty_text.txt` | `3<TAB><LF>` | 编号 3；空正文；指标 0 |
| F04 | `valid_extra_tabs.txt` | `8<TAB>a<TAB>b<TAB>c<LF>` | 正文为 `a<TAB>b<TAB>c` |
| F05 | `valid_leading_zero.txt` | `0007<TAB>x<LF>` | 编号 7；保存为 `7<TAB>x<LF>` |
| F06 | `valid_max_id.txt` | `2147483647<TAB>x<LF>` | 可加载；之后新增应提示编号耗尽 |
| F07 | `valid_long_line.txt` | 正文 5000 个 a、一个空格、5000 个 z | 加载成功；大写 5000、小写 5000、单词 2 |
| F08 | `valid_empty_file.txt` | 0 字节 | 加载 0 条；替换为空链表 |
| F09 | `invalid_blank_line.txt` | 第 2 行为空物理行 | 格式错误；行号 2 |
| F10 | `invalid_missing_tab.txt` | `1 hello<LF>` | 格式错误；行号 1 |
| F11 | `invalid_id_zero.txt` | `0<TAB>x<LF>` | 格式错误；行号 1 |
| F12 | `invalid_id_negative.txt` | `-3<TAB>x<LF>` | 格式错误；行号 1 |
| F13 | `invalid_id_text.txt` | `12x<TAB>x<LF>` | 格式错误；行号 1 |
| F14 | `invalid_id_overflow.txt` | `2147483648<TAB>x<LF>` | 格式错误；行号 1 |
| F15 | `invalid_duplicate.txt` | 第 1、2 行编号都是 1（第 2 行写成 0001） | 重复编号；行号 2 |
| F16 | `invalid_embedded_nul.bin` | 二进制：`1<TAB>abc<NUL>def<LF>` | 格式错误；行号 1 |
| F17 | `invalid_leading_space.txt` | ` 1<TAB>x<LF>` | 格式错误；行号 1 |
| F18 | `invalid_cr_only_line.txt` | `<CR><LF>` | 去掉 CR 后为空行；格式错误；行号 1 |
| F19 | `valid_trailing_spaces.txt` | `1<TAB>abc   <LF>` | 正文尾部三个空格保留 |
| F20 | `valid_cr_in_text.txt` | `1<TAB>a<CR>b<LF>` | 正文中间 CR 保留 |

## 2. 怎么用

1. **正常加载**：菜单 1 输入 `data/sample_text.txt`，应加载 7 条；小规模测试用 F01，应加载 3 条。
2. **失败原子性**：先加载正常文件（或加载后新增一条），再加载任意 `invalid_*` 文件。报错后应仍能显示旧数据，未保存状态不应被清掉。
3. **保存与重读**：加载 F01 或样例，菜单 10 保存到临时文件；重新启动后加载保存文件，记录数、顺序、正文和指标应一致。
4. **CRLF 与末行无换行**：加载 F02，应得到 2 条，正文 `Hello`、`World`，没有行尾 `\r`。
5. **空文件**：加载 F08，应成功加载 0 条并清空内存链表（按当前约定；如果小组改为错误处理，需同步改文档和测试）。
6. **嵌入 NUL**：F16 是二进制文件，不要用普通文本编辑器保存；用十六进制查看器确认字节为 `31 09 61 62 63 00 64 65 66 0A`。
7. **长行**：F07 的一行约 10 KB，用于验证动态扩容；需要 100 KB 行时，可在测试脚本里用相同方式生成，不要把超大文件提交到仓库。
8. **中文/空格路径**：把 F01 复制到一个带中文和空格的目录（例如 `中文 测试目录/输入 数据.txt`），通过菜单加载和保存，确认路径处理正常。
9. **重复编号与错误行号**：F15 的第 2 行与第 1 行编号相同（前导零不影响查重），应报告第 2 行。

## 3. 重新生成

所有夹具由 `make_fixtures.py` 按原始字节生成。在项目根目录执行：

```text
python data/fixtures/make_fixtures.py
```

需要 Python 3；脚本只使用标准库。生成后可用十六进制查看器核对 CR、LF、TAB、NUL。不要手工用文本编辑器修改二进制夹具，以免换行或编码被改变。

## 4. 注意

- 夹具是测试数据，不是程序运行时的默认数据；程序默认样例是 `data/sample_text.txt`。
- 加载失败的夹具都应保持旧链表不变；如果实际运行中旧数据丢失，应作为缺陷记录并修复。
- 如果小组调整了数据格式约定（例如支持 BOM、空文件改为错误），必须同步更新本目录、`docs/数据文件格式.md` 和测试用例。

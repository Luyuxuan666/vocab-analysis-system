# 成员C个人讲解视频提纲（3～5分钟）

| 项目 | 内容 |
|---|---|
| 成员 | 张鹏通（zhangpengtong） |
| 视频主题 | 数据文件格式、文件读写测试与真实问题 |
| 分支 | `feature/file-io` |
| 说明 | 本文件是讲解提纲，不是课程最终提交的视频；录屏时用本人声音，内容必须与仓库代码、提交记录、测试结果一致。 |

## 0. 开场（约20秒）

- 自我介绍：成员C，负责数据文件格式、样例/边界夹具、文件读写测试和文档。
- 先说明归属：`include/file_io.h`、`src/file_io.c` 的实现由成员A在 `ae8f450` 完成；C 的提交是数据格式、夹具、测试、CI 接入和文档，不把 A 的代码讲成自己的实现。

## 1. 数据格式与夹具（约50秒）

- 数据格式：`正整数编号<TAB>正文<LF>`；编号唯一，正文可空，读取兼容 CRLF 和末行无换行，保存统一 LF。
- 边界规则：空物理行、缺 TAB、编号 0/负数/字母/溢出、重复编号、嵌入 NUL 均拒绝并报告行号；空文件按 0 条记录加载；默认不支持 BOM。
- 展示 `docs/数据文件格式.md` 和 `data/fixtures/README.md`，介绍 `tests/test_file_io.c` 使用的 20 个夹具，特别是空正文、长行、CRLF 和嵌入 NUL 夹具。
- 提及 `.gitattributes`：样例固定 `eol=lf`，夹具 `-text`，避免 Windows 换行转换改变边界字节。

## 2. 读行、加载与保存的边界（约60秒）

- `file_read_line`：动态扩容，区分正常 EOF、分配失败、流错误；返回行长，嵌入 NUL 不能只靠 `strlen`；空行返回长度0。
- `file_load_records`：临时链表、格式校验、查重、`record_recompute`、全部成功后替换旧链表；失败保留旧数据并报告行号。
- `file_save_records`：按当前顺序写 `编号<TAB>正文<LF>`，检查写入/`fflush`/`fclose`；空表写 0 字节文件；保存不是原子替换。
- 明确这些功能的实现属于 A；C 的单元测试验证了它们的行为。

## 3. C 的测试与 CI（约50秒）

- 展示 `tests/test_file_io.c`，说明测试不经过菜单，直接调用 API 检查返回值、行号、链表内容和内存释放。
- 覆盖：长度 127/128/129 扩容边界、空行/EOF、嵌入 NUL、CRLF/末行无换行、坏文件行号、重复编号、缺失文件、加载失败原子性、保存重读、空表、命令路径引号/取消/EOF、UTF-8 中文与空格路径。
- 本地命令与输出：

```text
gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude tests/test_file_io.c src/file_io.c src/list.c src/text_analysis.c -o build/test_file_io.exe
.\build\test_file_io.exe
All file I/O read/load/save tests passed.
```

- GitHub Actions 的普通 GCC 与 ASan/UBSan 任务都会运行该测试；可展示第2、3、5次提交对应的绿色运行记录。

## 4. 两个真实问题（约60秒）

### 4.1 F07 长行夹具的预期指标写错

- 现象：`valid_long_line: ID 1 metrics` 失败。
- 检查：夹具正文是 5000 个小写 `a`、一个空格、5000 个小写 `z`，没有大写；正确指标是大写0、小写10000、单词2。
- 修改：文档、夹具 README 和测试预期统一改为 0/10000/2；不是改产品代码迎合错误断言。

### 4.2 两个 CRLF 夹具被 Git 自动换行成 LF

- 现象：`git ls-files --eol` 显示索引为 LF，仓库对象里没有 CRLF，CRLF/纯 CR 夹具在 CI 上没有覆盖真实字节。
- 根因：Windows `core.autocrlf=true`，仓库缺少夹具的属性声明。
- 修改：新增 `.gitattributes`（样例 `eol=lf`、夹具 `-text`），重新暂存两个夹具；验证仓库对象为16字节/2字节且各含一个 CRLF。
- 强调：这两项都是 C 在测试中实际发现并修复的，未虚构经历。

## 5. 总结与未完成事项（约30秒）

- 已完成：数据格式文档、20个夹具、读行/加载/保存/命令/UTF-8路径测试、CI 接入、开发日志与报告素材。
- 归属：`file_io` 代码由 A 实现；C 的贡献是文档、夹具、测试和验证，报告、提交和视频应保持一致。
- 未完成/限制：不支持 BOM；保存不保证原子替换；OOM/磁盘写满/`fclose` 失败未逐一实测；完整菜单与 Unicode 路径黑盒回归由 A 的 Python 集成测试覆盖。

## 6. 录屏前检查

- 打开 `docs/数据文件格式.md`、`tests/test_file_io.c`、`data/fixtures/README.md` 和提交历史。
- 准备展示 `git log --oneline` 中 C 的提交：`92bc765`、`2b786db`、`d83202b`、`3bef7f1`、`e1c756c`，以及包含本提纲的提交。
- 确认视频中不把 `include/file_io.h`/`src/file_io.c` 的实现说成自己手写，不展示或泄露任何账号、令牌、密码或他人隐私。
- 视频时长控制在 3～5 分钟；画面和语音应能对应到实际代码、运行输出和提交记录。

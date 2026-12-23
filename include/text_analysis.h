#ifndef TEXT_ANALYSIS_H
#define TEXT_ANALYSIS_H

#include <stdio.h>

#include "record.h"

/* 一条文本记录的三个分析指标。 */
typedef struct TextMetrics {
    int upper_count;
    int lower_count;
    int word_count;
} TextMetrics;

/* 菜单9（任意行分析）的返回状态。0 表示输入结束，正数表示完成，负数表示错误。 */
typedef enum TextAnalysisStatus {
    TEXT_ANALYSIS_STATUS_INPUT_CLOSED = 0,
    TEXT_ANALYSIS_STATUS_OK = 1,
    TEXT_ANALYSIS_STATUS_INVALID_ARGUMENT = -1,
    TEXT_ANALYSIS_STATUS_OUT_OF_MEMORY = -2,
    TEXT_ANALYSIS_STATUS_READ_ERROR = -3
} TextAnalysisStatus;

/*
 * 按 M1 约定分析一行文本：
 *   - 仅 ASCII A-Z、a-z 分别计入大写、小写字母；
 *   - 连续的一段 ASCII 英文字母算一个单词，其余字节均作分隔。
 * text 为 NULL 时三个指标均为 0。
 */
TextMetrics text_analyze(const char *text);

/* 以下三个函数返回 text_analyze 的对应指标。 */
int text_count_upper(const char *text);
int text_count_lower(const char *text);
int text_count_words(const char *text);

/*
 * 返回一份新分配的字符串：仅互换 ASCII 字母的大小写，其他字节原样复制。
 * 原字符串不被修改；调用者负责 free。text 为 NULL 或分配失败返回 NULL。
 */
char *text_swap_case_copy(const char *text);

/* 重新分析 record->text 并同步更新结点中的三个指标；record 为 NULL 时忽略。 */
void record_recompute(Record *record);

/*
 * 菜单9：从 in 读取任意长度的一行，向 out 输大小写字母数、单词数和互换结果。
 * 输入流在读取前已经结束返回 INPUT_CLOSED；参数不合法返回 INVALID_ARGUMENT；
 * 分配失败返回 OUT_OF_MEMORY；流错误返回 READ_ERROR；分析完成返回 OK。
 * 即使行很长也不截断；in/out 由调用者打开和关闭。
 */
TextAnalysisStatus text_analysis_command(FILE *in, FILE *out);

#endif

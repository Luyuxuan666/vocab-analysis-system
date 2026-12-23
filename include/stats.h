#ifndef STATS_H
#define STATS_H

#include <stdio.h>

#include "record.h"

/* 排序关键字；编号不是字符串，按整数数值比较。 */
typedef enum StatsSortField {
    STATS_SORT_BY_ID = 1,
    STATS_SORT_BY_WORDS = 2,
    STATS_SORT_BY_UPPER = 3,
    STATS_SORT_BY_LOWER = 4
} StatsSortField;

/* 当前链表的汇总结果；空表时所有字段均为 0。 */
typedef struct SummaryStats {
    int record_count;
    long long total_upper;
    long long total_lower;
    long long total_letters;
    long long total_words;
    double average_words;
    int max_words;
    int max_words_id;
} SummaryStats;

/* 排序交互的返回状态。 */
typedef enum StatsCommandStatus {
    STATS_COMMAND_STATUS_INPUT_CLOSED = 0,
    STATS_COMMAND_STATUS_OK = 1,
    STATS_COMMAND_STATUS_CANCELLED = 2,
    STATS_COMMAND_STATUS_INVALID_ARGUMENT = -1
} StatsCommandStatus;

/*
 * 遍历单链表求汇总：记录数、大写/小写/总字母数、单词数、平均每记录词数、
 * 最多词记录的编号与词数。最多词并列时取遍历中最先遇到者。
 * summary 为 NULL 时不做任何事；head 为 NULL 时输出全零汇总。
 */
void stats_compute(const Record *head, SummaryStats *summary);

/*
 * 对单链表做稳定插入排序，只修改 next 指针，不交换数据、不分配新结点。
 * field 为合法字段且 ascending 非 0 表示升序；合法调用返回 1。
 * field 非法或 head 为 NULL 时返回 0 且不改变链表。
 * 空表或单结点天然有序，返回 1。
 */
int stats_sort_records(Record **head, StatsSortField field, int ascending);

/*
 * 菜单7：通过 in/out 交互选择字段和升/降序，成功后重排 *head。
 * 真正完成排序返回 OK；取消、空表或非法字段/方向返回 CANCELLED 且不改变链表；
 * 在提示处遇到输入结束返回 INPUT_CLOSED；参数为空返回 INVALID_ARGUMENT。
 */
StatsCommandStatus stats_command_sort(Record **head, FILE *in, FILE *out);

/*
 * 菜单8：向 out 输出汇总。成功输出返回 1，空表给出提示并返回 0，out 为 NULL 返回 -1。
 */
int stats_command_summary(const Record *head, FILE *out);

#endif

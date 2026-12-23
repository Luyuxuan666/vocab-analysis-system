/*
 * 旧版 MinGW 运行库默认可能不支持 printf 的 %lld，打开其 ISO C99 格式化实现。
 * 其他编译器会忽略这个宏。
 */
#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
#define __USE_MINGW_ANSI_STDIO 1
#endif

#include "stats.h"

#include <ctype.h>
#include <string.h>

#define STATS_OPTION_BUFFER_SIZE 128u

typedef enum OptionReadStatus {
    OPTION_READ_OK = 1,
    OPTION_READ_EOF = 0,
    OPTION_READ_TOO_LONG = -1,
    OPTION_READ_ERROR = -2
} OptionReadStatus;

static int is_valid_sort_field(StatsSortField field)
{
    return field >= STATS_SORT_BY_ID && field <= STATS_SORT_BY_LOWER;
}

void stats_compute(const Record *head, SummaryStats *summary)
{
    const Record *current;

    if (summary == NULL) {
        return;
    }

    summary->record_count = 0;
    summary->total_upper = 0;
    summary->total_lower = 0;
    summary->total_letters = 0;
    summary->total_words = 0;
    summary->average_words = 0.0;
    summary->max_words = 0;
    summary->max_words_id = 0;

    current = head;
    while (current != NULL) {
        if (summary->record_count == 0
            || current->word_count > summary->max_words) {
            summary->max_words = current->word_count;
            summary->max_words_id = current->id;
        }
        ++summary->record_count;
        summary->total_upper += current->upper_count;
        summary->total_lower += current->lower_count;
        summary->total_letters += (long long)current->upper_count
                                  + (long long)current->lower_count;
        summary->total_words += current->word_count;
        current = current->next;
    }

    if (summary->record_count > 0) {
        summary->average_words = (double)summary->total_words
                                 / (double)summary->record_count;
    }
}

static long long sort_value(const Record *record, StatsSortField field)
{
    switch (field) {
        case STATS_SORT_BY_WORDS:
            return (long long)record->word_count;
        case STATS_SORT_BY_UPPER:
            return (long long)record->upper_count;
        case STATS_SORT_BY_LOWER:
            return (long long)record->lower_count;
        case STATS_SORT_BY_ID:
        default:
            return (long long)record->id;
    }
}

/* 负数表示 left 排在 right 前，零表示相等，正数表示应排在后面。 */
static int compare_records(const Record *left, const Record *right,
                           StatsSortField field, int ascending)
{
    long long left_value = sort_value(left, field);
    long long right_value = sort_value(right, field);
    int order = (left_value > right_value) - (left_value < right_value);

    return ascending ? order : -order;
}

int stats_sort_records(Record **head, StatsSortField field, int ascending)
{
    Record *remaining;
    Record *ordered = NULL;

    if (head == NULL || !is_valid_sort_field(field)) {
        return 0;
    }
    if (*head == NULL || (*head)->next == NULL) {
        return 1;
    }

    /*
     * 依次从原表摘下一个结点，按关键字插入已排好序的链表。
     * 遇到相等关键字时继续向后走，新结点排在已有相等结点之后，所以稳定。
     */
    remaining = *head;
    while (remaining != NULL) {
        Record *following = remaining->next;
        Record *cursor;

        if (ordered == NULL
            || compare_records(remaining, ordered, field, ascending) < 0) {
            remaining->next = ordered;
            ordered = remaining;
        } else {
            cursor = ordered;
            while (cursor->next != NULL
                   && compare_records(remaining, cursor->next, field,
                                      ascending) >= 0) {
                cursor = cursor->next;
            }
            remaining->next = cursor->next;
            cursor->next = remaining;
        }
        remaining = following;
    }
    *head = ordered;
    return 1;
}

static OptionReadStatus read_option_line(FILE *in, char *buffer,
                                          size_t capacity)
{
    char *newline;
    size_t length;

    if (fgets(buffer, (int)capacity, in) == NULL) {
        return ferror(in) ? OPTION_READ_ERROR : OPTION_READ_EOF;
    }

    newline = strchr(buffer, '\n');
    if (newline != NULL) {
        *newline = '\0';
        if (newline > buffer && newline[-1] == '\r') {
            newline[-1] = '\0';
        }
        return OPTION_READ_OK;
    }

    if (feof(in)) {
        length = strlen(buffer);
        if (length > 0 && buffer[length - 1] == '\r') {
            buffer[length - 1] = '\0';
        }
        return OPTION_READ_OK;
    }

    /* 丢弃本次超长行的剩余部分，避免把尾部当成下一次选择。 */
    {
        int ch;

        while ((ch = fgetc(in)) != '\n' && ch != EOF) {
        }
    }
    return ferror(in) ? OPTION_READ_ERROR : OPTION_READ_TOO_LONG;
}

static void trim_option(char *text)
{
    char *start = text;
    size_t length;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }
    if (start != text) {
        memmove(text, start, strlen(start) + 1);
    }
    length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
}

StatsCommandStatus stats_command_sort(Record **head, FILE *in, FILE *out)
{
    char option[STATS_OPTION_BUFFER_SIZE];
    OptionReadStatus read_status;
    StatsSortField field;
    int ascending;

    if (head == NULL || in == NULL || out == NULL) {
        return STATS_COMMAND_STATUS_INVALID_ARGUMENT;
    }
    if (*head == NULL) {
        fprintf(out, "No records to sort.\n");
        return STATS_COMMAND_STATUS_CANCELLED;
    }

    fprintf(out, "\n--- Sort records ---\n");
    fprintf(out, "  1. Record ID\n");
    fprintf(out, "  2. Word count\n");
    fprintf(out, "  3. Uppercase letter count\n");
    fprintf(out, "  4. Lowercase letter count\n");
    fprintf(out, "  0. Cancel\n");
    fprintf(out, "Choose a field: ");
    fflush(out);

    read_status = read_option_line(in, option, sizeof(option));
    if (read_status == OPTION_READ_EOF || read_status == OPTION_READ_ERROR) {
        fprintf(out, "\nInput closed; sort cancelled.\n");
        return STATS_COMMAND_STATUS_INPUT_CLOSED;
    }
    if (read_status == OPTION_READ_TOO_LONG) {
        fprintf(out, "Invalid sort field. Sort cancelled.\n");
        return STATS_COMMAND_STATUS_CANCELLED;
    }

    trim_option(option);
    if (strcmp(option, "0") == 0) {
        fprintf(out, "Sort cancelled.\n");
        return STATS_COMMAND_STATUS_CANCELLED;
    } else if (strcmp(option, "1") == 0) {
        field = STATS_SORT_BY_ID;
    } else if (strcmp(option, "2") == 0) {
        field = STATS_SORT_BY_WORDS;
    } else if (strcmp(option, "3") == 0) {
        field = STATS_SORT_BY_UPPER;
    } else if (strcmp(option, "4") == 0) {
        field = STATS_SORT_BY_LOWER;
    } else {
        fprintf(out, "Invalid sort field. Sort cancelled.\n");
        return STATS_COMMAND_STATUS_CANCELLED;
    }

    fprintf(out, "Order - Ascending (A) or Descending (D) [A]: ");
    fflush(out);
    read_status = read_option_line(in, option, sizeof(option));
    if (read_status == OPTION_READ_EOF || read_status == OPTION_READ_ERROR) {
        fprintf(out, "\nInput closed; sort cancelled.\n");
        return STATS_COMMAND_STATUS_INPUT_CLOSED;
    }
    if (read_status == OPTION_READ_TOO_LONG) {
        fprintf(out, "Invalid sort order. Sort cancelled.\n");
        return STATS_COMMAND_STATUS_CANCELLED;
    }

    trim_option(option);
    if (option[0] == '\0') {
        ascending = 1;
    } else if (strcmp(option, "A") == 0 || strcmp(option, "a") == 0) {
        ascending = 1;
    } else if (strcmp(option, "D") == 0 || strcmp(option, "d") == 0) {
        ascending = 0;
    } else {
        fprintf(out, "Invalid sort order. Sort cancelled.\n");
        return STATS_COMMAND_STATUS_CANCELLED;
    }

    if (!stats_sort_records(head, field, ascending)) {
        fprintf(out, "Could not sort the records.\n");
        return STATS_COMMAND_STATUS_INVALID_ARGUMENT;
    }
    fprintf(out, "Records sorted successfully.\n");
    return STATS_COMMAND_STATUS_OK;
}

int stats_command_summary(const Record *head, FILE *out)
{
    SummaryStats summary;

    if (out == NULL) {
        return -1;
    }
    if (head == NULL) {
        fprintf(out, "\nNo records. Statistics unavailable.\n");
        return 0;
    }

    stats_compute(head, &summary);
    fprintf(out, "\n--- Statistics Summary ---\n");
    fprintf(out, "Records: %d\n", summary.record_count);
    fprintf(out, "Total uppercase letters: %lld\n", summary.total_upper);
    fprintf(out, "Total lowercase letters: %lld\n", summary.total_lower);
    fprintf(out, "Total letters: %lld\n", summary.total_letters);
    fprintf(out, "Total words: %lld\n", summary.total_words);
    fprintf(out, "Average words per record: %.2f\n", summary.average_words);
    fprintf(out, "Record with the most words: #%d (%d words)\n",
            summary.max_words_id, summary.max_words);
    return 1;
}

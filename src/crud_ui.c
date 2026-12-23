#include "crud_ui.h"

#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

#include "list.h"

#define CRUD_INPUT_BUFFER_SIZE 128

typedef enum IdParseResult {
    ID_PARSE_INVALID = -1,
    ID_PARSE_CANCELLED = 0,
    ID_PARSE_OK = 1
} IdParseResult;

/* 读取一行正整数编号；0 表示取消，非法格式返回 INVALID。 */
static IdParseResult parse_record_id(const char *line, int *id)
{
    const char *cursor = line;
    int value = 0;

    while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    if (!isdigit((unsigned char)*cursor)) {
        return ID_PARSE_INVALID;
    }

    while (isdigit((unsigned char)*cursor)) {
        int digit = *cursor - '0';

        if (value > (INT_MAX - digit) / 10) {
            return ID_PARSE_INVALID;
        }
        value = value * 10 + digit;
        ++cursor;
    }

    while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    if (*cursor != '\0') {
        return ID_PARSE_INVALID;
    }
    if (value == 0) {
        return ID_PARSE_CANCELLED;
    }

    *id = value;
    return ID_PARSE_OK;
}

/*
 * 读取一行并严格解析记录编号。过长的一行会整行丢弃，
 * 以免把剩余字符误当作下一次输入；输入结束返回 INPUT_CLOSED。
 */
static CrudStatus read_record_id(FILE *in, FILE *out, const char *prompt, int *id)
{
    char buffer[CRUD_INPUT_BUFFER_SIZE];

    for (;;) {
        IdParseResult result;

        fputs(prompt, out);
        fflush(out);
        if (fgets(buffer, sizeof(buffer), in) == NULL) {
            fputc('\n', out);
            return CRUD_STATUS_INPUT_CLOSED;
        }

        if (strchr(buffer, '\n') == NULL) {
            int ch;

            while ((ch = fgetc(in)) != '\n' && ch != EOF) {
            }
            fprintf(out, "Invalid ID. Please enter a positive whole number, "
                         "or 0 to cancel.\n");
            continue;
        }

        result = parse_record_id(buffer, id);
        if (result == ID_PARSE_OK) {
            return CRUD_STATUS_OK;
        }
        if (result == ID_PARSE_CANCELLED) {
            fprintf(out, "Query cancelled.\n");
            return CRUD_STATUS_CANCELLED;
        }
        fprintf(out, "Invalid ID. Please enter a positive whole number, "
                     "or 0 to cancel.\n");
    }
}

void crud_print_record(FILE *out, const Record *record)
{
    if (out == NULL || record == NULL) {
        return;
    }

    fprintf(out, "  ID                 : %d\n", record->id);
    fprintf(out, "  Text               : %s\n",
            record->text != NULL ? record->text : "(null)");
    fprintf(out, "  Uppercase letters  : %d\n", record->upper_count);
    fprintf(out, "  Lowercase letters  : %d\n", record->lower_count);
    fprintf(out, "  Words              : %d\n", record->word_count);
}

int crud_show_all(const Record *head, FILE *out)
{
    const Record *current;
    int count = 0;

    if (out == NULL) {
        return -1;
    }

    if (head == NULL) {
        fprintf(out, "\nNo records found. The list is empty.\n");
        return 0;
    }

    fprintf(out, "\n---------------- Record List (total: %d) ----------------\n",
            list_count(head));
    for (current = head; current != NULL; current = current->next) {
        ++count;
        fprintf(out, "\nRecord %d:\n", count);
        crud_print_record(out, current);
    }
    fprintf(out, "----------------------------------------------------------\n");
    return count;
}

CrudStatus crud_query_by_id(const Record *head, FILE *in, FILE *out)
{
    CrudStatus input_status;
    Record *match;
    int id = 0;

    if (in == NULL || out == NULL) {
        return CRUD_STATUS_INVALID_ARGUMENT;
    }
    if (head == NULL) {
        fprintf(out, "\nNo records found. The list is empty.\n");
        return CRUD_STATUS_NOT_FOUND;
    }

    input_status = read_record_id(in, out,
                                  "Enter record ID (0 to cancel): ", &id);
    if (input_status != CRUD_STATUS_OK) {
        return input_status;
    }

    match = list_find_by_id((Record *)head, id);
    if (match == NULL) {
        fprintf(out, "No record found with ID %d.\n", id);
        return CRUD_STATUS_NOT_FOUND;
    }

    fprintf(out, "\nRecord found:\n");
    crud_print_record(out, match);
    return CRUD_STATUS_OK;
}

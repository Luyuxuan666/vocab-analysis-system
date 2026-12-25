#include "crud_ui.h"

#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"
#include "text_analysis.h"

#define CRUD_INPUT_BUFFER_SIZE 128
#define CRUD_INITIAL_TEXT_CAPACITY 128u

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
            return CRUD_STATUS_CANCELLED;
        }
        fprintf(out, "Invalid ID. Please enter a positive whole number, "
                     "or 0 to cancel.\n");
    }
}

/* 读取 y/Y 或 n/N 确认；非法回答重新询问，输入结束返回 INPUT_CLOSED。 */
static CrudStatus read_confirmation(FILE *in, FILE *out, const char *prompt)
{
    char buffer[CRUD_INPUT_BUFFER_SIZE];

    for (;;) {
        const char *cursor;
        char answer;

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
            fprintf(out, "Invalid confirmation. Please enter y or n.\n");
            continue;
        }

        cursor = buffer;
        while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        answer = *cursor;
        if (answer == '\0') {
            fprintf(out, "Invalid confirmation. Please enter y or n.\n");
            continue;
        }
        ++cursor;
        while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (*cursor != '\0' || (answer != 'y' && answer != 'Y' &&
                                answer != 'n' && answer != 'N')) {
            fprintf(out, "Invalid confirmation. Please enter y or n.\n");
            continue;
        }
        return (answer == 'y' || answer == 'Y') ? CRUD_STATUS_OK
                                                : CRUD_STATUS_CANCELLED;
    }
}

/* 读取一整行原文（不含换行符），不限制行长；调用者负责 free 结果。 */
static CrudStatus read_text_line(FILE *in, char **text)
{
    size_t capacity = CRUD_INITIAL_TEXT_CAPACITY;
    size_t used = 0;
    char *buffer;
    int ch;

    buffer = (char *)malloc(capacity);
    if (buffer == NULL) {
        return CRUD_STATUS_OUT_OF_MEMORY;
    }

    while ((ch = fgetc(in)) != EOF && ch != '\n') {
        if (used + 1 >= capacity) {
            char *grown;

            if (capacity > ((size_t)-1) / 2) {
                free(buffer);
                return CRUD_STATUS_OUT_OF_MEMORY;
            }
            grown = (char *)realloc(buffer, capacity * 2);
            if (grown == NULL) {
                free(buffer);
                return CRUD_STATUS_OUT_OF_MEMORY;
            }
            buffer = grown;
            capacity *= 2;
        }
        buffer[used++] = (char)ch;
    }

    if (ch == EOF && ferror(in)) {
        free(buffer);
        return CRUD_STATUS_IO_ERROR;
    }
    if (ch == EOF && used == 0) {
        free(buffer);
        return CRUD_STATUS_INPUT_CLOSED;
    }
    if (used > 0 && buffer[used - 1] == '\r') {
        --used;
    }
    buffer[used] = '\0';
    *text = buffer;
    return CRUD_STATUS_OK;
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
        if (input_status == CRUD_STATUS_CANCELLED) {
            fprintf(out, "Query cancelled.\n");
        }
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

CrudStatus crud_add_record(Record **head, FILE *in, FILE *out)
{
    CrudStatus status;
    Record *node;
    char *text = NULL;
    int id;

    if (head == NULL || in == NULL || out == NULL) {
        return CRUD_STATUS_INVALID_ARGUMENT;
    }

    id = list_next_id(*head);
    if (id < 0) {
        fprintf(out, "\nCannot add a record: the ID range is exhausted.\n");
        return CRUD_STATUS_ID_EXHAUSTED;
    }

    fprintf(out, "\n--- Add a text record ---\n");
    fprintf(out, "Assigned record ID: %d\n", id);
    fprintf(out, "Enter the text (empty line is allowed): ");
    fflush(out);

    status = read_text_line(in, &text);
    if (status == CRUD_STATUS_INPUT_CLOSED) {
        fputc('\n', out);
        return status;
    }
    if (status == CRUD_STATUS_OUT_OF_MEMORY) {
        fprintf(out, "\nOut of memory while reading the text.\n");
        return status;
    }
    if (status == CRUD_STATUS_IO_ERROR) {
        fprintf(out, "\nError while reading the text.\n");
        return status;
    }

    node = record_create(id, text);
    free(text);
    if (node == NULL) {
        fprintf(out, "\nOut of memory while creating the record.\n");
        return CRUD_STATUS_OUT_OF_MEMORY;
    }

    record_recompute(node);
    if (!list_append(head, node)) {
        record_destroy(node);
        fprintf(out, "\nFailed to append the record; no data was changed.\n");
        return CRUD_STATUS_INVALID_ARGUMENT;
    }

    fprintf(out, "Record added successfully.\n");
    crud_print_record(out, node);
    return CRUD_STATUS_OK;
}

CrudStatus crud_delete_by_id(Record **head, FILE *in, FILE *out)
{
    CrudStatus status;
    Record *match;
    int id = 0;

    if (head == NULL || in == NULL || out == NULL) {
        return CRUD_STATUS_INVALID_ARGUMENT;
    }
    if (*head == NULL) {
        fprintf(out, "\nNo records found. The list is empty.\n");
        return CRUD_STATUS_NOT_FOUND;
    }

    status = read_record_id(in, out,
                            "Enter record ID to delete (0 to cancel): ", &id);
    if (status == CRUD_STATUS_CANCELLED) {
        fprintf(out, "Delete cancelled. No changes were made.\n");
        return status;
    }
    if (status != CRUD_STATUS_OK) {
        return status;
    }

    match = list_find_by_id(*head, id);
    if (match == NULL) {
        fprintf(out, "No record found with ID %d.\n", id);
        return CRUD_STATUS_NOT_FOUND;
    }

    fprintf(out, "\nRecord to delete:\n");
    crud_print_record(out, match);
    status = read_confirmation(in, out, "Delete this record? (y/n): ");
    if (status == CRUD_STATUS_CANCELLED) {
        fprintf(out, "Delete cancelled. No changes were made.\n");
        return status;
    }
    if (status != CRUD_STATUS_OK) {
        return status;
    }

    if (!list_delete_by_id(head, id)) {
        fprintf(out, "\nDelete failed. The record could not be removed.\n");
        return CRUD_STATUS_NOT_FOUND;
    }

    fprintf(out, "Record with ID %d was deleted successfully.\n", id);
    fprintf(out, "Records remaining: %d.\n", list_count(*head));
    return CRUD_STATUS_OK;
}

CrudStatus crud_modify_record(Record *head, FILE *in, FILE *out)
{
    CrudStatus status;
    Record *match;
    char *text = NULL;
    int id = 0;

    if (in == NULL || out == NULL) {
        return CRUD_STATUS_INVALID_ARGUMENT;
    }
    if (head == NULL) {
        fprintf(out, "\nNo records found. The list is empty.\n");
        return CRUD_STATUS_NOT_FOUND;
    }

    status = read_record_id(in, out,
                            "Enter record ID to modify (0 to cancel): ", &id);
    if (status == CRUD_STATUS_CANCELLED) {
        fprintf(out, "Modify cancelled. No changes were made.\n");
        return status;
    }
    if (status != CRUD_STATUS_OK) {
        return status;
    }

    match = list_find_by_id(head, id);
    if (match == NULL) {
        fprintf(out, "No record found with ID %d.\n", id);
        return CRUD_STATUS_NOT_FOUND;
    }

    fprintf(out, "\nCurrent record:\n");
    crud_print_record(out, match);
    fprintf(out, "Enter the new text (empty line is allowed): ");
    fflush(out);

    status = read_text_line(in, &text);
    if (status == CRUD_STATUS_INPUT_CLOSED) {
        fputc('\n', out);
        return status;
    }
    if (status == CRUD_STATUS_OUT_OF_MEMORY) {
        fprintf(out, "\nOut of memory while reading the new text. "
                     "The original record was kept.\n");
        return status;
    }
    if (status == CRUD_STATUS_IO_ERROR) {
        fprintf(out, "\nError while reading the new text. "
                     "The original record was kept.\n");
        return status;
    }

    if (!record_set_text(match, text)) {
        free(text);
        fprintf(out, "\nFailed to replace the text. "
                     "The original record was kept.\n");
        return CRUD_STATUS_OUT_OF_MEMORY;
    }
    free(text);
    record_recompute(match);

    fprintf(out, "Record updated successfully.\n");
    crud_print_record(out, match);
    return CRUD_STATUS_OK;
}

#include "file_io.h"

#include "list.h"
#include "text_analysis.h"

#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define LINE_INITIAL_CAPACITY 128u

char *file_read_line(FILE *in, size_t *length, int *error)
{
    size_t capacity = LINE_INITIAL_CAPACITY;
    size_t used = 0;
    char *buffer;
    int ch;

    if (error != NULL) {
        *error = 0;
    }
    if (length != NULL) {
        *length = 0;
    }
    if (in == NULL) {
        if (error != NULL) {
            *error = 1;
        }
        return NULL;
    }

    buffer = (char *)malloc(capacity);
    if (buffer == NULL) {
        if (error != NULL) {
            *error = 1;
        }
        return NULL;
    }

    while ((ch = fgetc(in)) != EOF) {
        if (ch == '\n') {
            break;
        }
        if (used + 1 >= capacity) {
            size_t new_capacity;
            char *grown;

            if (capacity > ((size_t)-1) / 2) {
                free(buffer);
                if (error != NULL) {
                    *error = 1;
                }
                return NULL;
            }
            new_capacity = capacity * 2;
            grown = (char *)realloc(buffer, new_capacity);
            if (grown == NULL) {
                free(buffer);
                if (error != NULL) {
                    *error = 1;
                }
                return NULL;
            }
            buffer = grown;
            capacity = new_capacity;
        }
        buffer[used++] = (char)ch;
    }

    if (ch == EOF && ferror(in)) {
        free(buffer);
        return NULL;
    }
    if (ch == EOF && used == 0) {
        free(buffer);
        return NULL;
    }

    buffer[used] = '\0';
    if (length != NULL) {
        *length = used;
    }
    return buffer;
}

const char *file_status_message(FileIoStatus status)
{
    switch (status) {
        case FILE_IO_OK:
            return "success";
        case FILE_IO_CANCELLED:
            return "cancelled";
        case FILE_IO_INPUT_CLOSED:
            return "input closed";
        case FILE_IO_ERR_ARGUMENT:
            return "invalid function argument";
        case FILE_IO_ERR_OPEN:
            return "could not open the file";
        case FILE_IO_ERR_MEMORY:
            return "out of memory";
        case FILE_IO_ERR_FORMAT:
            return "invalid data format";
        case FILE_IO_ERR_DUPLICATE_ID:
            return "duplicate record ID";
        case FILE_IO_ERR_READ:
            return "error while reading the file";
        case FILE_IO_ERR_WRITE:
            return "error while writing the file";
        default:
            return "unknown error";
    }
}

#ifdef _WIN32
/*
 * Windows 窄字符 fopen 按系统 ANSI 代码页解释路径，无法打开 UTF-8 中文文件名。
 * 先转换为 UTF-16 再调用 _wfopen；其他平台直接 fopen。
 */
static FILE *open_data_file(const char *path, int for_reading)
{
    const wchar_t *mode = for_reading ? L"rb" : L"wb";
    int needed;
    wchar_t *wide_path;
    FILE *stream;

    needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                 path, -1, NULL, 0);
    if (needed <= 0) {
        return NULL;
    }
    wide_path = (wchar_t *)malloc((size_t)needed * sizeof(wchar_t));
    if (wide_path == NULL) {
        return NULL;
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                            path, -1, wide_path, needed) == 0) {
        free(wide_path);
        return NULL;
    }
    stream = _wfopen(wide_path, mode);
    free(wide_path);
    return stream;
}
#else
static FILE *open_data_file(const char *path, int for_reading)
{
    return fopen(path, for_reading ? "rb" : "wb");
}
#endif

/* 解析“正整数编号<TAB>正文”；成功返回1，并通过输出参数返回编号和正文起点。 */
static int parse_record_line(char *line, size_t length, int *out_id,
                             const char **out_text)
{
    size_t position = 0;
    unsigned long value = 0;

    if (length == 0 || memchr(line, '\0', length) != NULL) {
        return 0;
    }
    while (position < length && line[position] >= '0'
           && line[position] <= '9') {
        unsigned int digit = (unsigned int)(line[position] - '0');
        if (value > ((unsigned long)INT_MAX - digit) / 10ul) {
            return 0;
        }
        value = value * 10ul + digit;
        ++position;
    }
    if (position == 0 || value == 0ul || position >= length
        || line[position] != '\t') {
        return 0;
    }
    *out_id = (int)value;
    *out_text = line + position + 1;
    return 1;
}

FileIoStatus file_load_records(const char *path, Record **head,
                               int *loaded_count, int *error_line)
{
    FILE *input;
    Record *new_head = NULL;
    FileIoStatus status = FILE_IO_OK;
    int line_number = 0;
    int count = 0;

    if (loaded_count != NULL) {
        *loaded_count = 0;
    }
    if (error_line != NULL) {
        *error_line = 0;
    }
    if (path == NULL || head == NULL || path[0] == '\0') {
        return FILE_IO_ERR_ARGUMENT;
    }

    input = open_data_file(path, 1);
    if (input == NULL) {
        return FILE_IO_ERR_OPEN;
    }

    for (;;) {
        size_t length = 0;
        int allocation_failed = 0;
        char *line;
        int id = 0;
        const char *text = NULL;
        Record *node;

        line = file_read_line(input, &length, &allocation_failed);
        if (line == NULL) {
            if (allocation_failed) {
                status = FILE_IO_ERR_MEMORY;
            } else if (ferror(input)) {
                status = FILE_IO_ERR_READ;
            }
            break;
        }
        ++line_number;

        if (length > 0 && line[length - 1] == '\r') {
            --length;
            line[length] = '\0';
        }
        if (!parse_record_line(line, length, &id, &text)) {
            status = FILE_IO_ERR_FORMAT;
            if (error_line != NULL) {
                *error_line = line_number;
            }
            free(line);
            break;
        }
        if (list_find_by_id(new_head, id) != NULL) {
            status = FILE_IO_ERR_DUPLICATE_ID;
            if (error_line != NULL) {
                *error_line = line_number;
            }
            free(line);
            break;
        }
        node = record_create(id, text);
        if (node == NULL) {
            status = FILE_IO_ERR_MEMORY;
            free(line);
            break;
        }
        record_recompute(node);
        if (!list_append(&new_head, node)) {
            record_destroy(node);
            status = FILE_IO_ERR_MEMORY;
            free(line);
            break;
        }
        ++count;
        free(line);
    }

    if (fclose(input) != 0 && status == FILE_IO_OK) {
        status = FILE_IO_ERR_READ;
    }
    if (status == FILE_IO_OK) {
        list_free(head);
        *head = new_head;
        if (loaded_count != NULL) {
            *loaded_count = count;
        }
    } else {
        list_free(&new_head);
    }
    return status;
}

FileIoStatus file_save_records(const char *path, const Record *head,
                               int *saved_count)
{
    FILE *output;
    const Record *current;
    int failed = 0;
    int count = 0;

    if (saved_count != NULL) {
        *saved_count = 0;
    }
    if (path == NULL || path[0] == '\0') {
        return FILE_IO_ERR_ARGUMENT;
    }
    output = open_data_file(path, 0);
    if (output == NULL) {
        return FILE_IO_ERR_OPEN;
    }

    current = head;
    while (current != NULL && !failed) {
        size_t length = strlen(current->text);

        if (fprintf(output, "%d\t", current->id) < 0) {
            failed = 1;
        } else if (length > 0
                   && fwrite(current->text, 1, length, output) != length) {
            failed = 1;
        } else if (fputc('\n', output) == EOF) {
            failed = 1;
        } else {
            ++count;
        }
        current = current->next;
    }

    if (fflush(output) != 0) {
        failed = 1;
    }
    if (fclose(output) != 0) {
        failed = 1;
    }
    if (failed) {
        return FILE_IO_ERR_WRITE;
    }
    if (saved_count != NULL) {
        *saved_count = count;
    }
    return FILE_IO_OK;
}

/*
 * 读取交互输入的一行路径，去掉行末CR及成对首尾引号；空行表示取消。
 * 返回0表示读取失败或取消；out_path 非空时由调用者free。
 */
static int read_path_line(FILE *in, char **out_path, FileIoStatus *status)
{
    size_t length = 0;
    int allocation_failed = 0;
    char *line;
    char *start;
    size_t len;

    *out_path = NULL;
    line = file_read_line(in, &length, &allocation_failed);
    if (line == NULL) {
        *status = allocation_failed ? FILE_IO_ERR_MEMORY
                                    : FILE_IO_INPUT_CLOSED;
        return 0;
    }
    if (length > 0 && line[length - 1] == '\r') {
        line[--length] = '\0';
    }
    start = line;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }
    if (*start == '\0') {
        free(line);
        *status = FILE_IO_CANCELLED;
        return 0;
    }
    if (start != line) {
        memmove(line, start, strlen(start) + 1);
    }
    len = strlen(line);
    while (len > 0 && isspace((unsigned char)line[len - 1])) {
        line[--len] = '\0';
    }
    if (len >= 2 && ((line[0] == '"' && line[len - 1] == '"')
                     || (line[0] == '\'' && line[len - 1] == '\''))) {
        memmove(line, line + 1, len - 2);
        line[len - 2] = '\0';
    }
    *out_path = line;
    return 1;
}

FileIoStatus file_load_command(Record **head, FILE *in, FILE *out)
{
    char *path;
    FileIoStatus status;
    int loaded = 0;
    int error_line = 0;

    if (head == NULL || in == NULL || out == NULL) {
        return FILE_IO_ERR_ARGUMENT;
    }
    fprintf(out, "\n--- Load records from a file ---\n");
    fprintf(out, "Data format: positive_integer<TAB>text, one record per line.\n");
    fprintf(out, "Enter input file path (empty line cancels): ");
    fflush(out);

    if (!read_path_line(in, &path, &status)) {
        if (status == FILE_IO_CANCELLED) {
            fprintf(out, "Load cancelled.\n");
        } else if (status == FILE_IO_ERR_MEMORY) {
            fprintf(out, "Load failed: out of memory.\n");
        }
        return status;
    }

    status = file_load_records(path, head, &loaded, &error_line);
    if (status == FILE_IO_OK) {
        fprintf(out, "Loaded %d record(s) from \"%s\".\n", loaded, path);
    } else {
        fprintf(out, "Load failed: %s", file_status_message(status));
        if (error_line > 0) {
            fprintf(out, " at line %d", error_line);
            if (status == FILE_IO_ERR_FORMAT) {
                fprintf(out, " (expected: positive integer, a TAB, then text)");
            }
        }
        fprintf(out, ".\nExisting data was kept unchanged.\n");
    }
    free(path);
    return status;
}

FileIoStatus file_save_command(const Record *head, FILE *in, FILE *out)
{
    char *path;
    FileIoStatus status;
    int saved = 0;

    if (in == NULL || out == NULL) {
        return FILE_IO_ERR_ARGUMENT;
    }
    fprintf(out, "\n--- Save records to a file ---\n");
    fprintf(out, "Enter output file path (empty line cancels): ");
    fflush(out);

    if (!read_path_line(in, &path, &status)) {
        if (status == FILE_IO_CANCELLED) {
            fprintf(out, "Save cancelled.\n");
        } else if (status == FILE_IO_ERR_MEMORY) {
            fprintf(out, "Save failed: out of memory.\n");
        }
        return status;
    }

    status = file_save_records(path, head, &saved);
    if (status == FILE_IO_OK) {
        fprintf(out, "Saved %d record(s) to \"%s\".\n", saved, path);
    } else {
        fprintf(out, "Save failed: %s.\n", file_status_message(status));
    }
    free(path);
    return status;
}

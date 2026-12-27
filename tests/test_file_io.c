/*
 * Unit tests for file_read_line, file_load_records, file_save_records and
 * the load/save menu command wrappers.
 *
 * Run from the repository root, for example:
 *   gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -O2 -Iinclude \
 *     tests/test_file_io.c src/file_io.c src/list.c src/text_analysis.c \
 *     -o build/test_file_io
 *   ./build/test_file_io
 */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#endif

#include "file_io.h"
#include "list.h"

#define SAVE_TMP "test_file_io_save_tmp.txt"
#define EMPTY_TMP "test_file_io_empty_tmp.txt"
#define ORDER_TMP "test_file_io_order_tmp.txt"
#define CMD_TMP "test_file_io_command_tmp.txt"
#define UTF8_TMP "test_file_io_中文 路径.txt"

static int failures = 0;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static FILE *make_stream(const void *data, size_t length)
{
    FILE *stream = tmpfile();

    if (stream == NULL) {
        check(0, "tmpfile should open");
        return NULL;
    }
    if (length > 0 && fwrite(data, 1, length, stream) != length) {
        check(0, "fwrite should succeed");
        fclose(stream);
        return NULL;
    }
    rewind(stream);
    return stream;
}

static void test_read_line_basic(void)
{
    const char data[] = "abc\n\nxyz";
    FILE *stream = make_stream(data, sizeof data - 1);
    char *line;
    size_t length;
    int error;

    if (stream == NULL) {
        return;
    }

    line = file_read_line(stream, &length, &error);
    check(line != NULL && length == 3 && error == 0
          && strcmp(line, "abc") == 0,
          "first line should be abc");
    free(line);

    line = file_read_line(stream, &length, &error);
    check(line != NULL && length == 0 && error == 0 && line[0] == '\0',
          "empty line should be returned with length 0");
    free(line);

    line = file_read_line(stream, &length, &error);
    check(line != NULL && length == 3 && error == 0
          && strcmp(line, "xyz") == 0,
          "last line without newline should be returned");
    free(line);

    line = file_read_line(stream, &length, &error);
    check(line == NULL && error == 0 && ferror(stream) == 0,
          "EOF should return NULL without a stream error");

    fclose(stream);
}

static void test_read_line_lengths(void)
{
    static const size_t lengths[] = {0u, 1u, 127u, 128u, 129u, 5000u};
    size_t i;

    for (i = 0; i < sizeof lengths / sizeof lengths[0]; ++i) {
        size_t len = lengths[i];
        char *buffer = (char *)malloc(len + 2u);
        FILE *stream;
        char *line;
        size_t got;
        int error;

        if (buffer == NULL) {
            check(0, "test buffer should allocate");
            return;
        }
        memset(buffer, 'a', len);
        buffer[len] = '\n';
        buffer[len + 1u] = '\0';
        stream = make_stream(buffer, len + 1u);
        free(buffer);
        if (stream == NULL) {
            continue;
        }

        line = file_read_line(stream, &got, &error);
        if (line == NULL) {
            check(0, "long line should be read");
            fclose(stream);
            continue;
        }
        {
            char message[128];
            int okay = (got == len && error == 0 && line[len] == '\0');
            size_t j;

            for (j = 0; j < len; ++j) {
                if (line[j] != 'a') {
                    okay = 0;
                }
            }
            snprintf(message, sizeof message,
                     "line of length %lu should round-trip",
                     (unsigned long)len);
            check(okay, message);
        }
        free(line);

        line = file_read_line(stream, &got, &error);
        check(line == NULL && error == 0 && ferror(stream) == 0,
              "EOF after the length test line");
        fclose(stream);
    }
}

static void test_read_line_embedded_nul(void)
{
    const unsigned char data[] = {'a', '\0', 'b', '\n'};
    FILE *stream = make_stream(data, sizeof data);
    char *line;
    size_t length;
    int error;

    if (stream == NULL) {
        return;
    }

    line = file_read_line(stream, &length, &error);
    check(line != NULL && length == 3 && error == 0
          && line[0] == 'a' && line[1] == '\0' && line[2] == 'b'
          && line[3] == '\0',
          "embedded NUL should be preserved and reported by length");
    free(line);

    fclose(stream);
}

static void test_read_line_cr_preserved(void)
{
    const char data[] = "abc\r\n";
    FILE *stream = make_stream(data, sizeof data - 1);
    char *line;
    size_t length;
    int error;

    if (stream == NULL) {
        return;
    }

    line = file_read_line(stream, &length, &error);
    check(line != NULL && length == 4 && error == 0
          && line[0] == 'a' && line[1] == 'b' && line[2] == 'c'
          && line[3] == '\r',
          "file_read_line should leave a trailing CR for the loader");
    free(line);

    fclose(stream);
}

static void test_crlf_fixture_bytes(void)
{
    FILE *file;
    unsigned char buffer[32];
    size_t got;

    file = fopen("data/fixtures/valid_crlf_no_final_lf.txt", "rb");
    check(file != NULL, "CRLF fixture should open");
    if (file != NULL) {
        got = fread(buffer, 1, sizeof buffer, file);
        fclose(file);
        check(got == 16u, "CRLF fixture should be 16 bytes");
        check(got >= 9u && buffer[7] == '\r' && buffer[8] == '\n',
              "CRLF fixture should contain CRLF after the first line");
        check(got == 16u && buffer[15] == 'd',
              "CRLF fixture should not end with a newline");
    }

    file = fopen("data/fixtures/invalid_cr_only_line.txt", "rb");
    check(file != NULL, "CR-only fixture should open");
    if (file != NULL) {
        got = fread(buffer, 1, sizeof buffer, file);
        fclose(file);
        check(got == 2u && buffer[0] == '\r' && buffer[1] == '\n',
              "CR-only fixture should contain CRLF");
    }
}

static void test_read_line_null_stream(void)
{
    size_t length = 0;
    int error = 0;
    char *line = file_read_line(NULL, &length, &error);

    check(line == NULL && error == 1,
          "NULL stream should be reported as an allocation/read failure");
}

static void test_read_line_optional_outputs(void)
{
    const char data[] = "abc\n";
    FILE *stream = make_stream(data, sizeof data - 1);
    char *line;

    if (stream == NULL) {
        return;
    }

    line = file_read_line(stream, NULL, NULL);
    check(line != NULL && strcmp(line, "abc") == 0,
          "length and error pointers may be NULL");
    free(line);

    fclose(stream);
}

static void check_record_text(Record *head, int id, const char *expected,
                              const char *label)
{
    Record *record = list_find_by_id(head, id);
    char message[256];

    snprintf(message, sizeof message, "%s: ID %d text", label, id);
    check(record != NULL && record->text != NULL
          && strcmp(record->text, expected) == 0,
          message);
}

static void check_record_metrics(Record *head, int id, int upper, int lower,
                                 int words, const char *label)
{
    Record *record = list_find_by_id(head, id);
    char message[256];

    snprintf(message, sizeof message, "%s: ID %d metrics", label, id);
    check(record != NULL && record->upper_count == upper
          && record->lower_count == lower && record->word_count == words,
          message);
}

static Record *load_ok(const char *path, int expected_count,
                       const char *label)
{
    Record *head = NULL;
    int count = -1;
    int error_line = -1;
    FileIoStatus status = file_load_records(path, &head, &count, &error_line);
    char message[256];

    snprintf(message, sizeof message, "%s should load", label);
    check(status == FILE_IO_OK, message);
    snprintf(message, sizeof message, "%s should load %d records", label,
             expected_count);
    check(status == FILE_IO_OK && count == expected_count, message);
    check(error_line == 0, "error_line should be 0 on success");
    if (status != FILE_IO_OK) {
        list_free(&head);
        return NULL;
    }
    return head;
}

static void test_load_valid_fixtures(void)
{
    Record *head;

    head = load_ok("data/fixtures/valid_basic.txt", 3, "valid_basic");
    if (head != NULL) {
        check(list_count(head) == 3, "valid_basic should contain 3 records");
        check_record_text(head, 1, "Hello, world!", "valid_basic");
        check_record_text(head, 2, "ABC abc 123", "valid_basic");
        check_record_text(head, 8, "Tab\tseparated", "valid_basic");
        check_record_metrics(head, 2, 3, 3, 2, "valid_basic");
        check_record_metrics(head, 8, 1, 11, 2, "valid_basic");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_crlf_no_final_lf.txt", 2,
                   "valid_crlf_no_final_lf");
    if (head != NULL) {
        check_record_text(head, 1, "Hello", "valid_crlf_no_final_lf");
        check_record_text(head, 2, "World", "valid_crlf_no_final_lf");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_empty_text.txt", 1,
                   "valid_empty_text");
    if (head != NULL) {
        check_record_text(head, 3, "", "valid_empty_text");
        check_record_metrics(head, 3, 0, 0, 0, "valid_empty_text");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_extra_tabs.txt", 1,
                   "valid_extra_tabs");
    if (head != NULL) {
        check_record_text(head, 8, "a\tb\tc", "valid_extra_tabs");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_leading_zero.txt", 1,
                   "valid_leading_zero");
    if (head != NULL) {
        check_record_text(head, 7, "x", "valid_leading_zero");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_max_id.txt", 1, "valid_max_id");
    if (head != NULL) {
        check_record_text(head, INT_MAX, "x", "valid_max_id");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_long_line.txt", 1, "valid_long_line");
    if (head != NULL) {
        Record *record = list_find_by_id(head, 1);

        check(record != NULL && record->text != NULL
              && strlen(record->text) == 10001u,
              "valid_long_line should keep the full 10001-byte text");
        check_record_metrics(head, 1, 0, 10000, 2, "valid_long_line");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_trailing_spaces.txt", 1,
                   "valid_trailing_spaces");
    if (head != NULL) {
        check_record_text(head, 1, "abc   ", "valid_trailing_spaces");
        list_free(&head);
    }

    head = load_ok("data/fixtures/valid_cr_in_text.txt", 1,
                   "valid_cr_in_text");
    if (head != NULL) {
        check_record_text(head, 1, "a\rb", "valid_cr_in_text");
        list_free(&head);
    }
}

static void test_load_empty_file(void)
{
    Record *head = NULL;
    int count = 0;
    int error_line = 0;
    FileIoStatus status;

    status = file_load_records("data/fixtures/valid_basic.txt", &head, &count,
                               &error_line);
    check(status == FILE_IO_OK && list_count(head) == 3,
          "baseline should load before the empty-file replacement test");
    if (status != FILE_IO_OK) {
        list_free(&head);
        return;
    }

    status = file_load_records("data/fixtures/valid_empty_file.txt", &head,
                               &count, &error_line);
    check(status == FILE_IO_OK, "empty file should load successfully");
    check(count == 0, "empty file should load 0 records");
    check(error_line == 0, "empty file should not report an error line");
    check(head == NULL, "empty file should replace the old list with NULL");
    list_free(&head);
}

static void test_load_sample_metrics(void)
{
    Record *head = load_ok("data/sample_text.txt", 7, "sample");

    if (head == NULL) {
        return;
    }
    check_record_metrics(head, 1, 3, 19, 6, "sample");
    check_record_metrics(head, 4, 1, 29, 9, "sample");
    check_record_metrics(head, 8, 1, 26, 5, "sample");
    check(list_count(head) == 7, "sample should contain 7 records");
    list_free(&head);
}

static void test_load_optional_outputs(void)
{
    Record *head = NULL;
    FileIoStatus status;

    status = file_load_records("data/fixtures/valid_basic.txt", &head,
                               NULL, NULL);
    check(status == FILE_IO_OK, "loaded_count and error_line may be NULL");
    check(list_count(head) == 3, "optional-output load should keep 3 records");
    list_free(&head);
}

static void test_invalid_fixture(const char *path, FileIoStatus expected,
                                 int expected_line)
{
    Record *head = NULL;
    int count = 0;
    int error_line = 0;
    FileIoStatus status;
    char message[256];

    status = file_load_records("data/fixtures/valid_basic.txt", &head, &count,
                               &error_line);
    check(status == FILE_IO_OK && list_count(head) == 3,
          "valid baseline should load before the atomicity test");
    if (status != FILE_IO_OK) {
        list_free(&head);
        return;
    }

    count = -1;
    error_line = -1;
    status = file_load_records(path, &head, &count, &error_line);
    snprintf(message, sizeof message,
             "%s should fail with status %d at line %d",
             path, (int)expected, expected_line);
    check(status == expected, message);
    check(error_line == expected_line, "invalid fixture should report the expected line");
    check(count == 0, "failed load should set loaded_count to 0");
    check(list_count(head) == 3, "failed load should keep the old list");
    check_record_text(head, 1, "Hello, world!", "old data after failed load");
    list_free(&head);
}

static void test_load_invalid_fixtures(void)
{
    static const struct {
        const char *path;
        FileIoStatus status;
        int line;
    } cases[] = {
        {"data/fixtures/invalid_blank_line.txt", FILE_IO_ERR_FORMAT, 2},
        {"data/fixtures/invalid_missing_tab.txt", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_id_zero.txt", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_id_negative.txt", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_id_text.txt", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_id_overflow.txt", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_duplicate.txt", FILE_IO_ERR_DUPLICATE_ID, 2},
        {"data/fixtures/invalid_embedded_nul.bin", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_leading_space.txt", FILE_IO_ERR_FORMAT, 1},
        {"data/fixtures/invalid_cr_only_line.txt", FILE_IO_ERR_FORMAT, 1}
    };
    size_t i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        test_invalid_fixture(cases[i].path, cases[i].status, cases[i].line);
    }
}

static void test_load_errors(void)
{
    Record *head = NULL;
    int count = 0;
    int error_line = 0;
    FileIoStatus status;

    status = file_load_records("data/fixtures/valid_basic.txt", &head, &count,
                               &error_line);
    check(status == FILE_IO_OK && list_count(head) == 3,
          "baseline should load before error tests");
    if (status != FILE_IO_OK) {
        list_free(&head);
        return;
    }

    count = -1;
    error_line = -1;
    status = file_load_records("data/fixtures/does_not_exist.txt", &head,
                               &count, &error_line);
    check(status == FILE_IO_ERR_OPEN, "missing file should report open failure");
    check(count == 0 && error_line == 0,
          "open failure should not report a record count or line number");
    check(list_count(head) == 3, "missing file should keep the old list");
    list_free(&head);

    status = file_load_records(NULL, &head, &count, &error_line);
    check(status == FILE_IO_ERR_ARGUMENT, "NULL path should be rejected");
    status = file_load_records("", &head, &count, &error_line);
    check(status == FILE_IO_ERR_ARGUMENT, "empty path should be rejected");
    status = file_load_records("data/fixtures/valid_basic.txt", NULL,
                               &count, &error_line);
    check(status == FILE_IO_ERR_ARGUMENT, "NULL head pointer should be rejected");
}

static int files_equal(const char *left_path, const char *right_path)
{
    FILE *left = fopen(left_path, "rb");
    FILE *right = fopen(right_path, "rb");
    int equal = 1;

    if (left == NULL || right == NULL) {
        if (left != NULL) {
            fclose(left);
        }
        if (right != NULL) {
            fclose(right);
        }
        return 0;
    }

    for (;;) {
        int a = fgetc(left);
        int b = fgetc(right);

        if (a != b) {
            equal = 0;
            break;
        }
        if (a == EOF) {
            break;
        }
    }

    fclose(left);
    fclose(right);
    return equal;
}

static int file_has_text(const char *path, const char *expected)
{
    FILE *file = fopen(path, "rb");
    size_t expected_length = strlen(expected);
    char *buffer;
    size_t got;
    int equal;

    if (file == NULL) {
        return 0;
    }
    buffer = (char *)malloc(expected_length + 1u);
    if (buffer == NULL) {
        fclose(file);
        return 0;
    }
    got = fread(buffer, 1, expected_length + 1u, file);
    equal = (got == expected_length
             && memcmp(buffer, expected, expected_length) == 0
             && fgetc(file) == EOF);
    free(buffer);
    fclose(file);
    return equal;
}

static long file_size(const char *path)
{
    FILE *file = fopen(path, "rb");
    long size;

    if (file == NULL) {
        return -1;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return -1;
    }
    size = ftell(file);
    fclose(file);
    return size;
}

static int open_pair(FILE **in, const char *text, size_t length, FILE **out)
{
    *in = make_stream(text, length);
    *out = tmpfile();
    if (*in == NULL || *out == NULL) {
        if (*in != NULL) {
            fclose(*in);
        }
        if (*out != NULL) {
            fclose(*out);
        }
        *in = NULL;
        *out = NULL;
        return 0;
    }
    return 1;
}

static int remove_utf8_path(const char *path)
{
#ifdef _WIN32
    int needed;
    wchar_t *wide;
    int result;

    needed = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
                                 NULL, 0);
    if (needed <= 0) {
        return -1;
    }
    wide = (wchar_t *)malloc((size_t)needed * sizeof(wchar_t));
    if (wide == NULL) {
        return -1;
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
                            wide, needed) <= 0) {
        free(wide);
        return -1;
    }
    result = _wremove(wide);
    free(wide);
    return result;
#else
    return remove(path);
#endif
}

static void test_save_roundtrip(void)
{
    Record *head = load_ok("data/sample_text.txt", 7, "save round-trip");
    int saved = -1;
    FileIoStatus status;

    if (head == NULL) {
        return;
    }

    remove(SAVE_TMP);
    status = file_save_records(SAVE_TMP, head, &saved);
    check(status == FILE_IO_OK, "sample should save");
    check(saved == 7, "save should report 7 records");
    check(files_equal("data/sample_text.txt", SAVE_TMP),
          "saved sample should match the input bytes");

    {
        Record *reloaded = NULL;
        int count = -1;
        int error_line = -1;

        status = file_load_records(SAVE_TMP, &reloaded, &count, &error_line);
        check(status == FILE_IO_OK && count == 7 && error_line == 0,
              "saved sample should reload");
        check(list_count(reloaded) == 7,
              "reloaded sample should contain 7 records");
        check_record_text(reloaded, 8,
                          "Tab\tseparated\twords stay intact.",
                          "reloaded sample");
        check_record_metrics(reloaded, 1, 3, 19, 6, "reloaded sample");
        list_free(&reloaded);
    }

    remove(SAVE_TMP);
    list_free(&head);
}

static void test_save_empty_list(void)
{
    int saved = -1;
    long size;

    remove(EMPTY_TMP);
    check(file_save_records(EMPTY_TMP, NULL, &saved) == FILE_IO_OK,
          "empty list should save");
    check(saved == 0, "empty list should report 0 saved records");
    size = file_size(EMPTY_TMP);
    check(size == 0, "empty list should produce a 0-byte file");
    remove(EMPTY_TMP);
}

static void test_save_errors(void)
{
    int saved = -1;
    FileIoStatus status;

    saved = -1;
    status = file_save_records(NULL, NULL, &saved);
    check(status == FILE_IO_ERR_ARGUMENT,
          "NULL save path should be rejected");
    check(saved == 0, "NULL save path should set saved_count to 0");

    saved = -1;
    status = file_save_records("", NULL, &saved);
    check(status == FILE_IO_ERR_ARGUMENT,
          "empty save path should be rejected");
    check(saved == 0, "empty save path should set saved_count to 0");

    saved = -1;
    status = file_save_records("test_file_io_missing_dir/out.txt", NULL,
                               &saved);
    check(status == FILE_IO_ERR_OPEN,
          "missing output directory should report open failure");
    check(saved == 0, "failed open should set saved_count to 0");
}

static void test_save_order(void)
{
    Record *head = NULL;
    Record *node;
    int saved = -1;
    FileIoStatus status;

    node = record_create(2, "second");
    check(node != NULL, "order test should create ID 2");
    if (node != NULL) {
        if (list_append(&head, node) != 1) {
            record_destroy(node);
            check(0, "order test should append ID 2");
        }
    }

    node = record_create(1, "first");
    check(node != NULL, "order test should create ID 1");
    if (node != NULL) {
        if (list_append(&head, node) != 1) {
            record_destroy(node);
            check(0, "order test should append ID 1");
        }
    }

    remove(ORDER_TMP);
    status = file_save_records(ORDER_TMP, head, &saved);
    check(status == FILE_IO_OK, "order test should save");
    check(saved == 2, "order test should report 2 records");
    check(file_has_text(ORDER_TMP, "2\tsecond\n1\tfirst\n"),
          "save should preserve the current list order");
    remove(ORDER_TMP);
    list_free(&head);
}

static void test_load_command_paths(void)
{
    Record *head = NULL;
    FILE *in = NULL;
    FILE *out = NULL;
    FileIoStatus status;
    const char quoted[] = "\"data/fixtures/valid_basic.txt\"\n";

    if (!open_pair(&in, quoted, sizeof quoted - 1u, &out)) {
        return;
    }
    status = file_load_command(&head, in, out);
    check(status == FILE_IO_OK, "quoted load path should succeed");
    check(list_count(head) == 3,
          "quoted load path should load 3 records");
    fclose(in);
    fclose(out);
    list_free(&head);

    if (!open_pair(&in, "\n", 1u, &out)) {
        return;
    }
    status = file_load_command(&head, in, out);
    check(status == FILE_IO_CANCELLED, "empty load path should cancel");
    check(head == NULL, "cancelled load should keep the list empty");
    fclose(in);
    fclose(out);
    list_free(&head);

    if (!open_pair(&in, "", 0u, &out)) {
        return;
    }
    status = file_load_command(&head, in, out);
    check(status == FILE_IO_INPUT_CLOSED,
          "EOF at the load path should report input closed");
    fclose(in);
    fclose(out);
    list_free(&head);
}

static void test_save_command_paths(void)
{
    Record *head = load_ok("data/fixtures/valid_basic.txt", 3, "save command");
    FILE *in = NULL;
    FILE *out = NULL;
    FileIoStatus status;
    const char quoted[] = "\"test_file_io_command_tmp.txt\"\n";

    if (head == NULL) {
        return;
    }

    remove(CMD_TMP);
    if (!open_pair(&in, quoted, sizeof quoted - 1u, &out)) {
        list_free(&head);
        return;
    }
    status = file_save_command(head, in, out);
    check(status == FILE_IO_OK, "quoted save path should succeed");
    check(files_equal("data/fixtures/valid_basic.txt", CMD_TMP),
          "save command should write the current list");
    fclose(in);
    fclose(out);
    remove(CMD_TMP);

    if (!open_pair(&in, "\n", 1u, &out)) {
        list_free(&head);
        return;
    }
    status = file_save_command(head, in, out);
    check(status == FILE_IO_CANCELLED, "empty save path should cancel");
    fclose(in);
    fclose(out);

    if (!open_pair(&in, "", 0u, &out)) {
        list_free(&head);
        return;
    }
    status = file_save_command(head, in, out);
    check(status == FILE_IO_INPUT_CLOSED,
          "EOF at the save path should report input closed");
    fclose(in);
    fclose(out);

    list_free(&head);
}

static void test_utf8_space_path_roundtrip(void)
{
    Record *head = NULL;
    Record *node;
    Record *loaded = NULL;
    int saved = -1;
    int count = -1;
    int error_line = -1;
    FileIoStatus status;

    node = record_create(1, "Hello 中文");
    check(node != NULL, "UTF-8 path test should create a record");
    if (node != NULL) {
        if (list_append(&head, node) != 1) {
            record_destroy(node);
            check(0, "UTF-8 path test should append the record");
        }
    }

    remove_utf8_path(UTF8_TMP);
    status = file_save_records(UTF8_TMP, head, &saved);
    check(status == FILE_IO_OK, "UTF-8/space path should save");
    check(saved == 1, "UTF-8/space save should report 1 record");

    status = file_load_records(UTF8_TMP, &loaded, &count, &error_line);
    check(status == FILE_IO_OK, "UTF-8/space path should load");
    check(count == 1 && list_count(loaded) == 1,
          "UTF-8/space load should keep 1 record");
    check_record_text(loaded, 1, "Hello 中文", "UTF-8 space path");
    check_record_metrics(loaded, 1, 1, 4, 1, "UTF-8 space path");

    list_free(&loaded);
    remove_utf8_path(UTF8_TMP);
    list_free(&head);
}

static void test_utf8_command_path(void)
{
    Record *head = NULL;
    Record *node;
    Record *loaded = NULL;
    FILE *in = NULL;
    FILE *out = NULL;
    FileIoStatus status;
    const char quoted[] = "\"test_file_io_中文 路径.txt\"\n";

    node = record_create(2, "Command 中文");
    check(node != NULL, "UTF-8 command test should create a record");
    if (node != NULL) {
        if (list_append(&head, node) != 1) {
            record_destroy(node);
            check(0, "UTF-8 command test should append the record");
        }
    }

    remove_utf8_path(UTF8_TMP);
    if (!open_pair(&in, quoted, sizeof quoted - 1u, &out)) {
        list_free(&head);
        return;
    }
    status = file_save_command(head, in, out);
    check(status == FILE_IO_OK, "quoted UTF-8 save path should succeed");
    fclose(in);
    fclose(out);

    in = NULL;
    out = NULL;
    if (!open_pair(&in, quoted, sizeof quoted - 1u, &out)) {
        remove_utf8_path(UTF8_TMP);
        list_free(&head);
        return;
    }
    status = file_load_command(&loaded, in, out);
    check(status == FILE_IO_OK, "quoted UTF-8 load path should succeed");
    check(list_count(loaded) == 1, "UTF-8 command load should keep 1 record");
    check_record_text(loaded, 2, "Command 中文", "UTF-8 command path");
    fclose(in);
    fclose(out);

    list_free(&loaded);
    remove_utf8_path(UTF8_TMP);
    list_free(&head);
}

int main(void)
{
    test_read_line_basic();
    test_read_line_lengths();
    test_read_line_embedded_nul();
    test_read_line_cr_preserved();
    test_crlf_fixture_bytes();
    test_read_line_null_stream();
    test_read_line_optional_outputs();
    test_load_valid_fixtures();
    test_load_empty_file();
    test_load_sample_metrics();
    test_load_optional_outputs();
    test_load_invalid_fixtures();
    test_load_errors();
    test_save_roundtrip();
    test_save_empty_list();
    test_save_errors();
    test_save_order();
    test_load_command_paths();
    test_save_command_paths();
    test_utf8_space_path_roundtrip();
    test_utf8_command_path();

    remove(SAVE_TMP);
    remove(EMPTY_TMP);
    remove(ORDER_TMP);
    remove(CMD_TMP);
    remove_utf8_path(UTF8_TMP);

    if (failures == 0) {
        printf("All file I/O read/load/save tests passed.\n");
        return 0;
    }
    printf("%d file I/O read/load/save test(s) failed.\n", failures);
    return 1;
}

/*
 * Unit tests for file_read_line and file_load_records.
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

#include "file_io.h"
#include "list.h"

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

int main(void)
{
    test_read_line_basic();
    test_read_line_lengths();
    test_read_line_embedded_nul();
    test_read_line_cr_preserved();
    test_read_line_null_stream();
    test_read_line_optional_outputs();
    test_load_valid_fixtures();
    test_load_empty_file();
    test_load_sample_metrics();
    test_load_optional_outputs();
    test_load_invalid_fixtures();
    test_load_errors();

    if (failures == 0) {
        printf("All file I/O read/load tests passed.\n");
        return 0;
    }
    printf("%d file I/O read/load test(s) failed.\n", failures);
    return 1;
}

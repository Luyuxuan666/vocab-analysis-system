#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crud_ui.h"
#include "list.h"

#define CAPTURE_PATH "build/test_crud_query_capture.tmp"
#define INPUT_PATH "build/test_crud_query_input.tmp"

static int failures = 0;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static long read_output(FILE *stream, char *buffer, size_t capacity)
{
    size_t length;

    fflush(stream);
    rewind(stream);
    length = fread(buffer, 1, capacity - 1, stream);
    buffer[length] = '\0';
    return (long)length;
}

static FILE *make_input(const char *text)
{
    FILE *stream = fopen(INPUT_PATH, "w+b");

    if (stream == NULL) {
        return NULL;
    }
    fputs(text, stream);
    rewind(stream);
    return stream;
}

static int reopen_capture(FILE **stream)
{
    if (*stream != NULL) {
        fclose(*stream);
    }
    *stream = fopen(CAPTURE_PATH, "w+b");
    return *stream != NULL;
}

static int count_occurrences(const char *text, const char *needle)
{
    int count = 0;
    const char *cursor = text;

    while ((cursor = strstr(cursor, needle)) != NULL) {
        ++count;
        cursor += strlen(needle);
    }
    return count;
}

int main(void)
{
    Record *head = NULL;
    Record *first;
    Record *second;
    FILE *capture;
    FILE *input;
    char output[8192];

    capture = fopen(CAPTURE_PATH, "w+b");
    check(capture != NULL, "output capture file should open");
    if (capture == NULL) {
        return 1;
    }

    first = record_create(2, "Hello C");
    second = record_create(9, "Second record");
    check(first != NULL && second != NULL, "test records should be created");
    if (first == NULL || second == NULL) {
        record_destroy(first);
        record_destroy(second);
        fclose(capture);
        remove(CAPTURE_PATH);
        return 1;
    }
    first->upper_count = 2;
    first->lower_count = 4;
    first->word_count = 2;
    second->upper_count = 1;
    second->lower_count = 12;
    second->word_count = 2;
    check(list_append(&head, first) == 1, "first record should append");
    check(list_append(&head, second) == 1, "second record should append");

    check(crud_query_by_id(NULL, NULL, capture) == CRUD_STATUS_INVALID_ARGUMENT,
          "query should reject a null input stream");

    check(reopen_capture(&capture), "empty-list capture should reopen");
    input = make_input("");
    check(input != NULL, "empty input file should open");
    if (input != NULL) {
        check(crud_query_by_id(NULL, input, capture) == CRUD_STATUS_NOT_FOUND,
              "querying an empty list should return not found");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No records found. The list is empty.") != NULL,
          "empty list should produce an explicit message");

    check(reopen_capture(&capture), "found-record capture should reopen");
    input = make_input("  2  \r\n");
    check(input != NULL, "existing-ID input should open");
    if (input != NULL) {
        check(crud_query_by_id(head, input, capture) == CRUD_STATUS_OK,
              "an existing ID with surrounding whitespace should be found");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Record found:") != NULL,
          "found query should label the result");
    check(strstr(output, "ID                 : 2") != NULL,
          "found query should print the matching record ID");
    check(strstr(output, "Text               : Hello C") != NULL,
          "found query should print the matching record text");
    check(strstr(output, "Words              : 2") != NULL,
          "found query should print the stored word count");
    check(strstr(output, "Second record") == NULL,
          "found query should not print a nonmatching record");

    check(reopen_capture(&capture), "missing-record capture should reopen");
    input = make_input("99\n");
    check(input != NULL, "missing-ID input should open");
    if (input != NULL) {
        check(crud_query_by_id(head, input, capture) == CRUD_STATUS_NOT_FOUND,
              "an absent ID should return not found");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No record found with ID 99.") != NULL,
          "missing query should identify the requested ID");
    check(strstr(output, "Text               :") == NULL,
          "missing query should not print record fields");

    check(reopen_capture(&capture), "invalid-input capture should reopen");
    input = make_input("abc\n-3\n12abc\n\n99999999999999999999\n0\n");
    check(input != NULL, "invalid-input file should open");
    if (input != NULL) {
        check(crud_query_by_id(head, input, capture) == CRUD_STATUS_CANCELLED,
              "zero should cancel after malformed attempts are rejected");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(count_occurrences(output, "Invalid ID.") == 5,
          "each malformed ID should produce one clear validation message");
    check(strstr(output, "Query cancelled.") != NULL,
          "zero should produce a cancellation message");

    check(reopen_capture(&capture), "input-closed capture should reopen");
    input = make_input("");
    check(input != NULL, "empty input file should reopen");
    if (input != NULL) {
        check(crud_query_by_id(head, input, capture) == CRUD_STATUS_INPUT_CLOSED,
              "end of input should be reported as input closed");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Invalid ID.") == NULL,
          "end of input should not be reported as an invalid ID");

    check(list_count(head) == 2, "queries must not change the record count");
    check(head == first && first->next == second && second->next == NULL,
          "queries must preserve the linked-list structure");
    check(strcmp(first->text, "Hello C") == 0,
          "queries must not modify record text");
    check(first->upper_count == 2 && first->lower_count == 4 &&
              first->word_count == 2,
          "queries must not modify stored metrics");

    list_free(&head);
    fclose(capture);
    remove(CAPTURE_PATH);
    remove(INPUT_PATH);

    if (failures != 0) {
        fprintf(stderr, "%d test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("PASS: query tests\n");
    return EXIT_SUCCESS;
}

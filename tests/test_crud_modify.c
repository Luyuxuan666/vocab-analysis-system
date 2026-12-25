#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crud_ui.h"
#include "list.h"
#include "text_analysis.h"

#define CAPTURE_PATH "build/test_crud_modify_capture.tmp"
#define INPUT_PATH "build/test_crud_modify_input.tmp"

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

static Record *make_sample(void)
{
    Record *head = NULL;
    Record *alpha = record_create(3, "Hello World");
    Record *beta = record_create(7, "abc");
    Record *gamma = record_create(10, "Z");

    if (alpha == NULL || beta == NULL || gamma == NULL) {
        record_destroy(alpha);
        record_destroy(beta);
        record_destroy(gamma);
        return NULL;
    }
    record_recompute(alpha);
    record_recompute(beta);
    record_recompute(gamma);
    if (!list_append(&head, alpha) || !list_append(&head, beta) ||
        !list_append(&head, gamma)) {
        list_free(&head);
        return NULL;
    }
    return head;
}

static int has_text_metrics(const Record *node, const char *text,
                            int upper, int lower, int words)
{
    return node != NULL && node->text != NULL &&
           strcmp(node->text, text) == 0 && node->upper_count == upper &&
           node->lower_count == lower && node->word_count == words;
}

static int has_order(Record *head, const int *ids, int count)
{
    Record *current = head;
    int index;

    for (index = 0; index < count; ++index) {
        if (current == NULL || current->id != ids[index]) {
            return 0;
        }
        current = current->next;
    }
    return current == NULL && list_count(head) == count;
}

int main(void)
{
    const int ids[] = {3, 7, 10};
    Record *head;
    Record *alpha;
    Record *beta;
    Record *gamma;
    FILE *capture;
    FILE *input;
    char output[16384];

    capture = fopen(CAPTURE_PATH, "w+b");
    check(capture != NULL, "output capture file should open");
    if (capture == NULL) {
        return 1;
    }

    check(crud_modify_record(NULL, NULL, NULL) ==
              CRUD_STATUS_INVALID_ARGUMENT,
          "modify should reject null pointers");
    head = NULL;
    input = make_input("unused\n");
    check(input != NULL, "empty-list input should open");
    if (input != NULL) {
        check(crud_modify_record(NULL, input, capture) ==
                  CRUD_STATUS_NOT_FOUND,
              "modifying an empty list should return not found");
        check(crud_modify_record(NULL, NULL, capture) ==
                  CRUD_STATUS_INVALID_ARGUMENT,
              "modify should reject a null input stream");
        check(crud_modify_record(NULL, input, NULL) ==
                  CRUD_STATUS_INVALID_ARGUMENT,
              "modify should reject a null output stream");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No records found. The list is empty.") != NULL,
          "empty list should produce an explicit message");

    head = make_sample();
    check(head != NULL && has_order(head, ids, 3),
          "sample list should be created with recomputed metrics");
    alpha = head;
    beta = list_find_by_id(head, 7);
    gamma = list_find_by_id(head, 10);
    check(has_text_metrics(alpha, "Hello World", 2, 8, 2) &&
              has_text_metrics(beta, "abc", 0, 3, 1) &&
              has_text_metrics(gamma, "Z", 1, 0, 1),
          "sample metrics should start from the text-analysis module");

    check(reopen_capture(&capture), "missing-ID capture should reopen");
    input = make_input("99\n");
    check(input != NULL, "missing-ID input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) ==
                  CRUD_STATUS_NOT_FOUND,
              "modifying a missing ID should return not found");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No record found with ID 99.") != NULL,
          "missing modify should identify the requested ID");
    check(strstr(output, "Current record:") == NULL &&
              strstr(output, "Enter the new text") == NULL,
          "missing ID should not show a preview or text prompt");
    check(head == alpha && has_order(head, ids, 3) &&
              has_text_metrics(beta, "abc", 0, 3, 1),
          "missing modify must leave text and metrics untouched");

    check(reopen_capture(&capture), "cancel capture should reopen");
    input = make_input("abc\n-1\n0\n");
    check(input != NULL, "cancel input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) ==
                  CRUD_STATUS_CANCELLED,
              "zero should cancel modification after malformed attempts");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(count_occurrences(output, "Invalid ID.") == 2,
          "malformed modify IDs should be reported and re-prompted");
    check(strstr(output, "Modify cancelled. No changes were made.") != NULL,
          "cancelled modify should be announced");
    check(strstr(output, "Enter the new text") == NULL,
          "cancelled ID entry should not prompt for replacement text");
    check(head == alpha && has_order(head, ids, 3) &&
              has_text_metrics(beta, "abc", 0, 3, 1),
          "cancelling at ID entry must not change any record");

    check(reopen_capture(&capture), "successful modify capture should reopen");
    input = make_input("7\nNew Text 42, 中文!\n");
    check(input != NULL, "successful modify input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) == CRUD_STATUS_OK,
              "valid replacement text should modify the target");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Current record:") != NULL &&
              strstr(output, "Text               : abc") != NULL,
          "modify should preview the old record before reading new text");
    check(strstr(output, "Record updated successfully.") != NULL,
          "successful modification should be announced");
    check(strstr(output, "Text               : New Text 42, 中文!") != NULL &&
              strstr(output, "Uppercase letters  : 2") != NULL &&
              strstr(output, "Lowercase letters  : 5") != NULL &&
              strstr(output, "Words              : 2") != NULL,
          "successful modify should print the new text and recomputed metrics");
    check(head == alpha && has_order(head, ids, 3),
          "modifying text must keep the head and node order unchanged");
    beta = list_find_by_id(head, 7);
    check(has_text_metrics(beta, "New Text 42, 中文!", 2, 5, 2),
          "target should contain the new text and all three recomputed metrics");
    check(has_text_metrics(alpha, "Hello World", 2, 8, 2) &&
              has_text_metrics(gamma, "Z", 1, 0, 1),
          "modify must not change metrics or text of other records");

    check(reopen_capture(&capture), "empty-text modify capture should reopen");
    input = make_input("7\n\n");
    check(input != NULL, "empty-text input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) == CRUD_STATUS_OK,
              "an empty line should replace the text with empty text");
        fclose(input);
    }
    check(has_text_metrics(list_find_by_id(head, 7), "", 0, 0, 0),
          "empty replacement should reset all three metrics to zero");
    check(head == alpha && has_order(head, ids, 3),
          "empty replacement must keep the node in place");

    check(reopen_capture(&capture), "CRLF modify capture should reopen");
    input = make_input("10\n   spaced text \r\n");
    check(input != NULL, "CRLF modify input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) == CRUD_STATUS_OK,
              "CRLF replacement should succeed");
        fclose(input);
    }
    gamma = list_find_by_id(head, 10);
    check(has_text_metrics(gamma, "   spaced text ", 0, 10, 2),
          "replacement should preserve spaces but remove CRLF and recompute");

    check(reopen_capture(&capture), "final-line modify capture should reopen");
    input = make_input("10\nfinal");
    check(input != NULL, "final-line input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) == CRUD_STATUS_OK,
              "replacement on the final line without newline should succeed");
        fclose(input);
    }
    gamma = list_find_by_id(head, 10);
    check(has_text_metrics(gamma, "final", 0, 5, 1),
          "final-line replacement should be stored and recomputed");

    check(reopen_capture(&capture), "EOF-at-ID capture should reopen");
    input = make_input("");
    check(input != NULL, "EOF-at-ID input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) ==
                  CRUD_STATUS_INPUT_CLOSED,
              "EOF at modify ID should return input closed");
        fclose(input);
    }
    check(has_order(head, ids, 3) &&
              has_text_metrics(list_find_by_id(head, 7), "", 0, 0, 0) &&
              has_text_metrics(gamma, "final", 0, 5, 1),
          "EOF at ID must leave every record unchanged");

    check(reopen_capture(&capture), "EOF-at-text capture should reopen");
    input = make_input("3\n");
    check(input != NULL, "EOF-at-text input should open");
    if (input != NULL) {
        check(crud_modify_record(head, input, capture) ==
                  CRUD_STATUS_INPUT_CLOSED,
              "EOF at new text should return input closed");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Current record:") != NULL &&
              strstr(output, "Record updated successfully.") == NULL,
          "EOF at new text should return without claiming success");
    check(head == alpha && has_order(head, ids, 3) &&
              has_text_metrics(alpha, "Hello World", 2, 8, 2),
          "EOF before new text must keep the original record and metrics");

    check(reopen_capture(&capture), "long-text modify capture should reopen");
    {
        char long_input[310];
        CrudStatus long_status = CRUD_STATUS_INVALID_ARGUMENT;

        long_input[0] = '3';
        long_input[1] = '\n';
        memset(long_input + 2, 'a', 300);
        long_input[302] = ' ';
        memcpy(long_input + 303, "BBBB", 4);
        long_input[307] = '\n';
        long_input[308] = '\0';
        input = make_input(long_input);
        check(input != NULL, "long-text input should open");
        if (input != NULL) {
            long_status = crud_modify_record(head, input, capture);
            fclose(input);
        }
        check(long_status == CRUD_STATUS_OK,
              "replacement text longer than the input buffer should work");
    }
    alpha = head;
    check(alpha->id == 3 && strlen(alpha->text) == 305 &&
              alpha->upper_count == 4 && alpha->lower_count == 300 &&
              alpha->word_count == 2,
          "long replacement must not truncate and metrics must reflect full text");
    check(has_order(head, ids, 3) &&
              has_text_metrics(list_find_by_id(head, 7), "", 0, 0, 0),
          "long replacement must not disturb any other node");

    list_free(&head);
    check(head == NULL, "list_free should clear final head pointer");
    fclose(capture);
    remove(CAPTURE_PATH);
    remove(INPUT_PATH);

    if (failures != 0) {
        fprintf(stderr, "%d test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("PASS: modify tests\n");
    return EXIT_SUCCESS;
}

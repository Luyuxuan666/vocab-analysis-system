#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crud_ui.h"
#include "list.h"

#define CAPTURE_PATH "build/test_crud_add_capture.tmp"
#define INPUT_PATH "build/test_crud_add_input.tmp"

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

static int check_node(const Record *node, int id, const char *text,
                      int upper, int lower, int words)
{
    return node != NULL && node->id == id && node->text != NULL &&
           strcmp(node->text, text) == 0 && node->upper_count == upper &&
           node->lower_count == lower && node->word_count == words;
}

int main(void)
{
    Record *head = NULL;
    Record *first;
    Record *second;
    Record *third;
    Record *fourth;
    FILE *capture;
    FILE *input;
    char output[8192];

    capture = fopen(CAPTURE_PATH, "w+b");
    check(capture != NULL, "output capture file should open");
    if (capture == NULL) {
        return 1;
    }

    check(crud_add_record(NULL, NULL, NULL) == CRUD_STATUS_INVALID_ARGUMENT,
          "add should reject null pointers");
    input = make_input("unused\n");
    check(input != NULL, "invalid-argument input should open");
    if (input != NULL) {
        check(crud_add_record(NULL, input, capture) ==
                  CRUD_STATUS_INVALID_ARGUMENT,
              "add should reject a null head pointer");
        check(crud_add_record(&head, NULL, capture) ==
                  CRUD_STATUS_INVALID_ARGUMENT,
              "add should reject a null input stream");
        fclose(input);
    }
    check(head == NULL, "invalid arguments must not create a record");

    check(reopen_capture(&capture), "first-add capture should reopen");
    input = make_input("Hello, world! 123\r\n");
    check(input != NULL, "first-add input should open");
    if (input != NULL) {
        check(crud_add_record(&head, input, capture) == CRUD_STATUS_OK,
              "first record should be added successfully");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Assigned record ID: 1") != NULL,
          "first record should automatically receive ID 1");
    check(strstr(output, "Record added successfully.") != NULL,
          "successful add should be announced");
    check(strstr(output, "Uppercase letters  : 1") != NULL &&
              strstr(output, "Lowercase letters  : 9") != NULL &&
              strstr(output, "Words              : 2") != NULL,
          "first add should store and display recomputed metrics");
    first = head;
    check(check_node(first, 1, "Hello, world! 123", 1, 9, 2),
          "first node should contain the original text and correct metrics");
    check(first != NULL && first->next == NULL,
          "first node should be the only element of the list");
    check(strchr(first != NULL ? first->text : "", '\n') == NULL &&
              strchr(first != NULL ? first->text : "", '\r') == NULL,
          "stored text should not contain line-ending characters");

    check(reopen_capture(&capture), "second-add capture should reopen");
    input = make_input("don't STOP_123abc\n");
    check(input != NULL, "second-add input should open");
    if (input != NULL) {
        check(crud_add_record(&head, input, capture) == CRUD_STATUS_OK,
              "second record should be added successfully");
        fclose(input);
    }
    second = list_find_by_id(head, 2);
    check(check_node(second, 2, "don't STOP_123abc", 4, 7, 4),
          "punctuation and digits should be stored while following ASCII rules");
    check(list_count(head) == 2 && first->next == second && second->next == NULL,
          "second add should append at the tail without relinking the first");

    check(reopen_capture(&capture), "empty-add capture should reopen");
    input = make_input("\n");
    check(input != NULL, "empty-line input should open");
    if (input != NULL) {
        check(crud_add_record(&head, input, capture) == CRUD_STATUS_OK,
              "an empty line should be accepted as a valid empty text");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Assigned record ID: 3") != NULL,
          "empty text should still receive the next ID");
    third = list_find_by_id(head, 3);
    check(check_node(third, 3, "", 0, 0, 0),
          "empty text should have three zero metrics");
    check(second->next == third && third->next == NULL,
          "empty record should be appended at the tail");

    check(reopen_capture(&capture), "final-line capture should reopen");
    input = make_input("lastline");
    check(input != NULL, "final-line input should open");
    if (input != NULL) {
        check(crud_add_record(&head, input, capture) == CRUD_STATUS_OK,
              "a final line without a newline should be accepted");
        fclose(input);
    }
    fourth = list_find_by_id(head, 4);
    check(check_node(fourth, 4, "lastline", 0, 8, 1),
          "final line should be stored and analyzed without a newline");
    check(list_count(head) == 4 && third->next == fourth && fourth->next == NULL,
          "fourth add should preserve order and reach count four");

    check(reopen_capture(&capture), "EOF capture should reopen");
    input = make_input("");
    check(input != NULL, "EOF input should open");
    if (input != NULL) {
        check(crud_add_record(&head, input, capture) ==
                  CRUD_STATUS_INPUT_CLOSED,
              "immediate EOF should cancel the add");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Assigned record ID: 5") != NULL,
          "the intended ID should be shown before text input");
    check(list_count(head) == 4 && fourth->next == NULL,
          "EOF during add must not change the list");
    check(list_find_by_id(head, 5) == NULL,
          "EOF during add must not create the announced record");

    {
        Record *gap_head = NULL;
        Record *gap_first;
        Record *gap_second;
        Record *gap_added;

        gap_first = record_create(1, "A");
        gap_second = record_create(5, "B");
        check(gap_first != NULL && gap_second != NULL,
              "gap test records should be created");
        if (gap_first != NULL && gap_second != NULL) {
            check(list_append(&gap_head, gap_first) &&
                      list_append(&gap_head, gap_second),
                  "gap test records should append");
            check(reopen_capture(&capture), "gap capture should reopen");
            input = make_input("tail\n");
            check(input != NULL, "gap input should open");
            if (input != NULL) {
                check(crud_add_record(&gap_head, input, capture) == CRUD_STATUS_OK,
                      "add after gaps should succeed");
                fclose(input);
            }
            gap_added = list_find_by_id(gap_head, 6);
            check(gap_added != NULL && gap_added->next == NULL,
                  "next ID should be one more than the largest existing ID");
            check(gap_first->next == gap_second &&
                      gap_second->next == gap_added &&
                      list_count(gap_head) == 3,
                  "add after gaps should append without renumbering existing IDs");
        }
        list_free(&gap_head);
    }

    {
        Record *limit_head = NULL;
        Record *max_node = record_create(INT_MAX, "limit");

        check(max_node != NULL, "max-ID node should be created");
        if (max_node != NULL) {
            check(list_append(&limit_head, max_node),
                  "max-ID node should append");
            check(reopen_capture(&capture), "ID-limit capture should reopen");
            input = make_input("unused\n");
            check(input != NULL, "ID-limit input should open");
            if (input != NULL) {
                check(crud_add_record(&limit_head, input, capture) ==
                          CRUD_STATUS_ID_EXHAUSTED,
                      "adding beyond INT_MAX should be refused");
                fclose(input);
            }
            read_output(capture, output, sizeof(output));
            check(strstr(output, "ID range is exhausted") != NULL,
                  "exhausted ID range should be explained");
            check(limit_head == max_node && max_node->next == NULL,
                  "refused add must leave the list unchanged");
        }
        list_free(&limit_head);
    }

    {
        Record *long_head = NULL;
        Record *long_node;
        char long_input[608];

        memset(long_input, 'A', 600);
        long_input[600] = ' ';
        memcpy(long_input + 601, "beta", 4);
        long_input[605] = '\n';
        long_input[606] = '\0';

        check(reopen_capture(&capture), "long-input capture should reopen");
        input = make_input(long_input);
        check(input != NULL, "long-input file should open");
        if (input != NULL) {
            check(crud_add_record(&long_head, input, capture) == CRUD_STATUS_OK,
                  "text longer than the input buffer should be accepted");
            fclose(input);
        }
        long_node = long_head;
        check(long_node != NULL && long_node->id == 1 &&
                  long_node->next == NULL,
              "long input should create exactly one record");
        check(long_node != NULL && strlen(long_node->text) == 605,
              "long text must not be truncated");
        check(check_node(long_node, 1, long_node != NULL ? long_node->text : "",
                         600, 4, 2),
              "long text should be analyzed in full");
        check(long_node != NULL && long_node->text[599] == 'A' &&
                  long_node->text[600] == ' ' &&
                  strcmp(long_node->text + 601, "beta") == 0,
              "long text content and boundary should be preserved");
        list_free(&long_head);
    }

    list_free(&head);
    check(head == NULL, "list_free should clear the head pointer");
    fclose(capture);
    remove(CAPTURE_PATH);
    remove(INPUT_PATH);

    if (failures != 0) {
        fprintf(stderr, "%d test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("PASS: add tests\n");
    return EXIT_SUCCESS;
}

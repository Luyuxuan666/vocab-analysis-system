#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crud_ui.h"
#include "list.h"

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

    rewind(stream);
    length = fread(buffer, 1, capacity - 1, stream);
    buffer[length] = '\0';
    return (long)length;
}

int main(void)
{
    const char *capture_path = "build/test_crud_show_all.out";
    Record *head = NULL;
    Record *first;
    Record *second;
    FILE *capture;
    char output[4096];
    char *first_position;
    char *second_position;

    capture = fopen(capture_path, "w+b");
    check(capture != NULL, "temporary output stream should open");
    if (capture == NULL) {
        return 1;
    }

    check(crud_show_all(NULL, NULL) == -1,
          "show_all should reject a null output stream");

    check(crud_show_all(NULL, capture) == 0,
          "show_all should report zero records for an empty list");
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No records found. The list is empty.") != NULL,
          "empty list should produce an explicit message");

    first = record_create(7, "Hello World 123");
    second = record_create(20, "C language, 100% practice");
    check(first != NULL && second != NULL, "test records should be created");
    if (first == NULL || second == NULL) {
        record_destroy(first);
        record_destroy(second);
        fclose(capture);
        return 1;
    }

    first->upper_count = 2;
    first->lower_count = 8;
    first->word_count = 2;
    second->upper_count = 1;
    second->lower_count = 20;
    second->word_count = 4;

    check(list_append(&head, first) == 1, "first record should append");
    check(list_append(&head, second) == 1, "second record should append");

    rewind(capture);
    check(crud_show_all(head, capture) == 2,
          "show_all should return the number of displayed records");
    read_output(capture, output, sizeof(output));

    check(strstr(output, "Record List (total: 2)") != NULL,
          "show_all should print the total record count");
    check(strstr(output, "ID                 : 7") != NULL,
          "show_all should display the first record ID");
    check(strstr(output, "Text               : Hello World 123") != NULL,
          "show_all should display the original text without interpretation");
    check(strstr(output, "Text               : C language, 100% practice") != NULL,
          "show_all should display percent signs literally");
    check(strstr(output, "Uppercase letters  : 2") != NULL,
          "show_all should display the uppercase count");
    check(strstr(output, "Lowercase letters  : 20") != NULL,
          "show_all should display the lowercase count");
    check(strstr(output, "Words              : 4") != NULL,
          "show_all should display the word count");

    first_position = strstr(output, "Text               : Hello World 123");
    second_position = strstr(output, "Text               : C language, 100% practice");
    check(first_position != NULL && second_position != NULL &&
              first_position < second_position,
          "show_all should preserve the linked-list order");

    list_free(&head);
    check(head == NULL, "list_free should clear the head pointer");
    fclose(capture);
    remove(capture_path);

    if (failures != 0) {
        fprintf(stderr, "%d test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("PASS: show-all tests\n");
    return EXIT_SUCCESS;
}

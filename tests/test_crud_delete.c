#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crud_ui.h"
#include "list.h"

#define CAPTURE_PATH "build/test_crud_delete_capture.tmp"
#define INPUT_PATH "build/test_crud_delete_input.tmp"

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
    Record *alpha = record_create(3, "Alpha");
    Record *beta = record_create(7, "Beta");
    Record *gamma = record_create(10, "Gamma");

    if (alpha != NULL) {
        alpha->upper_count = 1;
        alpha->lower_count = 4;
        alpha->word_count = 1;
    }
    if (beta != NULL) {
        beta->upper_count = 1;
        beta->lower_count = 3;
        beta->word_count = 1;
    }
    if (gamma != NULL) {
        gamma->upper_count = 1;
        gamma->lower_count = 4;
        gamma->word_count = 1;
    }
    if (alpha == NULL || beta == NULL || gamma == NULL ||
        !list_append(&head, alpha) || !list_append(&head, beta) ||
        !list_append(&head, gamma)) {
        record_destroy(alpha);
        record_destroy(beta);
        record_destroy(gamma);
        return NULL;
    }
    return head;
}

static int has_ids(Record *head, const int *ids, int count)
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
    Record *head;
    Record *original_head;
    Record *original_find;
    FILE *capture;
    FILE *input;
    char output[16384];
    const int ids_three[] = {3, 7, 10};
    const int ids_after_middle[] = {3, 10};
    const int ids_after_head[] = {10};

    capture = fopen(CAPTURE_PATH, "w+b");
    check(capture != NULL, "output capture file should open");
    if (capture == NULL) {
        return 1;
    }

    check(crud_delete_by_id(NULL, NULL, NULL) ==
              CRUD_STATUS_INVALID_ARGUMENT,
          "delete should reject null pointers");
    head = NULL;
    input = make_input("unused\n");
    check(input != NULL, "invalid-argument input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_NOT_FOUND,
              "deleting from an empty list should return not found");
        check(crud_delete_by_id(NULL, input, capture) ==
                  CRUD_STATUS_INVALID_ARGUMENT,
              "delete should reject a null head pointer");
        check(crud_delete_by_id(&head, NULL, capture) ==
                  CRUD_STATUS_INVALID_ARGUMENT,
              "delete should reject a null input stream");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No records found. The list is empty.") != NULL,
          "empty list should produce an explicit message");
    check(head == NULL, "invalid or empty deletes must not create data");

    check(reopen_capture(&capture), "missing-ID capture should reopen");
    head = make_sample();
    check(head != NULL && has_ids(head, ids_three, 3),
          "sample list should contain IDs 3, 7, 10");
    original_head = head;
    original_find = list_find_by_id(head, 7);
    input = make_input("99\n");
    check(input != NULL, "missing-ID input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_NOT_FOUND,
              "an absent ID should return not found");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "No record found with ID 99.") != NULL,
          "missing delete should identify the requested ID");
    check(strstr(output, "Record to delete:") == NULL &&
              strstr(output, "Delete this record?") == NULL,
          "missing delete should stop before preview and confirmation");
    check(head == original_head && list_find_by_id(head, 7) == original_find &&
              has_ids(head, ids_three, 3),
          "missing delete must leave the list untouched");

    check(reopen_capture(&capture), "cancel capture should reopen");
    input = make_input("abc\n-1\n0\n");
    check(input != NULL, "cancel input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_CANCELLED,
              "zero should cancel deletion after malformed attempts");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(count_occurrences(output, "Invalid ID.") == 2,
          "each malformed delete ID should be reported and re-prompted");
    check(strstr(output, "Delete cancelled. No changes were made.") != NULL,
          "zero should print a clear cancellation message");
    check(strstr(output, "Record to delete:") == NULL,
          "cancelled ID entry should not show a delete preview");
    check(head == original_head && has_ids(head, ids_three, 3),
          "cancelling at ID entry must not change the list");

    check(reopen_capture(&capture), "decline capture should reopen");
    input = make_input("7\nn\n");
    check(input != NULL, "decline input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_CANCELLED,
              "answering n should cancel deletion");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Record to delete:") != NULL &&
              strstr(output, "ID                 : 7") != NULL &&
              strstr(output, "Text               : Beta") != NULL,
          "existing target should be previewed before confirmation");
    check(strstr(output, "Delete cancelled. No changes were made.") != NULL,
          "declining confirmation should be announced");
    check(strstr(output, "deleted successfully") == NULL,
          "declined deletion must not claim success");
    check(head == original_head && list_find_by_id(head, 7) == original_find &&
              has_ids(head, ids_three, 3),
          "declining confirmation must keep every node");

    check(reopen_capture(&capture), "invalid-confirmation capture should reopen");
    input = make_input("7\nmaybe\n\nY\n");
    check(input != NULL, "invalid-confirmation input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) == CRUD_STATUS_OK,
              "invalid confirmations should be rejected until a valid Y");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(count_occurrences(output, "Invalid confirmation.") == 2,
          "each malformed confirmation should produce one message");
    check(strstr(output, "Record with ID 7 was deleted successfully.") != NULL &&
              strstr(output, "Records remaining: 2.") != NULL,
          "confirmed deletion should report the target and remaining count");
    check(has_ids(head, ids_after_middle, 2) &&
              list_find_by_id(head, 7) == NULL,
          "deleting middle record should keep IDs 3 and 10 in order");
    check(head == original_head && head->id == 3 &&
              strcmp(head->text, "Alpha") == 0 &&
              head->next != NULL && head->next->id == 10 &&
              strcmp(head->next->text, "Gamma") == 0,
          "neighbors of the deleted node should remain intact");

    check(reopen_capture(&capture), "delete-head capture should reopen");
    input = make_input("3\nY\n");
    check(input != NULL, "delete-head input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) == CRUD_STATUS_OK,
              "uppercase Y should confirm deletion of the head");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Record with ID 3 was deleted successfully.") != NULL &&
              strstr(output, "Records remaining: 1.") != NULL,
          "head deletion should report one remaining record");
    check(has_ids(head, ids_after_head, 1) && head->id == 10 &&
              strcmp(head->text, "Gamma") == 0,
          "deleting the head should leave the former second node as head");

    check(reopen_capture(&capture), "delete-final capture should reopen");
    input = make_input("  10  \r\n y \r\n");
    check(input != NULL, "delete-final input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) == CRUD_STATUS_OK,
              "surrounding whitespace and CRLF should be accepted");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Records remaining: 0.") != NULL,
          "deleting the final node should report zero remaining");
    check(head == NULL && list_count(head) == 0,
          "deleting the only remaining node should empty the list");
    list_free(&head);

    check(reopen_capture(&capture), "EOF-at-ID capture should reopen");
    head = make_sample();
    check(head != NULL, "second sample list should be created");
    input = make_input("");
    check(input != NULL, "EOF-at-ID input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_INPUT_CLOSED,
              "EOF while entering an ID should be reported as input closed");
        fclose(input);
    }
    check(has_ids(head, ids_three, 3) && list_find_by_id(head, 7) != NULL,
          "EOF at ID prompt must not delete any record");

    check(reopen_capture(&capture), "EOF-at-confirmation capture should reopen");
    input = make_input("7\n");
    check(input != NULL, "EOF-at-confirmation input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_INPUT_CLOSED,
              "EOF at confirmation should be reported as input closed");
        fclose(input);
    }
    read_output(capture, output, sizeof(output));
    check(strstr(output, "Record to delete:") != NULL &&
              strstr(output, "deleted successfully") == NULL,
          "EOF at confirmation should return without reporting deletion");
    check(has_ids(head, ids_three, 3) && list_find_by_id(head, 7) != NULL,
          "EOF at confirmation must keep the previewed record");

    check(reopen_capture(&capture), "repeat-delete capture should reopen");
    input = make_input("7\ny\n");
    check(input != NULL, "repeat-delete input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) == CRUD_STATUS_OK,
              "first confirmed deletion should succeed");
        fclose(input);
    }
    check(reopen_capture(&capture), "second-delete capture should reopen");
    input = make_input("7\n");
    check(input != NULL, "second-delete input should open");
    if (input != NULL) {
        check(crud_delete_by_id(&head, input, capture) ==
                  CRUD_STATUS_NOT_FOUND,
              "deleting the same ID again should report not found");
        fclose(input);
    }
    check(has_ids(head, ids_after_middle, 2) &&
              list_find_by_id(head, 7) == NULL,
          "second delete must not remove another record");

    list_free(&head);
    check(head == NULL, "list_free should clear the final head pointer");
    fclose(capture);
    remove(CAPTURE_PATH);
    remove(INPUT_PATH);

    if (failures != 0) {
        fprintf(stderr, "%d test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }

    printf("PASS: delete tests\n");
    return EXIT_SUCCESS;
}

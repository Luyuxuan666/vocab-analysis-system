#include <stdio.h>
#include <limits.h>
#include <string.h>

#include "list.h"

static int add_new_record(Record **head, int id, const char *text)
{
    Record *node = record_create(id, text);

    if (node == NULL) {
        return 0;
    }
    if (!list_append(head, node)) {
        record_destroy(node);
        return 0;
    }
    return 1;
}

static void print_ids(const Record *head)
{
    const Record *current = head;

    printf("ids:");
    if (current == NULL) {
        printf(" (empty)");
    }
    while (current != NULL) {
        printf(" %d", current->id);
        current = current->next;
    }
    printf(" | count=%d\n", list_count(head));
}

static void test_set_text(void)
{
    Record *record = record_create(5, "Old text");
    int ok;

    printf("\n==== Safely replace text ====\n");
    if (record == NULL) {
        printf("Failed to create a record.\n");
        return;
    }

    printf("before: %s\n", record->text);
    ok = record_set_text(record, "A new, longer text!");
    printf("replace with longer text -> %d\n", ok);
    printf("after: %s\n", record->text);

    ok = record_set_text(record, "A");
    printf("replace with shorter text -> %d\n", ok);
    printf("after: %s\n", record->text);

    ok = record_set_text(record, "");
    printf("replace with empty text -> %d\n", ok);
    printf("empty text length: %lu\n", (unsigned long)strlen(record->text));

    ok = record_set_text(record, "Keep this");
    printf("set valid text -> %d\n", ok);
    ok = record_set_text(record, NULL);
    printf("replace with NULL -> %d, text kept: %s\n", ok, record->text);

    ok = record_set_text(NULL, "anything");
    printf("replace on NULL record -> %d\n", ok);

    record_destroy(record);
    printf("Record destroyed successfully.\n");
}

static void test_next_id(void)
{
    Record *head = NULL;
    int ids[] = {1, 2, 8};
    int result;
    int i;

    printf("\n==== Allocate next record id ====\n");
    result = list_next_id(head);
    printf("empty list -> %d\n", result);

    for (i = 0; i < 3; ++i) {
        if (!add_new_record(&head, ids[i], "test")) {
            printf("Failed to add a record.\n");
            list_free(&head);
            return;
        }
        result = list_next_id(head);
        printf("largest id=%d -> next id=%d\n", ids[i], result);
    }

    if (!add_new_record(&head, INT_MAX, "largest possible id")) {
        printf("Failed to add the largest-id record.\n");
        list_free(&head);
        return;
    }
    result = list_next_id(head);
    printf("largest id=INT_MAX -> next id=%d\n", result);

    list_free(&head);
}

int main(void)
{
    Record *head = NULL;
    int ids[] = {1, 2, 8, 10};
    int result;
    int i;

    result = list_delete_by_id(&head, 1);
    printf("delete from empty list -> %d\n", result);
    print_ids(head);

    for (i = 0; i < 4; ++i) {
        if (!add_new_record(&head, ids[i], "test")) {
            printf("Failed to add a record.\n");
            list_free(&head);
            return 1;
        }
    }
    printf("after inserts:\n");
    print_ids(head);

    result = list_delete_by_id(&head, 1);
    printf("delete head id=1 -> %d\n", result);
    print_ids(head);

    result = list_delete_by_id(&head, 8);
    printf("delete middle id=8 -> %d\n", result);
    print_ids(head);

    result = list_delete_by_id(&head, 10);
    printf("delete tail id=10 -> %d\n", result);
    print_ids(head);

    result = list_delete_by_id(&head, 99);
    printf("delete missing id=99 -> %d\n", result);
    print_ids(head);

    result = list_delete_by_id(&head, 2);
    printf("delete only node id=2 -> %d\n", result);
    print_ids(head);

    result = list_delete_by_id(&head, 2);
    printf("delete again id=2 -> %d\n", result);
    print_ids(head);

    list_free(&head);
    printf("after list_free: head is NULL: %s\n",
           head == NULL ? "yes" : "no");
    test_set_text();
    test_next_id();
    return 0;
}

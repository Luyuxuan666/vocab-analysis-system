#include <stdio.h>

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
    return 0;
}

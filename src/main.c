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

int main(void)
{
    Record *head = NULL;
    Record *found;
    Record *current;
    int ids[] = {1, 2, 8};
    const char *texts[] = {"Hello", "Linked list", "bye"};
    int i;

    for (i = 0; i < 3; ++i) {
        if (!add_new_record(&head, ids[i], texts[i])) {
            printf("Failed to add a record.\n");
            list_free(&head);
            return 1;
        }
    }

    printf("count after inserts = %d\n", list_count(head));

    for (i = 0; i < 4; ++i) {
        int wanted = (i < 3) ? ids[i] : 99;
        found = list_find_by_id(head, wanted);
        if (found != NULL) {
            printf("find %d -> %s\n", wanted, found->text);
        } else {
            printf("find %d -> not found\n", wanted);
        }
    }

    printf("order:");
    current = head;
    while (current != NULL) {
        printf(" %d", current->id);
        current = current->next;
    }
    printf("\n");

    list_free(&head);
    printf("count after free = %d\n", list_count(head));
    printf("head is NULL: %s\n", head == NULL ? "yes" : "no");
    return 0;
}

#include <stdio.h>

#include "list.h"

int main(void)
{
    Record *first = record_create(1, "Hello, world!");

    if (first == NULL) {
        printf("Failed to create the node.\n");
        return 1;
    }

    printf("id = %d\n", first->id);
    printf("text = %s\n", first->text);
    printf("upper = %d, lower = %d, words = %d\n",
           first->upper_count, first->lower_count, first->word_count);
    printf("next is NULL: %s\n", first->next == NULL ? "yes" : "no");

    record_destroy(first);
    first = NULL;
    printf("Node destroyed successfully.\n");
    return 0;
}

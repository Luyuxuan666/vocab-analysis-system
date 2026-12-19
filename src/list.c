#include "list.h"

#include <stdlib.h>
#include <string.h>

/* 为原始字符串申请一份独立副本。 */
static char *copy_string(const char *source)
{
    size_t length = strlen(source);
    char *copy = (char *)malloc(length + 1);

    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, source, length + 1);
    return copy;
}

Record *record_create(int id, const char *text)
{
    Record *node;

    if (id <= 0 || text == NULL) {
        return NULL;
    }

    node = (Record *)malloc(sizeof(Record));
    if (node == NULL) {
        return NULL;
    }

    node->text = copy_string(text);
    if (node->text == NULL) {
        free(node);
        return NULL;
    }

    node->id = id;
    node->upper_count = 0;
    node->lower_count = 0;
    node->word_count = 0;
    node->next = NULL;
    return node;
}

void record_destroy(Record *record)
{
    if (record == NULL) {
        return;
    }
    free(record->text);
    free(record);
}

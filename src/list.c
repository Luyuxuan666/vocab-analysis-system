#include "list.h"

#include <limits.h>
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

int record_set_text(Record *record, const char *new_text)
{
    char *replacement;

    if (record == NULL || new_text == NULL) {
        return 0;
    }
    replacement = copy_string(new_text);
    if (replacement == NULL) {
        return 0;
    }
    free(record->text);
    record->text = replacement;
    return 1;
}

void record_destroy(Record *record)
{
    if (record == NULL) {
        return;
    }
    free(record->text);
    free(record);
}

int list_append(Record **head, Record *node)
{
    Record *tail;

    if (head == NULL || node == NULL) {
        return 0;
    }
    node->next = NULL;
    if (*head == NULL) {
        *head = node;
        return 1;
    }
    tail = *head;
    while (tail->next != NULL) {
        tail = tail->next;
    }
    tail->next = node;
    return 1;
}

Record *list_find_by_id(Record *head, int id)
{
    Record *current = head;

    while (current != NULL) {
        if (current->id == id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

int list_count(const Record *head)
{
    int count = 0;
    const Record *current = head;

    while (current != NULL) {
        ++count;
        current = current->next;
    }
    return count;
}

void list_free(Record **head)
{
    Record *current;
    Record *next;

    if (head == NULL) {
        return;
    }
    current = *head;
    while (current != NULL) {
        next = current->next;
        record_destroy(current);
        current = next;
    }
    *head = NULL;
}

int list_delete_by_id(Record **head, int id)
{
    Record **link;
    Record *target;

    if (head == NULL) {
        return 0;
    }
    link = head;
    while (*link != NULL) {
        if ((*link)->id == id) {
            target = *link;
            *link = target->next;
            target->next = NULL;
            record_destroy(target);
            return 1;
        }
        link = &((*link)->next);
    }
    return 0;
}

int list_next_id(const Record *head)
{
    int largest = 0;
    const Record *current = head;

    while (current != NULL) {
        if (current->id > largest) {
            largest = current->id;
        }
        current = current->next;
    }
    if (largest == INT_MAX) {
        return -1;
    }
    return largest + 1;
}

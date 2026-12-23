#include "crud_ui.h"

#include <stddef.h>

#include "list.h"

void crud_print_record(FILE *out, const Record *record)
{
    if (out == NULL || record == NULL) {
        return;
    }

    fprintf(out, "  ID                 : %d\n", record->id);
    fprintf(out, "  Text               : %s\n",
            record->text != NULL ? record->text : "(null)");
    fprintf(out, "  Uppercase letters  : %d\n", record->upper_count);
    fprintf(out, "  Lowercase letters  : %d\n", record->lower_count);
    fprintf(out, "  Words              : %d\n", record->word_count);
}

int crud_show_all(const Record *head, FILE *out)
{
    const Record *current;
    int count = 0;

    if (out == NULL) {
        return -1;
    }

    if (head == NULL) {
        fprintf(out, "\nNo records found. The list is empty.\n");
        return 0;
    }

    fprintf(out, "\n---------------- Record List (total: %d) ----------------\n",
            list_count(head));
    for (current = head; current != NULL; current = current->next) {
        ++count;
        fprintf(out, "\nRecord %d:\n", count);
        crud_print_record(out, current);
    }
    fprintf(out, "----------------------------------------------------------\n");
    return count;
}

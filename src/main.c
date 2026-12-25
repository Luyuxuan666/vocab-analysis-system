#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "crud_ui.h"
#include "file_io.h"
#include "list.h"
#include "stats.h"
#include "text_analysis.h"

#define INPUT_BUFFER_SIZE 128

static void print_menu(int record_count)
{
    printf("\n================ WORD STATISTICS MANAGER ================\n");
    printf(" Records in memory: %d\n", record_count);
    printf("---------------------------------------------------------\n");
    printf("  1. Load records from a file\n");
    printf("  2. Display all records\n");
    printf("  3. Query a record by ID\n");
    printf("  4. Add a text record\n");
    printf("  5. Delete a record by ID\n");
    printf("  6. Modify a record's text\n");
    printf("  7. Sort records\n");
    printf("  8. Show statistics summary\n");
    printf("  9. Analyze an arbitrary line\n");
    printf(" 10. Save records to a file\n");
    printf("  0. Exit\n");
    printf("=========================================================\n");
}

/*
 * 读取并严格解析菜单编号。
 * 返回1：成功，结果存入 *choice；返回0：输入结束；返回-1：输入非法。
 */
static int read_menu_choice(int *choice)
{
    char buffer[INPUT_BUFFER_SIZE];
    char *start;
    char *end;
    char *tail;
    int value = 0;

    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return 0;
    }

    /* 一行太长时丢弃本行剩余字符，整行按非法输入处理。 */
    if (strchr(buffer, '\n') == NULL && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        return -1;
    }

    start = buffer;
    while (*start != '\0' && isspace((unsigned char)*start)) {
        ++start;
    }
    if (*start == '\0') {
        return -1;
    }

    end = start;
    while (*end != '\0' && !isspace((unsigned char)*end)) {
        if (*end < '0' || *end > '9') {
            return -1;
        }
        value = value * 10 + (*end - '0');
        if (value > 10) {
            return -1;
        }
        ++end;
    }

    tail = end;
    while (*tail != '\0' && isspace((unsigned char)*tail)) {
        ++tail;
    }
    if (*tail != '\0') {
        return -1;
    }

    *choice = value;
    return 1;
}

int main(void)
{
    Record *head = NULL;
    int running = 1;

    printf("Word Statistics Manager\n");

    while (running) {
        int choice = -1;
        int status;

        print_menu(list_count(head));
        printf("Enter your choice: ");
        fflush(stdout);

        status = read_menu_choice(&choice);
        if (status == 0) {
            printf("\nInput closed. Exiting.\n");
            break;
        }
        if (status < 0) {
            printf("Invalid choice. Please enter a whole number from 0 to 10.\n");
            continue;
        }

        switch (choice) {
            case 0:
                running = 0;
                break;
            case 1: {
                FileIoStatus load_status =
                    file_load_command(&head, stdin, stdout);

                if (load_status == FILE_IO_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            case 10:
                if (file_save_command(head, stdin, stdout)
                    == FILE_IO_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            case 2:
                (void)crud_show_all(head, stdout);
                break;
            case 3: {
                CrudStatus query_status = crud_query_by_id(head, stdin, stdout);

                if (query_status == CRUD_STATUS_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            case 4: {
                CrudStatus add_status = crud_add_record(&head, stdin, stdout);

                if (add_status == CRUD_STATUS_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            case 5: {
                CrudStatus delete_status =
                    crud_delete_by_id(&head, stdin, stdout);

                if (delete_status == CRUD_STATUS_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            case 6: {
                CrudStatus modify_status =
                    crud_modify_record(head, stdin, stdout);

                if (modify_status == CRUD_STATUS_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            case 7: {
                StatsCommandStatus sort_status =
                    stats_command_sort(&head, stdin, stdout);

                if (sort_status == STATS_COMMAND_STATUS_OK) {
                    (void)crud_show_all(head, stdout);
                } else if (sort_status == STATS_COMMAND_STATUS_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            case 8:
                (void)stats_command_summary(head, stdout);
                break;
            case 9: {
                TextAnalysisStatus analysis_status =
                    text_analysis_command(stdin, stdout);

                if (analysis_status == TEXT_ANALYSIS_STATUS_INPUT_CLOSED) {
                    printf("\nInput closed. Exiting.\n");
                    running = 0;
                }
                break;
            }
            default:
                printf("Invalid choice.\n");
                break;
        }
    }

    list_free(&head);
    printf("Program ended.\n");
    return 0;
}

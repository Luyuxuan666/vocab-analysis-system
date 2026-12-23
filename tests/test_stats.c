#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "list.h"
#include "stats.h"
#include "text_analysis.h"

static int failures = 0;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static Record *make_node(int id, int upper, int lower, int words)
{
    char label[32];
    Record *node;

    sprintf(label, "text-%d", id);
    node = record_create(id, label);
    if (node == NULL) {
        check(0, "test node should be allocated");
        return NULL;
    }
    node->upper_count = upper;
    node->lower_count = lower;
    node->word_count = words;
    return node;
}

static void append_checked(Record **head, Record *node)
{
    if (node != NULL) {
        check(list_append(head, node) == 1, "test node should be appended");
    }
}

static void check_order(const Record *head, const int *expected, size_t count,
                        const char *message)
{
    const Record *current = head;
    size_t index = 0;
    int okay = 1;

    while (current != NULL && index < count) {
        if (current->id != expected[index]) {
            okay = 0;
        }
        current = current->next;
        ++index;
    }
    check(okay && index == count && current == NULL, message);
}

static void check_node_identity(const Record *head, const char *message)
{
    const Record *current;
    int okay = 1;

    for (current = head; current != NULL; current = current->next) {
        char expected[32];

        sprintf(expected, "text-%d", current->id);
        if (current->text == NULL || strcmp(current->text, expected) != 0) {
            okay = 0;
        }
    }
    check(okay, message);
}

static Record *build_sort_fixture(void)
{
    static const int ids[] = {5, 2, 9, 1, 7, 3};
    static const int upper[] = {2, 3, 2, 0, 3, 1};
    static const int lower[] = {10, 4, 8, 4, 4, 10};
    static const int words[] = {4, 2, 5, 2, 3, 2};
    Record *head = NULL;
    size_t index;

    for (index = 0; index < sizeof(ids) / sizeof(ids[0]); ++index) {
        append_checked(&head, make_node(ids[index], upper[index],
                                        lower[index], words[index]));
    }
    return head;
}

static Record *build_summary_fixture(void)
{
    static const struct {
        int id;
        int upper;
        int lower;
        int words;
    } rows[] = {
        {1, 3, 19, 6},
        {2, 5, 12, 4},
        {3, 0, 0, 0},
        {4, 1, 29, 9},
        {5, 7, 6, 6},
        {6, 0, 0, 0},
        {8, 1, 26, 5}
    };
    Record *head = NULL;
    size_t index;

    for (index = 0; index < sizeof(rows) / sizeof(rows[0]); ++index) {
        append_checked(&head, make_node(rows[index].id, rows[index].upper,
                                        rows[index].lower, rows[index].words));
    }
    return head;
}

static char *read_capture(FILE *stream)
{
    long size;
    size_t got;
    char *text;

    fflush(stream);
    if (fseek(stream, 0L, SEEK_END) != 0) {
        return NULL;
    }
    size = ftell(stream);
    if (size < 0) {
        return NULL;
    }
    rewind(stream);
    text = (char *)malloc((size_t)size + 1);
    if (text == NULL) {
        return NULL;
    }
    got = fread(text, 1, (size_t)size, stream);
    if (got != (size_t)size) {
        free(text);
        return NULL;
    }
    text[got] = '\0';
    return text;
}

static void test_summary_compute(void)
{
    Record *head;
    Record *first;
    Record *second;
    SummaryStats summary;

    stats_compute(NULL, &summary);
    check(summary.record_count == 0 && summary.total_upper == 0 &&
              summary.total_lower == 0 && summary.total_letters == 0 &&
              summary.total_words == 0 && summary.average_words == 0.0 &&
              summary.max_words == 0 && summary.max_words_id == 0,
          "empty list should produce an all-zero summary");

    head = build_summary_fixture();
    stats_compute(head, &summary);
    check(summary.record_count == 7, "summary should count seven records");
    check(summary.total_upper == 17, "summary should total uppercase letters");
    check(summary.total_lower == 92, "summary should total lowercase letters");
    check(summary.total_letters == 109, "total letters should be upper plus lower");
    check(summary.total_words == 30, "summary should total words");
    check(summary.average_words > 4.2857 &&
              summary.average_words < 4.2858,
          "summary should compute average words per record");
    check(summary.max_words == 9 && summary.max_words_id == 4,
          "summary should find the record with the most words");
    list_free(&head);

    first = make_node(10, 0, 0, 5);
    second = make_node(11, 0, 0, 5);
    head = NULL;
    append_checked(&head, first);
    append_checked(&head, second);
    stats_compute(head, &summary);
    check(summary.max_words_id == 10,
          "ties for most words should keep the first record in list order");
    list_free(&head);

    first = make_node(21, 0, 0, 0);
    second = make_node(22, INT_MAX, INT_MAX, INT_MAX);
    head = NULL;
    append_checked(&head, first);
    append_checked(&head, second);
    stats_compute(head, &summary);
    check(summary.record_count == 2 &&
              summary.total_upper == (long long)INT_MAX &&
              summary.total_lower == (long long)INT_MAX &&
              summary.total_letters == 2LL * (long long)INT_MAX &&
              summary.total_words == (long long)INT_MAX,
          "summary accumulators should not overflow at the int boundary");
    check(summary.max_words_id == 22 && summary.max_words == INT_MAX,
          "self-check: extreme word count should be reported");
    list_free(&head);

    stats_compute(NULL, NULL);
    check(1, "NULL summary output should be ignored safely");
}

static void test_summary_command(void)
{
    Record *head = build_summary_fixture();
    FILE *out = tmpfile();
    char *text;

    check(stats_command_summary(head, NULL) == -1,
          "summary command should reject a NULL output stream");
    check(stats_command_summary(NULL, out) == 0,
          "summary command should report an empty list separately");
    if (out != NULL) {
        text = read_capture(out);
        check(text != NULL &&
                  strstr(text, "No records. Statistics unavailable.") != NULL,
              "empty summary should print an explanatory message");
        free(text);

        fclose(out);
        out = tmpfile();
    }
    check(out != NULL, "summary output capture should open");
    if (out != NULL) {
        check(stats_command_summary(head, out) == 1,
              "summary command should succeed for a non-empty list");
        text = read_capture(out);
        check(text != NULL, "summary output should be readable");
        if (text != NULL) {
            check(strstr(text, "Records: 7\n") != NULL,
                  "summary should print the record count");
            check(strstr(text, "Total uppercase letters: 17\n") != NULL,
                  "summary should print the uppercase total");
            check(strstr(text, "Total lowercase letters: 92\n") != NULL,
                  "summary should print the lowercase total");
            check(strstr(text, "Total letters: 109\n") != NULL,
                  "summary should print the combined letter total");
            check(strstr(text, "Total words: 30\n") != NULL,
                  "summary should print the word total");
            check(strstr(text, "Average words per record: 4.29\n") != NULL,
                  "summary should print the average rounded to two decimals");
            check(strstr(text,
                         "Record with the most words: #4 (9 words)\n") != NULL,
                  "summary should identify the record with most words");
            free(text);
        }
        fclose(out);
    }
    list_free(&head);
}

static void run_sort_expectation(StatsSortField field, int ascending,
                                 const int *expected, size_t count,
                                 const char *message)
{
    Record *head = build_sort_fixture();

    check(list_count(head) == 6, "sort fixture should contain six records");
    check(stats_sort_records(&head, field, ascending) == 1,
          "valid sort request should succeed");
    check_order(head, expected, count, message);
    check_node_identity(head, "sort must keep each node's text with its ID");
    check(list_count(head) == 6, "sort must not lose or duplicate nodes");
    list_free(&head);
}

static void test_sort_algorithm(void)
{
    static const int id_asc[] = {1, 2, 3, 5, 7, 9};
    static const int id_desc[] = {9, 7, 5, 3, 2, 1};
    static const int upper_asc[] = {1, 3, 5, 9, 2, 7};
    static const int upper_desc[] = {2, 7, 5, 9, 3, 1};
    static const int lower_asc[] = {2, 1, 7, 9, 5, 3};
    static const int lower_desc[] = {5, 3, 9, 2, 1, 7};
    static const int words_asc[] = {2, 1, 3, 7, 5, 9};
    static const int words_desc[] = {9, 5, 7, 2, 1, 3};
    Record *head;
    Record *single;

    run_sort_expectation(STATS_SORT_BY_ID, 1, id_asc, 6,
                         "ID ascending should compare numeric values");
    run_sort_expectation(STATS_SORT_BY_ID, 0, id_desc, 6,
                         "ID descending should compare numeric values");
    run_sort_expectation(STATS_SORT_BY_UPPER, 1, upper_asc, 6,
                         "uppercase ascending should keep tied nodes stable");
    run_sort_expectation(STATS_SORT_BY_UPPER, 0, upper_desc, 6,
                         "uppercase descending should keep tied nodes stable");
    run_sort_expectation(STATS_SORT_BY_LOWER, 1, lower_asc, 6,
                         "lowercase ascending should keep tied nodes stable");
    run_sort_expectation(STATS_SORT_BY_LOWER, 0, lower_desc, 6,
                         "lowercase descending should keep tied nodes stable");
    run_sort_expectation(STATS_SORT_BY_WORDS, 1, words_asc, 6,
                         "word ascending should keep tied nodes stable");
    run_sort_expectation(STATS_SORT_BY_WORDS, 0, words_desc, 6,
                         "word descending should keep tied nodes stable");

    head = NULL;
    check(stats_sort_records(&head, STATS_SORT_BY_ID, 1) == 1 && head == NULL,
          "sorting an empty list should be a successful no-op");
    single = make_node(42, 1, 2, 3);
    head = single;
    check(stats_sort_records(&head, STATS_SORT_BY_WORDS, 1) == 1 &&
              head == single && single->next == NULL,
          "sorting a single-node list should keep that node");
    list_free(&head);

    head = build_sort_fixture();
    check(stats_sort_records(&head, (StatsSortField)9, 1) == 0,
          "invalid sort field should be rejected");
    check_order(head, (const int[]){5, 2, 9, 1, 7, 3}, 6,
                "invalid field must leave list order unchanged");
    check(stats_sort_records(NULL, STATS_SORT_BY_ID, 1) == 0,
          "NULL head pointer should be rejected");
    list_free(&head);
}

static StatsCommandStatus run_sort_command(Record **head, const char *input,
                                            char **captured)
{
    FILE *in = tmpfile();
    FILE *out = tmpfile();
    StatsCommandStatus status;

    *captured = NULL;
    if (in == NULL || out == NULL) {
        if (in != NULL) {
            fclose(in);
        }
        if (out != NULL) {
            fclose(out);
        }
        return STATS_COMMAND_STATUS_INVALID_ARGUMENT;
    }

    fputs(input, in);
    rewind(in);
    status = stats_command_sort(head, in, out);
    *captured = read_capture(out);
    fclose(in);
    fclose(out);
    return status;
}

static void test_sort_command(void)
{
    static const int original[] = {5, 2, 9, 1, 7, 3};
    static const int words_desc[] = {9, 5, 7, 2, 1, 3};
    static const int words_asc[] = {2, 1, 3, 7, 5, 9};
    static const int upper_asc[] = {1, 3, 5, 9, 2, 7};
    Record *head;
    Record *single;
    FILE *dummy_in;
    FILE *dummy_out;
    StatsCommandStatus status;
    char *output;
    char long_input[300];
    size_t index;

    dummy_in = tmpfile();
    dummy_out = tmpfile();
    check(stats_command_sort(NULL, dummy_in, dummy_out) ==
              STATS_COMMAND_STATUS_INVALID_ARGUMENT,
          "sort command should reject a NULL head pointer");
    if (dummy_in != NULL && dummy_out != NULL) {
        check(stats_command_sort(&head, NULL, dummy_out) ==
                  STATS_COMMAND_STATUS_INVALID_ARGUMENT,
              "sort command should reject a NULL input stream");
        check(stats_command_sort(&head, dummy_in, NULL) ==
                  STATS_COMMAND_STATUS_INVALID_ARGUMENT,
              "sort command should reject a NULL output stream");
    }
    if (dummy_in != NULL) {
        fclose(dummy_in);
    }
    if (dummy_out != NULL) {
        fclose(dummy_out);
    }

    head = NULL;
    status = run_sort_command(&head, "", &output);
    check(status == STATS_COMMAND_STATUS_CANCELLED && head == NULL &&
              output != NULL &&
              strstr(output, "No records to sort.") != NULL,
          "empty list should report that there is nothing to sort");
    free(output);

    head = build_sort_fixture();
    status = run_sort_command(&head, "2\nD\n", &output);
    check(status == STATS_COMMAND_STATUS_OK, "word-count descending should succeed");
    check_order(head, words_desc, 6,
                "command option 2, D should sort by words descending");
    check(output != NULL &&
              strstr(output, "Records sorted successfully.\n") != NULL,
          "successful sort should print a success message");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, "2\n\n", &output);
    check(status == STATS_COMMAND_STATUS_OK,
          "empty direction should choose the default ascending order");
    check_order(head, words_asc, 6,
                "empty direction should sort words ascending");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, " 3 \r\n a \r\n", &output);
    check(status == STATS_COMMAND_STATUS_OK,
          "surrounding whitespace and CRLF should be accepted");
    check_order(head, upper_asc, 6,
                "command option 3, a should sort by uppercase count ascending");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, "0\n", &output);
    check(status == STATS_COMMAND_STATUS_CANCELLED &&
              output != NULL && strstr(output, "Sort cancelled.") != NULL,
          "option 0 should cancel sorting");
    check_order(head, original, 6, "cancel must leave order unchanged");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, "9\n", &output);
    check(status == STATS_COMMAND_STATUS_CANCELLED &&
              output != NULL &&
              strstr(output, "Invalid sort field. Sort cancelled.") != NULL,
          "invalid field should cancel with a clear message");
    check_order(head, original, 6, "invalid field must leave order unchanged");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, "2\nsideways\n", &output);
    check(status == STATS_COMMAND_STATUS_CANCELLED &&
              output != NULL &&
              strstr(output, "Invalid sort order. Sort cancelled.") != NULL,
          "invalid direction should cancel with a clear message");
    check_order(head, original, 6, "invalid direction must leave order unchanged");
    free(output);
    list_free(&head);

    memset(long_input, 'x', 250);
    long_input[250] = '\n';
    long_input[251] = '\0';
    head = build_sort_fixture();
    status = run_sort_command(&head, long_input, &output);
    check(status == STATS_COMMAND_STATUS_CANCELLED &&
              output != NULL &&
              strstr(output, "Invalid sort field. Sort cancelled.") != NULL,
          "overlong field option should be rejected without changing data");
    check_order(head, original, 6,
                "overlong field must leave list order unchanged");
    free(output);
    list_free(&head);

    long_input[0] = '2';
    long_input[1] = '\n';
    for (index = 0; index < 250; ++index) {
        long_input[2 + index] = 'x';
    }
    long_input[252] = '\n';
    long_input[253] = '\0';
    head = build_sort_fixture();
    status = run_sort_command(&head, long_input, &output);
    check(status == STATS_COMMAND_STATUS_CANCELLED &&
              output != NULL &&
              strstr(output, "Invalid sort order. Sort cancelled.") != NULL,
          "overlong direction should be rejected without changing data");
    check_order(head, original, 6,
                "overlong direction must leave list order unchanged");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, "", &output);
    check(status == STATS_COMMAND_STATUS_INPUT_CLOSED &&
              output != NULL &&
              strstr(output, "Input closed; sort cancelled.") != NULL,
          "EOF at field prompt should cancel safely");
    check_order(head, original, 6, "EOF at field prompt must not reorder nodes");
    free(output);
    list_free(&head);

    head = build_sort_fixture();
    status = run_sort_command(&head, "2\n", &output);
    check(status == STATS_COMMAND_STATUS_INPUT_CLOSED &&
              output != NULL &&
              strstr(output, "Input closed; sort cancelled.") != NULL,
          "EOF at direction prompt should cancel safely");
    check_order(head, original, 6, "EOF at order prompt must not reorder nodes");
    free(output);
    list_free(&head);

    single = make_node(7, 0, 0, 0);
    head = single;
    status = run_sort_command(&head, "1\nA\n", &output);
    check(status == STATS_COMMAND_STATUS_OK && head == single &&
              single->next == NULL,
          "single record should remain intact after an interactive sort");
    free(output);
    list_free(&head);
}

int main(void)
{
    test_summary_compute();
    test_summary_command();
    test_sort_algorithm();
    test_sort_command();

    if (failures != 0) {
        fprintf(stderr, "%d statistics test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }
    printf("PASS: statistics and stable-sort tests\n");
    return EXIT_SUCCESS;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "text_analysis.h"

static int failures = 0;

static void check(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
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

static TextAnalysisStatus run_command(const char *input, char **captured)
{
    FILE *in = tmpfile();
    FILE *out = tmpfile();
    TextAnalysisStatus status;

    *captured = NULL;
    if (in == NULL || out == NULL) {
        if (in != NULL) {
            fclose(in);
        }
        if (out != NULL) {
            fclose(out);
        }
        return TEXT_ANALYSIS_STATUS_INVALID_ARGUMENT;
    }

    fputs(input, in);
    rewind(in);
    status = text_analysis_command(in, out);
    *captured = read_capture(out);
    fclose(in);
    fclose(out);
    return status;
}

static void test_metrics(void)
{
    static const struct {
        const char *text;
        int upper;
        int lower;
        int words;
    } cases[] = {
        {"", 0, 0, 0},
        {"Hello, world! I am learning C.", 3, 19, 6},
        {"UPPER and lower 123, plus 中文!", 5, 12, 4},
        {"don't STOP_123abc 中国ＡＢＣ", 4, 7, 4},
        {"state-of-the-art", 0, 13, 4},
        {"abc123def", 0, 6, 2},
        {"你好，世界！123 ---", 0, 0, 0},
        {"ＡＢＣ１２３", 0, 0, 0},
        {"  \t\r\n", 0, 0, 0},
        {"abcXYZ", 3, 3, 1},
        {"Z", 1, 0, 1},
        {"m", 0, 1, 1}
    };
    TextMetrics metrics;
    size_t index;

    metrics = text_analyze(NULL);
    check(metrics.upper_count == 0 && metrics.lower_count == 0 &&
              metrics.word_count == 0,
          "NULL text should produce zero metrics");

    for (index = 0; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        metrics = text_analyze(cases[index].text);
        check(metrics.upper_count == cases[index].upper &&
                  metrics.lower_count == cases[index].lower &&
                  metrics.word_count == cases[index].words,
              cases[index].text);
        check(text_count_upper(cases[index].text) == cases[index].upper,
              "text_count_upper should use the same rule");
        check(text_count_lower(cases[index].text) == cases[index].lower,
              "text_count_lower should use the same rule");
        check(text_count_words(cases[index].text) == cases[index].words,
              "text_count_words should use the same rule");
    }
}

static void test_swap_case(void)
{
    const char *original = "Hello, 世界! I have 2 books. ＡＢＣ";
    const char *expected = "hELLO, 世界! i HAVE 2 BOOKS. ＡＢＣ";
    const char *source_copy = "Hello, 世界! I have 2 books. ＡＢＣ";
    char source[sizeof("Hello, 世界! I have 2 books. ＡＢＣ")];
    char *converted;
    char *empty_copy;

    strcpy(source, source_copy);
    converted = text_swap_case_copy(source);
    check(converted != NULL, "mixed line should convert successfully");
    if (converted != NULL) {
        check(strcmp(converted, expected) == 0,
              "only ASCII letters should swap case");
        free(converted);
    }
    check(strcmp(source, original) == 0,
          "conversion must not modify the original string");

    converted = text_swap_case_copy("don't STOP_123abc");
    check(converted != NULL && strcmp(converted, "DON'T stop_123ABC") == 0,
          "apostrophes, underscores and digits should stay unchanged");
    free(converted);

    check(text_swap_case_copy(NULL) == NULL,
          "NULL input should not be converted");

    empty_copy = text_swap_case_copy("");
    check(empty_copy != NULL && empty_copy[0] == '\0',
          "empty string should produce an allocated empty string");
    free(empty_copy);
}

static void test_recompute(void)
{
    Record record;

    record.id = 1;
    record.text = "Hello, 世界! I have 2 books.";
    record.upper_count = -1;
    record.lower_count = -1;
    record.word_count = -1;
    record.next = NULL;
    record_recompute(&record);
    check(record.upper_count == 2 && record.lower_count == 13 &&
              record.word_count == 4,
          "record_recompute should update all three fields");

    record.text = "";
    record.upper_count = 7;
    record.lower_count = 8;
    record.word_count = 9;
    record_recompute(&record);
    check(record.upper_count == 0 && record.lower_count == 0 &&
              record.word_count == 0,
          "empty text should reset metrics to zero");

    record.text = NULL;
    record.upper_count = 5;
    record.lower_count = 5;
    record.word_count = 5;
    record_recompute(&record);
    check(record.upper_count == 0 && record.lower_count == 0 &&
              record.word_count == 0,
          "NULL record text should reset metrics to zero");

    record_recompute(NULL);
    check(1, "NULL record should be ignored safely");
}

static void test_analysis_command(void)
{
    const char *input =
        "Hello, 世界! I have 2 books.\n";
    char *output = NULL;
    TextAnalysisStatus status;

    check(text_analysis_command(NULL, stdout) ==
              TEXT_ANALYSIS_STATUS_INVALID_ARGUMENT,
          "NULL input stream should be rejected");
    check(text_analysis_command(stdin, NULL) ==
              TEXT_ANALYSIS_STATUS_INVALID_ARGUMENT,
          "NULL output stream should be rejected");

    status = run_command(input, &output);
    check(status == TEXT_ANALYSIS_STATUS_OK, "mixed line should be analyzed");
    check(output != NULL, "analysis output should be captured");
    if (output != NULL) {
        check(strstr(output, "Uppercase letters (A-Z): 2\n") != NULL,
              "command should print the uppercase count");
        check(strstr(output, "Lowercase letters (a-z): 13\n") != NULL,
              "command should print the lowercase count");
        check(strstr(output, "Words (runs of ASCII letters): 4\n") != NULL,
              "command should print the word count");
        check(strstr(output,
                     "Swap-case output: hELLO, 世界! i HAVE 2 BOOKS.\n") != NULL,
              "command should print the converted line");
        free(output);
    }

    status = run_command("\n", &output);
    check(status == TEXT_ANALYSIS_STATUS_OK,
          "an empty line is a valid input record");
    if (output != NULL) {
        check(strstr(output, "Uppercase letters (A-Z): 0\n") != NULL &&
                  strstr(output, "Lowercase letters (a-z): 0\n") != NULL &&
                  strstr(output, "Words (runs of ASCII letters): 0\n") != NULL &&
                  strstr(output, "Swap-case output: \n") != NULL,
              "empty line should report zero metrics and empty conversion");
        free(output);
    }

    status = run_command("ABC xyz\r\n", &output);
    check(status == TEXT_ANALYSIS_STATUS_OK && output != NULL,
          "CRLF line should be accepted");
    if (output != NULL) {
        check(strstr(output, "Uppercase letters (A-Z): 3\n") != NULL &&
                  strstr(output, "Lowercase letters (a-z): 3\n") != NULL &&
                  strstr(output, "Words (runs of ASCII letters): 2\n") != NULL &&
                  strstr(output, "Swap-case output: abc XYZ\n") != NULL,
              "trailing carriage return must not be counted as text");
        free(output);
    }

    status = run_command("abc XYZ", &output);
    check(status == TEXT_ANALYSIS_STATUS_OK && output != NULL &&
              strstr(output, "Swap-case output: ABC xyz\n") != NULL,
          "last line without a newline should still be analyzed");
    free(output);

    status = run_command("", &output);
    check(status == TEXT_ANALYSIS_STATUS_INPUT_CLOSED,
          "immediate EOF should be reported as input closed");
    if (output != NULL) {
        check(strstr(output, "Input closed; analysis cancelled.") != NULL,
              "EOF should print a clear cancellation message");
        free(output);
    }
}

static void test_long_line(void)
{
    const size_t letters = 5000;
    char *input;
    char *output = NULL;
    char *converted;
    size_t index;
    int all_upper = 1;
    TextAnalysisStatus status;

    input = (char *)malloc(letters + 4);
    check(input != NULL, "long input fixture should be allocated");
    if (input == NULL) {
        return;
    }
    memset(input, 'a', letters);
    input[letters] = ' ';
    input[letters + 1] = 'Z';
    input[letters + 2] = '\n';
    input[letters + 3] = '\0';

    status = run_command(input, &output);
    check(status == TEXT_ANALYSIS_STATUS_OK && output != NULL,
          "5002-character line should be analyzed without truncation");
    if (output != NULL) {
        check(strstr(output, "Uppercase letters (A-Z): 1\n") != NULL,
              "long line should have one uppercase letter");
        check(strstr(output, "Lowercase letters (a-z): 5000\n") != NULL,
              "long line should have 5000 lowercase letters");
        check(strstr(output, "Words (runs of ASCII letters): 2\n") != NULL,
              "long line should have two words");
        converted = strstr(output, "Swap-case output: ");
        check(converted != NULL, "long line should include converted output");
        if (converted != NULL) {
            converted += strlen("Swap-case output: ");
            for (index = 0; index < letters; ++index) {
                if (converted[index] != 'A') {
                    all_upper = 0;
                    break;
                }
            }
            check(all_upper && converted[letters] == ' ' &&
                      converted[letters + 1] == 'z' &&
                      converted[letters + 2] == '\n' &&
                      converted[letters + 3] == '\0',
                  "all bytes of the long converted line should be intact");
        }
        free(output);
    }
    free(input);
}

int main(void)
{
    test_metrics();
    test_swap_case();
    test_recompute();
    test_analysis_command();
    test_long_line();

    if (failures != 0) {
        fprintf(stderr, "%d text-analysis test assertion(s) failed.\n", failures);
        return EXIT_FAILURE;
    }
    printf("PASS: text analysis tests\n");
    return EXIT_SUCCESS;
}

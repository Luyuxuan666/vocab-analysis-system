#include "text_analysis.h"

#include <stdlib.h>
#include <string.h>

#define ASCII_CASE_DISTANCE ('a' - 'A')
#define INITIAL_LINE_CAPACITY 128u

static int is_ascii_upper(unsigned char ch)
{
    return ch >= (unsigned char)'A' && ch <= (unsigned char)'Z';
}

static int is_ascii_lower(unsigned char ch)
{
    return ch >= (unsigned char)'a' && ch <= (unsigned char)'z';
}

TextMetrics text_analyze(const char *text)
{
    TextMetrics result;
    const unsigned char *cursor;
    int inside_word = 0;

    result.upper_count = 0;
    result.lower_count = 0;
    result.word_count = 0;
    if (text == NULL) {
        return result;
    }

    cursor = (const unsigned char *)text;
    while (*cursor != '\0') {
        int is_letter;

        if (is_ascii_upper(*cursor)) {
            ++result.upper_count;
            is_letter = 1;
        } else if (is_ascii_lower(*cursor)) {
            ++result.lower_count;
            is_letter = 1;
        } else {
            is_letter = 0;
        }

        if (is_letter) {
            if (!inside_word) {
                ++result.word_count;
                inside_word = 1;
            }
        } else {
            inside_word = 0;
        }
        ++cursor;
    }
    return result;
}

int text_count_upper(const char *text)
{
    return text_analyze(text).upper_count;
}

int text_count_lower(const char *text)
{
    return text_analyze(text).lower_count;
}

int text_count_words(const char *text)
{
    return text_analyze(text).word_count;
}

char *text_swap_case_copy(const char *text)
{
    size_t length;
    size_t index;
    char *converted;

    if (text == NULL) {
        return NULL;
    }

    length = strlen(text);
    converted = (char *)malloc(length + 1);
    if (converted == NULL) {
        return NULL;
    }

    for (index = 0; index < length; ++index) {
        unsigned char ch = (unsigned char)text[index];

        if (is_ascii_upper(ch)) {
            converted[index] = (char)(ch + ASCII_CASE_DISTANCE);
        } else if (is_ascii_lower(ch)) {
            converted[index] = (char)(ch - ASCII_CASE_DISTANCE);
        } else {
            converted[index] = (char)ch;
        }
    }
    converted[length] = '\0';
    return converted;
}

void record_recompute(Record *record)
{
    TextMetrics metrics;

    if (record == NULL) {
        return;
    }

    metrics = text_analyze(record->text);
    record->upper_count = metrics.upper_count;
    record->lower_count = metrics.lower_count;
    record->word_count = metrics.word_count;
}

/*
 * 读取一整行，不把 '\n' 放入结果，并去掉行末可能存在的 '\r'。
 * 返回的缓冲区由调用者 free；没有读到字符且到达 EOF 时返回 NULL。
 */
static char *read_dynamic_line(FILE *in, TextAnalysisStatus *status)
{
    size_t capacity = INITIAL_LINE_CAPACITY;
    size_t used = 0;
    char *buffer;
    int ch;

    buffer = (char *)malloc(capacity);
    if (buffer == NULL) {
        *status = TEXT_ANALYSIS_STATUS_OUT_OF_MEMORY;
        return NULL;
    }

    while ((ch = fgetc(in)) != EOF) {
        if (ch == '\n') {
            break;
        }

        if (used + 1 >= capacity) {
            char *grown;

            if (capacity > ((size_t)-1) / 2) {
                free(buffer);
                *status = TEXT_ANALYSIS_STATUS_OUT_OF_MEMORY;
                return NULL;
            }
            grown = (char *)realloc(buffer, capacity * 2);
            if (grown == NULL) {
                free(buffer);
                *status = TEXT_ANALYSIS_STATUS_OUT_OF_MEMORY;
                return NULL;
            }
            buffer = grown;
            capacity *= 2;
        }
        buffer[used++] = (char)ch;
    }

    if (ch == EOF && ferror(in)) {
        free(buffer);
        *status = TEXT_ANALYSIS_STATUS_READ_ERROR;
        return NULL;
    }
    if (ch == EOF && used == 0) {
        free(buffer);
        *status = TEXT_ANALYSIS_STATUS_INPUT_CLOSED;
        return NULL;
    }

    if (used > 0 && buffer[used - 1] == '\r') {
        --used;
    }
    buffer[used] = '\0';
    *status = TEXT_ANALYSIS_STATUS_OK;
    return buffer;
}

TextAnalysisStatus text_analysis_command(FILE *in, FILE *out)
{
    char *line;
    char *converted;
    TextMetrics metrics;
    TextAnalysisStatus status;

    if (in == NULL || out == NULL) {
        return TEXT_ANALYSIS_STATUS_INVALID_ARGUMENT;
    }

    fprintf(out, "\n--- Arbitrary line analysis ---\n");
    fprintf(out, "Enter any line (empty line is allowed): ");
    fflush(out);

    line = read_dynamic_line(in, &status);
    if (line == NULL) {
        if (status == TEXT_ANALYSIS_STATUS_INPUT_CLOSED) {
            fprintf(out, "\nInput closed; analysis cancelled.\n");
        } else if (status == TEXT_ANALYSIS_STATUS_OUT_OF_MEMORY) {
            fprintf(out, "\nOut of memory while reading the line.\n");
        } else {
            fprintf(out, "\nError while reading the line.\n");
        }
        return status;
    }

    metrics = text_analyze(line);
    converted = text_swap_case_copy(line);

    fprintf(out, "Uppercase letters (A-Z): %d\n", metrics.upper_count);
    fprintf(out, "Lowercase letters (a-z): %d\n", metrics.lower_count);
    fprintf(out, "Words (runs of ASCII letters): %d\n", metrics.word_count);
    if (converted == NULL) {
        fprintf(out, "Swap-case output: unavailable (out of memory).\n");
        free(line);
        return TEXT_ANALYSIS_STATUS_OUT_OF_MEMORY;
    }

    fprintf(out, "Swap-case output: %s\n", converted);
    free(converted);
    free(line);
    return TEXT_ANALYSIS_STATUS_OK;
}

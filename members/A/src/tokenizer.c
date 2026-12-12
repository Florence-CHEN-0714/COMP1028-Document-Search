#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "tokenizer.h"

void init_term_table(TermTable *table)
{
    if (table != NULL) {
        table->terms = NULL;
        table->count = 0;
        table->storage = NULL;
    }
}

void free_term_table(TermTable *table)
{
    if (table != NULL) {
        free(table->terms);
        free(table->storage);
        init_term_table(table);
    }
}

const char *process_status_message(int status)
{
    switch (status) {
        case PROCESS_OK: return "success";
        case PROCESS_TOKEN_TOO_LONG: return "token buffer too small";
        case PROCESS_TABLE_FULL: return "table capacity exceeded";
        case PROCESS_TEXT_TOO_LARGE: return "text size exceeds address space";
        case PROCESS_MEMORY_ERROR: return "not enough memory";
        default: return "invalid argument";
    }
}

void normalize_text(char text[])
{
    size_t i;
    unsigned char ch;
    if (text == NULL) {
        return;
    }
    for (i = 0; text[i] != '\0'; i++) {
        ch = (unsigned char)text[i];

        if (ch >= 'A' && ch <= 'Z') {
            text[i] = (char)(ch - 'A' + 'a');
        } else if (ch >= 'a' && ch <= 'z') {
            text[i] = (char)ch;
        } else {
            text[i] = ' ';
        }
    }
}

int next_token(const char text[], size_t *position, char token[], size_t capacity)
{
    size_t length = 0;
    int too_long = 0;
    if (text == NULL || position == NULL || token == NULL || capacity == 0) {
        return -1;
    }
    token[0] = '\0';
    if (*position > strlen(text)) {
        return -1;
    }
    while (text[*position] != '\0' && isspace((unsigned char)text[*position])) {
        (*position)++;
    }
    if (text[*position] == '\0') {
        return 0;
    }
    while (text[*position] != '\0' && !isspace((unsigned char)text[*position])) {
        if (length < capacity - 1) {
            token[length] = text[*position];
            length++;
        } else {
            too_long = 1;
        }
        (*position)++;
    }
    token[length] = '\0';
    if (too_long) {
        token[0] = '\0';
        return -1;
    }
    return 1;
}


static int compare_words(const void *left, const void *right)
{
    const char *const *a = left;
    const char *const *b = right;
    return strcmp(*a, *b);
}

int analyze_document(Document *document, TermTable *table)
{
    TermTable result = {0};
    char **words = NULL;
    char **grown;
    char *cursor;
    char *start;
    size_t capacity = 0;
    size_t total = 0;
    size_t unique = 0;
    size_t next_capacity;
    size_t length;
    size_t i;
    int failed = 0;

    if (document == NULL || table == NULL || document->text == NULL) {
        return PROCESS_BAD_ARGUMENT;
    }
    free_term_table(table);
    document->processed = 0;
    document->total_terms = 0;
    document->unique_terms = 0;
    length = strlen(document->text);
    result.storage = malloc(length + 1);
    if (result.storage == NULL) {
        return PROCESS_MEMORY_ERROR;
    }
    strcpy(result.storage, document->text);
    normalize_text(result.storage);
    cursor = result.storage;


    while (*cursor != '\0') {
        while (*cursor == ' ') {
            cursor++;
        }
        if (*cursor == '\0') {
            break;
        }
        start = cursor;
        while (*cursor != ' ' && *cursor != '\0') {
            cursor++;
        }
        if (*cursor != '\0') {
            *cursor = '\0';
            cursor++;
        }
        if (total == capacity) {
            if (capacity > SIZE_MAX / 2) {
                failed = 1;
                break;
            }
            if (capacity == 0) {
                next_capacity = 64;
            } else {
                next_capacity = capacity * 2;
            }
            if (next_capacity > SIZE_MAX / sizeof(*words)) {
                failed = 1;
                break;
            }
            grown = realloc(words, next_capacity * sizeof(*words));
            if (grown == NULL) {
                failed = 1;
                break;
            }
            words = grown;
            capacity = next_capacity;
        }
        words[total] = start;
        total++;
    }
    if (failed) {
        free(words);
        free_term_table(&result);
        return PROCESS_MEMORY_ERROR;
    }

    if (total > 1) {
        qsort(words, total, sizeof(*words), compare_words);
    }
    for (i = 0; i < total; i++) {
        if (i == 0 || strcmp(words[i], words[i - 1]) != 0) {
            unique++;
        }
    }
    if (unique > 0) {
        if (unique > SIZE_MAX / sizeof(*result.terms)) {
            free(words);
            free_term_table(&result);
            return PROCESS_MEMORY_ERROR;
        }
        result.terms = malloc(unique * sizeof(*result.terms));
        if (result.terms == NULL) {
            free(words);
            free_term_table(&result);
            return PROCESS_MEMORY_ERROR;
        }
    }
    for (i = 0; i < total; i++) {
        if (i == 0 || strcmp(words[i], words[i - 1]) != 0) {
            result.terms[result.count].term = words[i];
            result.terms[result.count].frequency = 1;
            result.count++;
        } else {
            result.terms[result.count - 1].frequency++;
        }
    }
    free(words);
    *table = result;
    document->total_terms = total;
    document->unique_terms = unique;
    document->processed = 1;
    return PROCESS_OK;
}

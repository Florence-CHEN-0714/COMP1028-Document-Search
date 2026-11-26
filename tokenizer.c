#include <ctype.h>
#include <string.h>
#include "tokenizer.h"

void normalize_text(char text[])
{
    size_t i;
    unsigned char ch;

    for (i = 0; text[i] != '\0'; i++) {
        ch = (unsigned char)text[i];
        if (isalpha(ch)) {
            text[i] = (char)tolower(ch);
        } else {
            text[i] = ' ';
        }
    }
}

int next_token(const char text[], size_t *position, char token[], size_t capacity)
{
    size_t length = 0;
    int too_long = 0;

    if (capacity == 0) {
        return -1;
    }
    token[0] = '\0';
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

int analyze_document(Document *document, TermTable *table)
{
    char normalized[MAX_TEXT_LENGTH];
    char token[MAX_TERM_LENGTH];
    size_t position = 0;
    size_t total = 0;
    size_t i;
    int status;

    if (document == NULL || table == NULL) {
        return PROCESS_BAD_ARGUMENT;
    }
    document->total_terms = 0;
    document->unique_terms = 0;
    document->processed = 0;
    table->count = 0;
    strcpy(normalized, document->text);
    normalize_text(normalized);
    while ((status = next_token(normalized, &position, token, sizeof(token))) == 1) {
        for (i = 0; i < table->count; i++) {
            if (strcmp(table->terms[i].term, token) == 0) {
                break;
            }
        }
        if (i == table->count) {
            if (table->count == MAX_UNIQUE_TERMS) {
                table->count = 0;
                return PROCESS_TABLE_FULL;
            }
            strcpy(table->terms[i].term, token);
            table->terms[i].frequency = 0;
            table->count++;
        }
        table->terms[i].frequency++;
        total++;
    }
    if (status < 0) {
        table->count = 0;
        return PROCESS_TOKEN_TOO_LONG;
    }
    document->total_terms = total;
    document->unique_terms = table->count;
    document->processed = 1;
    return PROCESS_OK;
}

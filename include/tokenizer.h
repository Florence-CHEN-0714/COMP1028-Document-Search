#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>
#include "common.h"

enum ProcessStatus {
    PROCESS_OK,
    PROCESS_TOKEN_TOO_LONG,
    PROCESS_TABLE_FULL,
    PROCESS_BAD_ARGUMENT
};

void normalize_text(char text[]);
int next_token(const char text[], size_t *position, char token[], size_t capacity);
int analyze_document(Document *document, TermTable *table);

#endif

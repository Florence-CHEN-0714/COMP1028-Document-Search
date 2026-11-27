#include "../include/query_tokenizer.h"
#include "tokenizer.h" /* Module A's original header; do not use the old tokenizer. */

#include <stdlib.h>
#include <string.h>

/* C2: Copy the query because A's normalization modifies its input in place. */
QueryTokenStatus query_collect_tokens(const char *text,
                                     bool (*visitor)(const char *, void *),
                                     void *context)
{
    size_t size = strlen(text) + 1;
    char *normalized = malloc(size);
    if (normalized == NULL) {
        return QUERY_TOKEN_NO_MEMORY;
    }
    memcpy(normalized, text, size);
    normalize_text(normalized);

    /* Use A's token limit and rules for both documents and query words. */
    #define QUERY_TOKEN_CAPACITY 128
    char token[QUERY_TOKEN_CAPACITY];
    size_t position = 0;
    int token_status;
    QueryTokenStatus status = QUERY_TOKEN_OK;
    while ((token_status = next_token(normalized, &position, token, sizeof(token))) == 1) {
        if (!visitor(token, context)) {
            status = QUERY_TOKEN_STOPPED;
            break;
        }
    }
    if (token_status < 0) {
        status = QUERY_TOKEN_TOO_LONG;
    }
    free(normalized);
    return status;
}

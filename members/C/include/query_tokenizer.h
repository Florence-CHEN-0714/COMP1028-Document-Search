#ifndef C_QUERY_TOKENIZER_H
#define C_QUERY_TOKENIZER_H

#include <stdbool.h>

/* C2 adapter: keeps A's Document definition out of the search/index headers. */
typedef enum {
    QUERY_TOKEN_OK,
    QUERY_TOKEN_NO_MEMORY,
    QUERY_TOKEN_TOO_LONG,
    QUERY_TOKEN_STOPPED
} QueryTokenStatus;

/* Internal API: text and visitor must be non-NULL; visitor must copy retained words. */
QueryTokenStatus query_collect_tokens(const char *text,
                                     bool (*visitor)(const char *, void *),
                                     void *context);

#endif

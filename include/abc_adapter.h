#ifndef ABC_ADAPTER_H
#define ABC_ADAPTER_H

#include "loader.h"
#include "tokenizer.h"
#include "persistence.h"
#include "search.h"

typedef enum {
    ABC_OK,
    ABC_INVALID_ARGUMENT,
    ABC_NO_MEMORY,
    ABC_LIMIT_EXCEEDED,
    ABC_TOKEN_TOO_LONG,
    ABC_INVALID_INDEX,
    ABC_PROCESS_ERROR
} ABCStatus;

/* *out must be NULL. Success transfers ownership of a new B index. */
ABCStatus abc_build_index(DocumentCollection *collection, Index **out);
/* Borrow tables produced by A for this unchanged collection. No ownership transfer. */
ABCStatus abc_build_index_cached(DocumentCollection *, const TermTable *, Index **);
/* view must initially be {0}; B must remain alive and unchanged until clear. */
ABCStatus abc_create_search_view(const Index *index, InvertedIndex *view);
void abc_clear_search_view(InvertedIndex *view);
const char *abc_status_message(ABCStatus status);

#endif

#ifndef ABC_SEARCH_INDEX_H
#define ABC_SEARCH_INDEX_H

#include "index.h"

/* C's array representation is separate from B's linked Posting nodes. */
typedef struct {
    size_t document_id;
    size_t frequency;
    size_t document_length;
} CPosting;

typedef struct {
    const Term *term;
    CPosting *postings;
    size_t count;
} ABCPostingList;

/* An immutable search view: source/term pointers are borrowed from B. */
typedef struct {
    const Index *source;
    ABCPostingList *lists;
    size_t count;
    double average_length;
} InvertedIndex;

const CPosting *abc_lookup_postings(const InvertedIndex *index,
                                  const char *word, size_t *count);

#endif

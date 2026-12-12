#ifndef ABC_SEARCH_H
#define ABC_SEARCH_H

#include "search_index.h"

/* Reconstructed from the types and return values used in C's search.c. */
typedef enum {
    SEARCH_OK,
    SEARCH_INVALID_ARGUMENT,
    SEARCH_EMPTY_QUERY,
    SEARCH_NO_MEMORY,
    SEARCH_LIMIT_EXCEEDED
} SearchStatus;

typedef struct {
    size_t document_id;
    double score;
    size_t matched_term_count;
    char **matched_terms;
} SearchHit;

typedef struct {
    SearchHit *hits;
    size_t count;
    size_t total_matches;
} SearchResults;

#define SEARCH_RESULTS_INIT {NULL, 0, 0}

SearchStatus search_query(const InvertedIndex *index, const char *query_text,
                          size_t top_k, SearchResults *results);
typedef enum { SCORE_TF, SCORE_BM25 } ScoringMode;
/* Explicit mode avoids mutable global ranking state. */
SearchStatus search_query_mode(const InvertedIndex *, const char *, size_t, ScoringMode, SearchResults *);
/* Same pipeline/ranking, ID+score output only; used for equal-output benchmarks. */
SearchStatus search_query_scores(const InvertedIndex *, const char *, size_t, ScoringMode, SearchResults *);
double bm25_term(size_t frequency, size_t df, size_t documents, size_t length, double average);
void search_results_clear(SearchResults *results);

#endif

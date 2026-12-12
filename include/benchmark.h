#ifndef D_BENCHMARK_H
#define D_BENCHMARK_H
#include "system.h"
typedef struct { double precision, recall, reciprocal_rank, average_precision; } Metrics;
/* Collection owns count initialized Documents (count <= capacity); each text is
   a NUL-terminated C string with text_length == strlen(text), and IDs are unique.
   Initialize results with SEARCH_RESULTS_INIT. Failure preserves old results.
   Linear search recomputes frequencies from raw text without using the index. */
SearchStatus linear_search(const DocumentCollection *collection, const char *query,
                           size_t k, SearchResults *results);
SearchStatus linear_search_mode(const DocumentCollection *,const char *,size_t,ScoringMode,SearchResults *);
int same_ranking(const SearchResults *a, const SearchResults *b);
/* Relevant IDs must be unique. P@K uses K as denominator even for short lists;
   recall/AP use all relevant IDs; zero-relevance queries contribute zero. */
int evaluate_ranking(const SearchResults *r, size_t k, const size_t *relevant,
                     size_t count, Metrics *out);
int benchmark_run(const System *s, const char *path, size_t rounds);
int evaluation_run(const System *s, const char *queries, const char *qrels,
                   size_t k, const char *output);
int verify_queries(const System *s, const char *path);
#endif

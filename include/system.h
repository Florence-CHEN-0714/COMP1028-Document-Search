#ifndef D_SYSTEM_H
#define D_SYSTEM_H
#include "abc_adapter.h"
#include <stdio.h>
typedef struct {
    DocumentCollection collection;
    Index *index;
    InvertedIndex view;
    SearchResults results;
    char *query;
    size_t top_k;
    TermTable *analysis_cache; /* loaded tables, released after first successful build */
    int raw_tf; /* 0=BM25 default, 1=legacy baseline */
} System;
void system_clear(System *s);
int system_load(System *s, const char *path);
int system_build(System *s);
/* Saves a staged single-file SYSTEM 1 snapshot; legacy indices readable. */
int system_save(const System *s,const char *path);
int system_restore(System *s, const char *path);
int system_search(System *s, const char *query, size_t k);
int read_alloc_line(FILE *in, char **out);
int read_line(FILE *in, char *buffer, size_t capacity);
int parse_number(const char *text, size_t maximum, size_t *value);
int interface_run(void);
#endif

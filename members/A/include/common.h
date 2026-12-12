#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

#define MAX_DOCUMENTS 100
#define MAX_PATH_LENGTH 512
#define MAX_TEXT_LENGTH 65536
#define MAX_TERM_LENGTH 128
#define MAX_UNIQUE_TERMS ((MAX_TEXT_LENGTH + 1) / 2)

typedef struct {
    int id;
    char path[MAX_PATH_LENGTH];
    char *text;
    size_t text_length;
    size_t total_terms;
    size_t unique_terms;
    int processed;
} Document;

typedef struct {
    char *term;
    size_t frequency;
} TermFrequency;

typedef struct {
    TermFrequency *terms;
    size_t count;
    char *storage;
} TermTable;

typedef struct {
    Document *documents;
    size_t count;
    size_t capacity;
} DocumentCollection;

#endif

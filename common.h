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
    char text[MAX_TEXT_LENGTH];

    size_t total_terms;   
    size_t unique_terms;  
    int processed;      
} Document;


typedef struct {
    char term[MAX_TERM_LENGTH];  
    size_t frequency;            
} TermFrequency;


typedef struct {
    TermFrequency terms[MAX_UNIQUE_TERMS];
    size_t count;                          
} TermTable;

#endif
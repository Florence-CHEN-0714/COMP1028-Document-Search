#include <stdio.h>
#include <string.h>
#include "persistence.h"

#define STR_(x) #x
#define STR(x)  STR_(x)

//saving

int index_save(const Index *idx, const char *filename)
{
    if (idx == NULL || filename == NULL) {
        return -1;
    }

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "INDEX 1\n");
    fprintf(fp, "%d %zu\n", idx->num_docs, idx->num_terms);

    for (const Term *t = idx->head; t != NULL; t = t->next) {
        fprintf(fp, "%s %d\n", t->word, t->total_freq);

        for (const Posting *p = t->postings; p != NULL; p = p->next) {
            fprintf(fp, "%d %d\n", p->doc_id, p->freq);
        }
    }

    return 0;



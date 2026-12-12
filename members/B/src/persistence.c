#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include "persistence.h"
#include "safeio.h"

/* Read bounded tokens, rejecting embedded NULs and oversized values. */
static int read_token(FILE *fp, char *text, size_t capacity)
{
    int ch;
    size_t length = 0;
    do {
        ch = fgetc(fp);
    } while (ch != EOF && isspace((unsigned char)ch));
    if (ch == EOF) {
        return 0;
    }
    while (ch != EOF && !isspace((unsigned char)ch)) {
        if (ch == 0 || length + 1 >= capacity) {
            return 0;
        }
        text[length++] = (char)ch;
        ch = fgetc(fp);
    }
    text[length] = '\0';
    return !ferror(fp);
}

/* Grow a word token without truncation. Ownership transfers on success. */
static char *read_word(FILE *fp)
{
    size_t n=0,cap=64; char *word=malloc(cap); int ch;
    if (!word) return NULL;
    do { ch=fgetc(fp); } while(ch!=EOF && isspace((unsigned char)ch));
    while(ch!=EOF && !isspace((unsigned char)ch)) {
        if(ch==0) { free(word); return NULL; }
        if(n+1==cap) {
            if(cap>SIZE_MAX/2) { free(word); return NULL; }
            char *grown=realloc(word,cap*2);
            if(!grown) { free(word); return NULL; }
            word=grown; cap*=2;
        }
        word[n++]=(char)ch; ch=fgetc(fp);
    }
    if(!n || ferror(fp)) { free(word); return NULL; }
    word[n]='\0'; return word;
}

static int read_number(FILE *fp, unsigned long long limit,
                       unsigned long long *value)
{
    char text[64];
    char *end;
    if (!read_token(fp, text, sizeof(text))) {
        return 0;
    }
    for (size_t i = 0; text[i]; i++) {
        if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
    }
    errno = 0;
    *value = strtoull(text, &end, 10);
    return errno != ERANGE && *end == '\0' && *value <= limit;
}

static int has_document(const Index *idx, int doc_id)
{
    for (const DocumentId *d = idx->documents; d != NULL; d = d->next) {
        if (d->doc_id == doc_id) {
            return 1;
        }
    }
    return 0;
}

//saving
int index_save(const Index *idx, const char *filename)
{
    if (filename == NULL || index_validate(idx) != 0) {
        return -1;
    }
    SafeOutput output={0};
    FILE *fp=safe_open(&output,filename);if(!fp)return -1;
    return safe_finish(&output,index_write_stream(idx,fp));
}

int index_write_stream(const Index *idx,FILE *fp)
{
    if(!fp||index_validate(idx)!=0)return -1;
    int failed = 0;
    /* Version 2 also stores IDs of documents with no terms. */
    if (fprintf(fp, "INDEX 2\n%d %zu\n", idx->num_docs, idx->num_terms) < 0) {
        failed = 1;
    }
    for (const DocumentId *d = idx->documents; d; d = d->next) {
        if (fprintf(fp, "%d\n", d->doc_id) < 0) {
            failed = 1;
        }
    }
    for (const Term *t = idx->head; t != NULL; t = t->next) {
        if (fprintf(fp, "%s %d %d\n", t->word, t->total_freq, t->doc_count) < 0) {
            failed = 1;
        }
        for (const Posting *p = t->postings; p != NULL; p = p->next) {
            if (fprintf(fp, "%d %d\n", p->doc_id, p->freq) < 0) {
                failed = 1;
            }
        }
    }
    return failed||ferror(fp)?-1:0;
}

//loading
Index *index_load(const char *filename)
{
    if (filename == NULL) {
        return NULL;
    }
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return NULL;
    }
    Index *idx=index_read_stream(fp);
    if(fclose(fp)!=0){index_free(idx);return NULL;}
    return idx;
}

Index *index_read_stream(FILE *fp)
{
    if(!fp)return NULL;
    Index *idx = index_init();
    if (idx == NULL) {
        return NULL;
    }
    char magic[16];
    unsigned long long version, num_docs, num_terms;
    if (!read_token(fp, magic, sizeof(magic)) || strcmp(magic, "INDEX") != 0 ||
        !read_number(fp, 2, &version) || (version != 1 && version != 2) ||
        !read_number(fp, INT_MAX, &num_docs) ||
        !read_number(fp, SIZE_MAX, &num_terms)) {
        goto fail;
    }
    DocumentId *dtail = NULL;
    if (version == 2) {
        for (unsigned long long i = 0; i < num_docs; i++) {
            unsigned long long doc_id;
            if (!read_number(fp, INT_MAX, &doc_id)) {
                goto fail;
            }
            DocumentId *d = malloc(sizeof(DocumentId));
            if (d == NULL) {
                goto fail;
            }
            d->doc_id = (int)doc_id;
            d->next = NULL;
            if (dtail == NULL) {
                idx->documents = d;
            } else {
                dtail->next = d;
            }
            dtail = d;
            idx->num_docs++;
        }
    }
    //terms
    Term *tail = NULL;
    //for every term
    for (unsigned long long i = 0; i < num_terms; i++) {
        char *word=read_word(fp);
        unsigned long long total_freq, doc_count;
        if (word == NULL ||
            !read_number(fp, INT_MAX, &total_freq) ||
            !read_number(fp, num_docs, &doc_count)) {
            free(word); goto fail;
        }
        size_t length=strlen(word);
        if(length>SIZE_MAX-sizeof(Term)-1) { free(word); goto fail; }
        Term *t = malloc(sizeof(Term)+length+1);
        if (t == NULL) { //Check if malloc succeeded
            free(word); goto fail;
        }
        t->word_length=length;
        strcpy(t->word, word); free(word);
        t->total_freq = (int)total_freq;
        t->doc_count = (int)doc_count;
        t->postings = NULL;
        t->next = NULL;
        if (tail == NULL) {
            idx->head = t; //idx's head field points at t
        } else {
            tail->next = t;
        }
        tail = t; //tail points at t
        idx->num_terms++;
        //posting
        Posting *ptail = NULL;
        int freq_sum = 0;
        for (int j = 0; j < t->doc_count; j++) {
            unsigned long long doc_id, freq;
            if (!read_number(fp, INT_MAX, &doc_id) ||
                !read_number(fp, INT_MAX, &freq) || freq == 0 ||
                freq > (unsigned long long)(INT_MAX - freq_sum)) {
                goto fail;
            }
            /* Version 1 has no document registry; reconstruct it for compatibility. */
            if (version == 1 && !has_document(idx, (int)doc_id)) {
                if (idx->num_docs >= (int)num_docs ||
                    index_build(idx, (int)doc_id, NULL, 0) != 0) {
                    goto fail;
                }
            }
            Posting *p = malloc(sizeof(Posting));
            if (p == NULL) {
                goto fail;
            }
            p->doc_id = (int)doc_id;
            p->freq = (int)freq;
            p->next = NULL;
            if (ptail == NULL) {
                t->postings = p;
            } else {
                ptail->next = p;
            }
            ptail = p;
            freq_sum += p->freq;
        }
        if (freq_sum != t->total_freq) {
            goto fail;
        }
    }
    int ch;
    do {
        ch = fgetc(fp);
    } while (ch != EOF && isspace((unsigned char)ch));
    if (ch != EOF || ferror(fp) || idx->num_docs != (int)num_docs ||
        index_validate(idx) != 0) {
        goto fail;
    }
    index_rebuild_lookup(idx);
    return idx;

fail:
    index_free(idx);
    return NULL;
}

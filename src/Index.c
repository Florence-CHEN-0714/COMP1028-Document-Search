#include <stdlib.h>
#include <string.h>
#include "index.h"

//create index
Index *index_init(void)
{
    Index *idx = malloc(sizeof(Index));
    if (idx == NULL) {
        return NULL;
    }

    idx->head = NULL;
    idx->num_terms = 0;
    idx->num_docs  = 0;

    return idx;
}

// Frees the posting in one term's posting list
static void free_postings(Posting *head)
{
    Posting *p = head;
    while (p != NULL) {
        Posting *next = p->next;   // save the next node BEFORE freeing p
        free(p);
        p = next;                   // advance using the saved value, not p->next
    }
}

// Frees one Term, including all of its postings, then the Term struct
static void free_term(Term *term)
{
    if (term == NULL) {
        return;
    }
    free_postings(term->postings);
    free(term);
}

// Frees an entire Index, every term, every posting, then the Index struct
void index_free(Index *idx)
{
    if (idx == NULL) {
        return;
    }

    Term *t = idx->head;
    while (t != NULL) {
        Term *next = t->next;   // same pattern — save next before freeing t
        free_term(t);
        t = next;
    }

    free(idx);
}

//new terms
Term *term_insert(Index *idx, const char *word)
{
    if (idx == NULL || word == NULL || word[0] == '\0') {
        return NULL;
    }
    if (strlen(word) > MAX_TERM_LEN) {
        return NULL;
    }

    for (Term *t = idx->head; t != NULL; t = t->next) { // Term if exist
        if (strcmp(t->word, word)==0) {
            return t;
        }
    }

    Term *new_term = malloc(sizeof(Term));
    if (new_term == NULL) {
        return NULL;
    }

    strcpy(new_term->word, word);
    new_term->doc_count  = 0;
    new_term->total_freq = 0;
    new_term->postings   = NULL;

    new_term->next = idx->head;
    idx->head      = new_term;

    return new_term;
}
//Link terms to doc
Posting *posting_add(Term *term, int doc_id, int *is_new)
{
    if (term == NULL) {//|| doc_id check
        return NULL;
    }

    Posting *prev = NULL;
    for (Posting *p = term->postings; p != NULL; prev = p, p = p->next) {
        if (p->doc_id == doc_id) {
            if (is_new != NULL) {
                *is_new = 0; //Found exisiting posting
            }
            return p;
        }
    }

    //make a new posting
    Posting *new_post = malloc(sizeof(Posting));
    if (new_post == NULL) {
        return NULL;
    }
    new_post->doc_id = doc_id;
    new_post->freq   = 0;
    new_post->next = NULL;

    //append to end of list
    if (prev == NULL) {
        term->postings = new_post;
    } else {
        prev->next = new_post;
    }
    
    if (is_new != NULL) {
        *is_new = 1;   //record that this doc was not counted before
    }
    return new_post;
}
//Count frequency
void freq_update(Term *term, Posting *posting)
{
    if (term == NULL || posting == NULL) {
        return;
    }
    posting->freq++;
    term -> total_freq++;
}

int index_add_term(Index *idx, const char *word, int doc_id)
{
    Term *term = term_insert(idx, word);
    if (term == NULL) {
        return -1;
    }
    
    int is_new=0;

    Posting *posting = posting_add(term, doc_id, &is_new);
    if (posting == NULL) {
        return -1;
    }

    if (is_new==1) {
        term->doc_count++;   // only increase when term is seen in this doc for the FIRST time
    }

    freq_update(term, posting);
    return 0;
}

//Combine
int index_build(Index *idx, int doc_id, const char *const words[], size_t word_count)
{
    if (idx == NULL || (words == NULL && word_count > 0)) {
        return -1;
    }

    for (size_t i = 0; i < word_count; i++) {
        if (index_add_term(idx, words[i], doc_id) != 0) {
            return -1;
        }
    }

    idx->num_docs++;
    return 0;
}
//Search

Term *index_lookup(const Index *idx, const char *word)
{
    if (idx == NULL || word == NULL) {
        return NULL;
    }

    for (Term *t = idx->head; t != NULL; t = t->next) {
        if (strcmp(t->word, word) == 0) {
            return t;
        }
    }
    return NULL;
}

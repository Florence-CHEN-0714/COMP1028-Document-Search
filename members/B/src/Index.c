#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include "index.h"

/* Intrusive AVL tree accelerates dictionary access while preserving all list APIs.
   Rotations only relink existing nodes; insertion adds no failure point. */
static int height(const Term *t) { return t ? t->height : 0; }
static void refresh(Term *t) {
    int a=height(t->left),b=height(t->right);t->height=1+(a>b?a:b);
}
static Term *rotate_right(Term *t) {
    Term *p=t->left;t->left=p->right;p->right=t;refresh(t);refresh(p);return p;
}
static Term *rotate_left(Term *t) {
    Term *p=t->right;t->right=p->left;p->left=t;refresh(t);refresh(p);return p;
}
static Term *tree_insert(Term *root,Term *node) {
    if(!root){node->left=node->right=NULL;node->height=1;return node;}
    int cmp=strcmp(node->word,root->word);
    if(cmp<0)root->left=tree_insert(root->left,node);
    else if(cmp>0)root->right=tree_insert(root->right,node);
    else return root;
    refresh(root);
    if(height(root->left)-height(root->right)>1){
        if(strcmp(node->word,root->left->word)>0)root->left=rotate_left(root->left);
        return rotate_right(root);
    }
    if(height(root->right)-height(root->left)>1){
        if(strcmp(node->word,root->right->word)<0)root->right=rotate_right(root->right);
        return rotate_left(root);
    }
    return root;
}
void index_rebuild_lookup(Index *idx) {
    if(!idx)return;
    idx->root=NULL;
    for(Term *t=idx->head;t;t=t->next)idx->root=tree_insert(idx->root,t);
}

static int valid_word(const char *word)
{
    if (word == NULL || word[0] == '\0') {
        return 0;
    }
    for (const unsigned char *p = (const unsigned char *)word; *p; p++) {
        if (isspace(*p)) {
            return 0;
        }
    }
    return 1;
}

static DocumentId *find_document(const Index *idx, int doc_id)
{
    for (DocumentId *d = idx->documents; d != NULL; d = d->next) {
        if (d->doc_id == doc_id) {
            return d;
        }
    }
    return NULL;
}

//create index
Index *index_init(void)
{
    Index *idx = malloc(sizeof(Index));
    if (idx == NULL) {
        return NULL;
    }

    idx->root = NULL;
    idx->head = NULL;
    idx->num_terms = 0;
    idx->num_docs  = 0;
    idx->documents = NULL;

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

    DocumentId *d = idx->documents;
    while (d != NULL) {
        DocumentId *next = d->next;
        free(d);
        d = next;
    }
    free(idx);
}

//new terms
Term *term_insert(Index *idx, const char *word)
{
    if (idx == NULL || !valid_word(word)) {
        return NULL;
    }

    Term *existing=index_lookup(idx,word);
    if(existing)return existing;

    if (idx->num_terms == SIZE_MAX) {
        return NULL;
    }
    size_t length = strlen(word);
    if (length > SIZE_MAX-sizeof(Term)-1) return NULL;
    Term *new_term = malloc(sizeof(Term)+length+1);
    if (new_term == NULL) {
        return NULL;
    }

    new_term->word_length = strlen(word);
    strcpy(new_term->word, word);
    new_term->doc_count  = 0;
    new_term->total_freq = 0;
    new_term->postings   = NULL;

    new_term->next = idx->head;
    idx->head      = new_term;
    idx->num_terms++;
    idx->root=tree_insert(idx->root,new_term);

    return new_term;
}
//Link terms to doc
Posting *posting_add(Term *term, int doc_id, int *is_new)
{
    if (is_new != NULL) {
        *is_new = 0;
    }
    if (term == NULL || doc_id < 0) {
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
    if (term->doc_count == INT_MAX) {
        return NULL;
    }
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
    
    term->doc_count++; // count only a newly allocated posting
    if (is_new != NULL) {
        *is_new = 1;   //record that this doc was not counted before
    }
    return new_post;
}
//Count frequency
void freq_update(Term *term, Posting *posting)
{
    if (term == NULL || posting == NULL ||
        posting->freq == INT_MAX || term->total_freq == INT_MAX) {
        return;
    }
    posting->freq++;
    term -> total_freq++;
}

/* All new nodes stay detached until every allocation/check has succeeded. */
static int add_frequency(Index *idx, const char *word, int doc_id,
                         size_t frequency, int document_state)
{
    Term *term = index_lookup(idx, word);
    Posting *posting = NULL;
    Posting *prev = NULL;
    Term *new_term = NULL;
    Posting *new_post = NULL;
    DocumentId *new_doc = NULL;

    if (term != NULL) {
        if (frequency > (size_t)(INT_MAX - term->total_freq)) {
            return -1;
        }
        for (Posting *p = term->postings; p != NULL; p = p->next) {
            if (p->doc_id == doc_id) {
                posting = p;
                break;
            }
            prev = p;
        }
        if ((posting != NULL && frequency > (size_t)(INT_MAX - posting->freq)) ||
            (posting == NULL && term->doc_count == INT_MAX)) {
            return -1;
        }
    } else if (idx->num_terms == SIZE_MAX) {
        return -1;
    }
    /* 1: registered, -1: already checked and absent, 0: not checked yet. */
    if (document_state <= 0 &&
        (document_state < 0 || find_document(idx, doc_id) == NULL)) {
        if (idx->num_docs == INT_MAX) {
            return -1;
        }
        new_doc = malloc(sizeof(DocumentId));
        if (new_doc == NULL) {
            return -1;
        }
        new_doc->doc_id = doc_id;
    }
    if (term == NULL) {
        size_t length = strlen(word);
        if (length > SIZE_MAX-sizeof(Term)-1) { free(new_doc); return -1; }
        new_term = malloc(sizeof(Term)+length+1);
        if (new_term == NULL) {
            free(new_doc);
            return -1;
        }
        new_term->word_length = strlen(word);
        strcpy(new_term->word, word);
        new_term->doc_count = 0;
        new_term->total_freq = 0;
        new_term->postings = NULL;
        term = new_term;
    }
    if (posting == NULL) {
        new_post = malloc(sizeof(Posting));
        if (new_post == NULL) {
            free(new_term);
            free(new_doc);
            return -1;
        }
        new_post->doc_id = doc_id;
        new_post->freq = 0;
        new_post->next = NULL;
        posting = new_post;
    }
    if (new_doc != NULL) {
        new_doc->next = idx->documents;
        idx->documents = new_doc;
        idx->num_docs++;
    }
    if (new_term != NULL) {
        new_term->next = idx->head;
        idx->head = new_term;
        idx->num_terms++;
        idx->root=tree_insert(idx->root,new_term);
    }
    if (new_post != NULL) {
        if (prev == NULL) {
            term->postings = new_post;
        } else {
            prev->next = new_post;
        }
        term->doc_count++;
    }
    posting->freq += (int)frequency;
    term->total_freq += (int)frequency;
    return 0;
}

int index_add_term_frequency(Index *idx, const char *word, int doc_id,
                             size_t frequency)
{
    if (idx == NULL || doc_id < 0 || !valid_word(word) ||
        frequency == 0 || frequency > INT_MAX) {
        return -1;
    }
    return add_frequency(idx, word, doc_id, frequency, 0);
}

int index_add_term(Index *idx, const char *word, int doc_id)
{
    return index_add_term_frequency(idx, word, doc_id, 1);
}

//Combine
int index_build(Index *idx, int doc_id, const char *const words[], size_t word_count)
{
    if (idx == NULL || doc_id < 0 || (words == NULL && word_count > 0)) {
        return -1;
    }

    // Reject invalid input before adding any of its words.
    for (size_t i = 0; i < word_count; i++) {
        if (!valid_word(words[i])) {
            return -1;
        }
    }
    int document_known = find_document(idx, doc_id) != NULL;
    if (word_count == 0 && !document_known) {
        if (idx->num_docs == INT_MAX) {
            return -1;
        }
        DocumentId *d = malloc(sizeof(DocumentId));
        if (d == NULL) {
            return -1;
        }
        d->doc_id = doc_id;
        d->next = idx->documents;
        idx->documents = d;
        idx->num_docs++;
    }

    for (size_t i = 0; i < word_count; i++) {
        if (add_frequency(idx, words[i], doc_id, 1, document_known ? 1 : -1) != 0) {
            return -1;
        }
        document_known = 1;
    }

    return 0;
}
//Search

Term *index_lookup(const Index *idx, const char *word)
{
    if (idx == NULL || word == NULL) {
        return NULL;
    }

    Term *t=idx->root;
    while(t){
        int cmp=strcmp(word,t->word);
        if(!cmp)return t;
        t=cmp<0?t->left:t->right;
    }
    return NULL;
}

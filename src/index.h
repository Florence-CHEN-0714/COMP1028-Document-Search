
#ifndef INDEX_H
#define INDEX_H

#include <stddef.h>

#define MAX_TERM_LEN 64      // longest keyword stored

//term in doc and its frequency in the doc
typedef struct Posting {
    int             doc_id;      // which document 
    int             freq;        // occurrences of the term in that document 
    struct Posting *next;        // next document in this term's list 
} Posting;

//Unique keyword and the number of times it appears across all docs
typedef struct Term {
    char            word[MAX_TERM_LEN + 1];  // the keyword itself 
    int             doc_count;               // number of postings (documents) 
    int             total_freq;              // occurrences across all documents 
    Posting        *postings;                // head of the posting list
    struct Term    *next;                    // next term in the index 
} Term;

//inverted index
typedef struct Index {
    Term  *head;            // first term in the list 
    size_t num_terms;       // unique terms currently stored 
    int    num_docs;        // number of documents added via index_build 
} Index;

/* ------------------------------------------------------------------
 * Function prototypes (implemented in index.c)
 * ------------------------------------------------------------------ */

//Empty index
Index *index_init(void);

//Free the index
void index_free(Index *idx);

// Find word in index and creates one if it doesn't exist yet
Term *term_insert(Index *idx, const char *word);

// Make sure term is linked to a doc
Posting *posting_add(Term *term, int doc_id, int *is_new)

// Count term in doc 
void freq_update(Term *term, Posting *posting);

// Do the above actions in one function
int index_add_term(Index *idx, const char *word, int doc_id);

// Add all words in a doc to index
int index_build(Index *idx, int doc_id, const char *const words[], size_t word_count);

//  Look up 
Term *index_lookup(const Index *idx, const char *word);

#endif // INDEX_H 

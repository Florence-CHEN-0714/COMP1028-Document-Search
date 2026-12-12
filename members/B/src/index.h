
#ifndef INDEX_H
#define INDEX_H

#include <stddef.h>

/* Words are dynamically allocated; there is no fixed token-length constant. */

//term in doc and its frequency in the doc
typedef struct Posting {
    int             doc_id;      // which document 
    int             freq;        // occurrences of the term in that document 
    struct Posting *next;        // next document in this term's list 
} Posting;

//Unique keyword and the number of times it appears across all docs
typedef struct Term {
    int             doc_count;               // number of postings (documents) 
    int             total_freq;              // occurrences across all documents 
    Posting        *postings;                // head of the posting list
    struct Term    *next;                    // next term in the index
    struct Term *left, *right; /* AVL lookup links; next still owns list order. */
    int height;
    size_t word_length;
    char word[]; /* C99 flexible array: owned in the same allocation. */ 
} Term;

//inverted index
typedef struct DocumentId {
    int doc_id;
    struct DocumentId *next;
} DocumentId;

typedef struct Index {
    Term  *head;            // first term in the list 
    size_t num_terms;       // unique terms currently stored 
    int    num_docs;        // number of distinct registered documents
    DocumentId *documents; // includes documents with no words
    Term *root; /* non-owning AVL root, no separate node allocations */
} Index;

typedef struct {
    size_t document_count;
    size_t unique_term_count;
    size_t posting_count;
    size_t total_term_frequency;
    size_t max_posting_length;
    size_t allocated_payload_bytes;
} IndexStatistics;

/* New APIs return 0 on success and -1 on invalid input/overflow/allocation failure. */
int index_add_term_frequency(Index *idx, const char *word, int doc_id,
                             size_t frequency);
int index_get_statistics(const Index *idx, IndexStatistics *out);
int index_validate(const Index *idx);
/* Extended status: 0 valid, -1 invalid, -2 allocation failure. */
int index_validate_ex(const Index *idx);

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
Posting *posting_add(Term *term, int doc_id, int *is_new);

// Count term in doc 
void freq_update(Term *term, Posting *posting);

// Do the above actions in one function
int index_add_term(Index *idx, const char *word, int doc_id);

// Add all words in a doc to index
int index_build(Index *idx, int doc_id, const char *const words[], size_t word_count);

/* Rebuild acceleration links after a validated legacy file load. */
void index_rebuild_lookup(Index *idx);

//  Look up 
Term *index_lookup(const Index *idx, const char *word);

#endif // INDEX_H 

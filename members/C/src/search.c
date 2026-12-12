#include "search.h"
#include "../include/query_tokenizer.h"

#include <stdbool.h>
#include <math.h>

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

 // One distinct query term found in the index.
 // word is an owned copy; postings points to data owned by the index.
 
typedef struct {
    char *word;
    const CPosting *postings;
    size_t posting_count;
} QueryTerm;


 // Temporary state for one query.
 // Store matched terms, array capacity, total postings and processing status.
 
typedef struct {
    QueryTerm *terms; // Distinct query terms found in the index.
    size_t count;
    size_t capacity; // Allocated slots in the terms array.
    size_t total_postings; // Posting entries before merging by document ID.
    bool has_word; // True if the tokenizer produced a word, even if it was absent from the index. 
    const InvertedIndex *index;
    SearchStatus status;
    int details;
    ScoringMode mode; // Error recorded while collecting query terms.
} Query;


 // One posting copied from a query term's posting list.
 // term_index identifies the corresponding entry in Query.terms.
 
typedef struct {
    size_t document_id;
    size_t frequency;
    size_t term_index;
    size_t length;
} Match;


 // One document after its matches have been merged.
 // first_match and match_count identify its records in the matches array.
 
typedef struct {
    size_t document_id;
    double score;
    size_t first_match; // Position of this document's first record in the matches array.
    size_t match_count;
} Candidate;

// Create a separate copy of the word, including the terminating '\0'.
static char *copy_word(const char *word) 
{
    size_t size = strlen(word) + 1;
    char *copy = malloc(size);
    if (copy != NULL) {
        memcpy(copy, word, size);
    }
    return copy;
}

// C2, C5: Look up each query token and collect distinct terms found in the index.
static bool collect_term(const char *word, void *context) 
{
    Query *query = context;
    // Record that the query contains a word, even if the index has no match.
    query->has_word = true;

    size_t count = 0; //C5 Index Lookup
    // C5: Get this term's posting list and its number of entries from Module B.
    const CPosting *postings = abc_lookup_postings(query->index, word, &count); //C3 Single-term Search
    if (postings == NULL || count == 0) {
        // Skip this unmatched term and continue processing the query.
        return true;
    } //C5 complete
    // Ignore repeated query terms to avoid counting their frequencies twice.
    for (size_t i = 0; i < query->count; ++i) {
        if (strcmp(query->terms[i].word, word) == 0) {
            return true;
        }
    }

    // Check that the combined posting count can fit in a Match array.
    if (count > SIZE_MAX / sizeof(Match) - query->total_postings) {
        query->status = SEARCH_LIMIT_EXCEEDED;
        return false;
    }
    // Expand the query-term array when it is full.
    if (query->count == query->capacity) {
        size_t limit = SIZE_MAX / sizeof(QueryTerm);
        if (query->count == limit) {
            query->status = SEARCH_LIMIT_EXCEEDED;
            return false;
        }
        // Start with one slot, then double the capacity within the size limit.
        size_t capacity = query->capacity == 0 ? 1 : query->capacity * 2;
        if (query->capacity > limit / 2) {
            capacity = limit;
        }
        // Use a temporary pointer so the original allocation is retained if realloc fails.
        QueryTerm *terms = realloc(query->terms, capacity * sizeof(QueryTerm));
        if (terms == NULL) {
            query->status = SEARCH_NO_MEMORY;
            return false;
        }
        query->terms = terms;
        query->capacity = capacity;
    }

    // Keep our own copy of the word instead of relying on the tokenizer's buffer.
    char *copy = copy_word(word);
    if (copy == NULL) {
        query->status = SEARCH_NO_MEMORY;
        return false;
    }
    // Store the copied word and the posting list borrowed from the index.
    query->terms[query->count] = (QueryTerm){copy, postings, count};
    ++query->count; // Number of distinct query terms found in the index.
    query->total_postings += count; // Total posting entries before merging documents.
    return true;
} //C2 Complete

// Compare size_t values without subtraction, avoiding unsigned wraparound.
// Return -1 if left is smaller, 0 if equal, and 1 if larger.
static int compare_sizes(size_t left, size_t right)
{
    if (left < right) {
        return -1;
    }
    return left > right ? 1 : 0;
}

// C6: Define the order used to group matches by document ID before merging.
static int compare_matches(const void *left, const void *right) //C6 Document Matching
{
    const Match *a = left;
    const Match *b = right;
    if (a->document_id != b->document_id) {
        return compare_sizes(a->document_id, b->document_id);
    }
    // Within the same document, order matches by query-term index.
    return compare_sizes(a->term_index, b->term_index);
} //C6 complete

// C8 Result Sorting: START
// Integration: enable C's score comparison and complete tie-breaking.
static int compare_candidates(const void *left, const void *right)
{
    const Candidate *a = left;
    const Candidate *b = right;

    // Higher scores should come first.
    if (a->score != b->score) {
        return a->score > b->score ? -1 : 1;
    }

    // C9 Tie-breaking: START
    // Equal scores use ascending document ID.
    return compare_sizes(a->document_id, b->document_id);
    // C9 Tie-breaking: END
}
// C8 comparison rule enabled during integration.

// C3, C4: Collect posting entries for single-term and multi-term queries.
static void collect_matches(const Query *query, Match *matches) //C3 Single-term Search
{
    size_t used = 0;
    // Visit each distinct query term found in the index.
    for (size_t i = 0; i < query->count; ++i) { //C4 Multi-term Search
        const QueryTerm *term = &query->terms[i];
        // Visit every document in this term's posting list.
        for (size_t j = 0; j < term->posting_count; ++j) {
            const CPosting *posting = &term->postings[j];
            // Store the document ID, frequency and query-term index for later merging.
            matches[used++] = (Match){posting->document_id, posting->frequency, i, posting->document_length};
        }
    } //C4 complete
    if (query->count > 1) {
        qsort(matches, used, sizeof(Match), compare_matches);
    }
} //C3 Complete

// C6-C7: Merge records for each document and add their term frequencies.
// C8: rank merged documents by score, then document ID.
static SearchStatus rank_documents(const Query *query, const Match *matches,
                                   Candidate *candidates)
{
    size_t count = 0;
    size_t i = 0;
    while (i < query->total_postings) {
        Candidate candidate = {matches[i].document_id, 0, i, 0}; //C7 Relevance Scoring
        do {
            const Match *m=&matches[i];
            candidate.score += query->mode==SCORE_TF ? (double)m->frequency :
                bm25_term(m->frequency,query->terms[m->term_index].posting_count,
                          (size_t)query->index->source->num_docs,m->length,query->index->average_length);
            if(!isfinite(candidate.score)) return SEARCH_LIMIT_EXCEEDED;
            ++candidate.match_count;
            ++i;
        } while (i < query->total_postings && matches[i].document_id == candidate.document_id); //C7 complete
        candidates[count++] = candidate;
    }
    // C8 Result Sorting: START
    qsort(candidates, count, sizeof(Candidate), compare_candidates);
    // C8 Result Sorting: END
    return SEARCH_OK;
}

// Result packaging: copy matched words so results survive query cleanup.
// This is shared result support for C10 Top-K selection.
static SearchStatus copy_hit(const Candidate *candidate, const Match *matches,
                             const Query *query, SearchHit *hit)
{
    size_t count = candidate->match_count;
    if (count > SIZE_MAX / sizeof(char *)) {
        return SEARCH_LIMIT_EXCEEDED;
    }
    const Match *first = matches + candidate->first_match;
    size_t pointers_size = count * sizeof(char *);
    size_t total_size = pointers_size;
    for (size_t i = 0; i < count; ++i) {
        size_t length = strlen(query->terms[first[i].term_index].word) + 1;
        if (length > SIZE_MAX - total_size) {
            return SEARCH_LIMIT_EXCEEDED;
        }
        total_size += length;
    }

    char **terms = malloc(total_size);
    if (terms == NULL) {
        return SEARCH_NO_MEMORY;
    }
    char *next_word = (char *)terms + pointers_size;
    for (size_t i = 0; i < count; ++i) {
        const char *word = query->terms[first[i].term_index].word;
        size_t length = strlen(word) + 1;
        memcpy(next_word, word, length);
        terms[i] = next_word;
        next_word += length;
    }
    *hit = (SearchHit){candidate->document_id, candidate->score, count, terms};
    return SEARCH_OK;
}
// Result packaging: return at most top_k matching documents.
static SearchStatus copy_results(
    const Candidate *candidates, const Match *matches,
                                    const Query *query, size_t top_k, SearchResults *results)
{
    // C10 Top-K Results: START
    size_t count = results->total_matches;
    if (count > top_k) {
        count = top_k;
    }
    // C10 Top-K Results: END

    if (count > SIZE_MAX / sizeof(SearchHit)) {
        return SEARCH_LIMIT_EXCEEDED;
    }

    results->hits = malloc(count * sizeof(SearchHit));
    if (results->hits == NULL) {
        return SEARCH_NO_MEMORY;
    }

    for (size_t i = 0; i < count; ++i) {
        SearchStatus status=SEARCH_OK;
        if(query->details)status=copy_hit(&candidates[i], matches, query, &results->hits[i]);
        else results->hits[i]=(SearchHit){candidates[i].document_id,candidates[i].score,0,NULL};
        if (status != SEARCH_OK) {
            return status;
        }
        ++results->count;
    }

    return SEARCH_OK;
} // Result copying complete; C10 enabled during integration

// Search pipeline: collect matches, merge documents, then build output.
// Document IDs are passed through from B without adding or subtracting one.
static SearchStatus select_hits(const Query *query, size_t top_k, SearchResults *results)
{
    if (query->count == 0) {
        return SEARCH_OK;
    }
    Match *matches = malloc(query->total_postings * sizeof(Match));
    if (matches == NULL) {
        return SEARCH_NO_MEMORY;
    }
    collect_matches(query, matches);

    size_t document_count = 1;
    for (size_t i = 1; i < query->total_postings; ++i) {
        if (matches[i].document_id != matches[i - 1].document_id) {
            ++document_count;
        }
    }
    if (document_count > SIZE_MAX / sizeof(Candidate)) {
        free(matches);
        return SEARCH_LIMIT_EXCEEDED;
    }
    Candidate *candidates = malloc(document_count * sizeof(Candidate));
    if (candidates == NULL) {
        free(matches);
        return SEARCH_NO_MEMORY;
    }
    results->total_matches = document_count;
    SearchStatus status = rank_documents(query, matches, candidates);
    if (status == SEARCH_OK) {
        status = copy_results(candidates, matches, query, top_k, results);
    }
    free(candidates);
    free(matches);
    return status;
}

// C1-C2: Validate input and process query words using Module A's rules.
// Initialize results with SEARCH_RESULTS_INIT before the first call.
// Successful searches replace old results; errors preserve them.
static SearchStatus search_internal(const InvertedIndex *index, const char *query_text, //C1 Query Input
                          size_t top_k, ScoringMode mode, int details, SearchResults *results)
{
    if ((mode!=SCORE_TF && mode!=SCORE_BM25) || index == NULL || index->source == NULL || query_text == NULL || top_k == 0 || results == NULL) {
        return SEARCH_INVALID_ARGUMENT;
    } //C1 complete

    Query query = {0};
    query.index = index;
    query.mode = mode;query.details=details;
    SearchResults fresh = SEARCH_RESULTS_INIT;
    QueryTokenStatus token_status = query_collect_tokens(query_text, collect_term, &query);
    SearchStatus status = query.status;
    if (token_status == QUERY_TOKEN_NO_MEMORY) {
        status = SEARCH_NO_MEMORY;
    } else if (token_status == QUERY_TOKEN_TOO_LONG) {
        status = SEARCH_LIMIT_EXCEEDED;
    } else if (token_status == QUERY_TOKEN_OK) {
        status = query.has_word ? select_hits(&query, top_k, &fresh) : SEARCH_EMPTY_QUERY;
    }
    // QUERY_TOKEN_STOPPED preserves the error recorded by collect_term().

    // Release temporary query terms after copying the output words.
    for (size_t i = 0; i < query.count; ++i) {
        free(query.terms[i].word);
    }
    free(query.terms);
    if (status != SEARCH_OK) {
        search_results_clear(&fresh);
        return status;
    }
    search_results_clear(results);
    *results = fresh;
    return SEARCH_OK;
}

// Release result-owned memory; required after use and on partial failures.
void search_results_clear(SearchResults *results)
{
    if (results == NULL) {
        return;
    }
    for (size_t i = 0; i < results->count; ++i) {
        free(results->hits[i].matched_terms);
    }
    free(results->hits);
    *results = (SearchResults)SEARCH_RESULTS_INIT;
}

/* Positive IDF BM25; fixed conventional parameters, not fitted to qrels. */
double bm25_term(size_t tf,size_t df,size_t n,size_t length,double average)
{
    if(!tf || !df || df>n || average<=0) return 0;
    double idf=log(1.0+((double)n-(double)df+0.5)/((double)df+0.5));
    return idf*((double)tf*2.2)/((double)tf+1.2*(0.25+0.75*(double)length/average));
}
/* Legacy API preserves raw TF; application explicitly selects BM25. */
SearchStatus search_query(const InvertedIndex *index,const char *query,size_t k,SearchResults *out)
{ return search_query_mode(index,query,k,SCORE_TF,out); }

SearchStatus search_query_mode(const InvertedIndex *idx,const char *q,size_t k,ScoringMode m,SearchResults *out)
{ return search_internal(idx,q,k,m,1,out); }
SearchStatus search_query_scores(const InvertedIndex *idx,const char *q,size_t k,ScoringMode m,SearchResults *out)
{ return search_internal(idx,q,k,m,0,out); }

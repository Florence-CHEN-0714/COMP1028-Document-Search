#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"

/* Statistics check local counts; full validation also checks identity relations. */
int index_get_statistics(const Index *idx, IndexStatistics *out)
{
    IndexStatistics result = {0};
    if (idx == NULL || out == NULL || idx->num_docs < 0) {
        return -1;
    }
    result.allocated_payload_bytes = sizeof(Index);
    for (const DocumentId *d = idx->documents; d; d = d->next) {
        if (d->doc_id < 0 || result.document_count >= (size_t)idx->num_docs ||
            sizeof(DocumentId) > SIZE_MAX - result.allocated_payload_bytes) {
            return -1;
        }
        result.document_count++;
        result.allocated_payload_bytes += sizeof(DocumentId);
    }
    if (result.document_count != (size_t)idx->num_docs) {
        return -1;
    }
    for (const Term *t = idx->head; t; t = t->next) {
        if (result.unique_term_count >= idx->num_terms || t->doc_count < 0 ||
            t->doc_count > idx->num_docs || t->total_freq < 0 ||
            sizeof(Term) > SIZE_MAX - result.allocated_payload_bytes) {
            return -1;
        }
        size_t length = 0;
        while (length <= t->word_length && t->word[length] != '\0') {
            if (isspace((unsigned char)t->word[length])) {
                return -1;
            }
            length++;
        }
        if (length == 0 || length != t->word_length) {
            return -1;
        }
        result.unique_term_count++;
        if (length > SIZE_MAX-sizeof(Term)-1 || sizeof(Term)+length+1 > SIZE_MAX-result.allocated_payload_bytes) return -1;
        result.allocated_payload_bytes += sizeof(Term)+length+1;
        size_t count = 0;
        int sum = 0;
        for (const Posting *p = t->postings; p; p = p->next) {
            if (count >= (size_t)t->doc_count || p->doc_id < 0 || p->freq <= 0 ||
                p->freq > INT_MAX - sum || result.posting_count == SIZE_MAX ||
                sizeof(Posting) > SIZE_MAX - result.allocated_payload_bytes) {
                return -1;
            }
            count++;
            sum += p->freq;
            result.posting_count++;
            result.allocated_payload_bytes += sizeof(Posting);
        }
        if (count != (size_t)t->doc_count || sum != t->total_freq ||
            (size_t)sum > SIZE_MAX - result.total_term_frequency) {
            return -1;
        }
        result.total_term_frequency += (size_t)sum;
        if (count > result.max_posting_length) {
            result.max_posting_length = count;
        }
    }
    if (result.unique_term_count != idx->num_terms) {
        return -1;
    }
    *out = result;
    return 0;
}

static int compare_ids(const void *left, const void *right)
{
    int a = *(const int *)left;
    int b = *(const int *)right;
    return (a > b) - (a < b);
}

static int compare_terms(const void *left, const void *right)
{
    const Term *a = *(const Term *const *)left;
    const Term *b = *(const Term *const *)right;
    return strcmp(a->word, b->word);
}

int index_validate_ex(const Index *idx)
{
    IndexStatistics statistics;
    int *documents = NULL;
    int *postings = NULL;
    const Term **terms = NULL;
    int status = -1;
    if (index_get_statistics(idx, &statistics) != 0 ||
        statistics.document_count > SIZE_MAX / sizeof(int) ||
        statistics.unique_term_count > SIZE_MAX / sizeof(Term *) ||
        statistics.max_posting_length > SIZE_MAX / sizeof(int)) {
        return -1;
    }
    if (statistics.document_count > 0) {
        documents = malloc(statistics.document_count * sizeof(int));
        if (documents == NULL) { status=-2; goto cleanup; }
    }
    if (statistics.unique_term_count > 0) {
        terms = malloc(statistics.unique_term_count * sizeof(Term *));
        if (terms == NULL) { status=-2; goto cleanup; }
    }
    if (statistics.max_posting_length > 0) {
        postings = malloc(statistics.max_posting_length * sizeof(int));
        if (postings == NULL) { status=-2; goto cleanup; }
    }
    size_t used = 0;
    for (const DocumentId *d = idx->documents; d; d = d->next) {
        documents[used++] = d->doc_id;
    }
    if (used > 1) { qsort(documents, used, sizeof(int), compare_ids); }
    for (size_t i = 1; i < used; i++) {
        if (documents[i] == documents[i - 1]) { goto cleanup; }
    }
    used = 0;
    for (const Term *t = idx->head; t; t = t->next) {
        terms[used++] = t;
    }
    if (used > 1) { qsort(terms, used, sizeof(Term *), compare_terms); }
    for (size_t i = 1; i < used; i++) {
        if (strcmp(terms[i]->word, terms[i - 1]->word) == 0) { goto cleanup; }
    }
    for (const Term *t = idx->head; t; t = t->next) {
        used = 0;
        for (const Posting *p = t->postings; p; p = p->next) {
            if (statistics.document_count == 0 ||
                bsearch(&p->doc_id, documents, statistics.document_count,
                        sizeof(int), compare_ids) == NULL) {
                goto cleanup;
            }
            postings[used++] = p->doc_id;
        }
        if (used > 1) { qsort(postings, used, sizeof(int), compare_ids); }
        for (size_t i = 1; i < used; i++) {
            if (postings[i] == postings[i - 1]) { goto cleanup; }
        }
    }
    status = 0;
cleanup:
    free(documents);
    free(terms);
    free(postings);
    return status;
}

int index_validate(const Index *idx)
{
    return index_validate_ex(idx)==0 ? 0 : -1;
}

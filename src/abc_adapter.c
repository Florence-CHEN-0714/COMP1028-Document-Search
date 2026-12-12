#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "abc_adapter.h"

const char *abc_status_message(ABCStatus status)
{
    switch (status) {
        case ABC_OK: return "success";
        case ABC_INVALID_ARGUMENT: return "invalid argument or document ID";
        case ABC_NO_MEMORY: return "not enough memory";
        case ABC_LIMIT_EXCEEDED: return "index capacity exceeded";
        case ABC_TOKEN_TOO_LONG: return "word allocation exceeds address space";
        case ABC_INVALID_INDEX: return "inconsistent index";
        case ABC_PROCESS_ERROR: return "document processing failed";
        default: return "unknown adapter status";
    }
}

static ABCStatus build_working_index(DocumentCollection *collection, const TermTable *cache, Index **out)
{
    if (collection == NULL || out == NULL || *out != NULL ||
        collection->count > collection->capacity ||
        (collection->count > 0 && collection->documents == NULL)) {
        return ABC_INVALID_ARGUMENT;
    }
    if (collection->count > INT_MAX) {
        return ABC_LIMIT_EXCEEDED;
    }
    /* Keep A's positive IDs, including non-contiguous IDs supplied by callers. */
    for (size_t i = 0; i < collection->count; i++) {
        if (collection->documents[i].id <= 0 || collection->documents[i].text == NULL) {
            return ABC_INVALID_ARGUMENT;
        }
        for (size_t j = 0; j < i; j++) {
            if (collection->documents[i].id == collection->documents[j].id) {
                return ABC_INVALID_ARGUMENT;
            }
        }
    }
    Index *idx = index_init();
    if (idx == NULL) {
        return ABC_NO_MEMORY;
    }
    TermTable table = {0};
    ABCStatus status = ABC_OK;
    for (size_t i = 0; i < collection->count; i++) {
        Document *document = &collection->documents[i];
        int processed = cache ? PROCESS_OK : analyze_document(document, &table);
        const TermTable *current=cache ? cache+i : &table;
        if (processed != PROCESS_OK) {
            status = processed == PROCESS_MEMORY_ERROR ? ABC_NO_MEMORY : ABC_PROCESS_ERROR;
            break;
        }
        /* No truncation or skipped words: reject unsupported input explicitly. */
        for (size_t j = 0; j < current->count; j++) {
            if (current->terms[j].frequency > INT_MAX) {
                status = ABC_LIMIT_EXCEEDED;
                break;
            }
        }
        if (status != ABC_OK) {
            break;
        }
        /* Register even empty documents through B's existing API. */
        if (index_build(idx, document->id, NULL, 0) != 0) {
            status = ABC_NO_MEMORY;
            break;
        }
        for (size_t j = 0; j < current->count; j++) {
            size_t frequency = current->terms[j].frequency;
            const Term *term = index_lookup(idx, current->terms[j].term);
            if (term != NULL && frequency > (size_t)(INT_MAX - term->total_freq)) {
                status = ABC_LIMIT_EXCEEDED;
                break;
            }
            /* B now transfers a complete frequency in one checked operation. */
            if (index_add_term_frequency(idx, current->terms[j].term,
                                         document->id, frequency) != 0) {
                status = ABC_NO_MEMORY;
                break;
            }
        }
        if (status != ABC_OK) {
            break;
        }
    }
    free_term_table(&table);
    if (status != ABC_OK) {
        index_free(idx);
        return status;
    }
    *out = idx;
    return ABC_OK;
}

void abc_clear_search_view(InvertedIndex *view)
{
    if (view == NULL) {
        return;
    }
    for (size_t i = 0; i < view->count; i++) {
        free(view->lists[i].postings);
    }
    free(view->lists);
    *view = (InvertedIndex){0};
}


typedef struct {size_t id,length;} DocLength;
static int doc_compare(const void *a,const void *b) {
    const DocLength *x=a,*y=b;return (x->id>y->id)-(x->id<y->id);
}
static int list_compare(const void *a,const void *b) {
    const ABCPostingList *x=a,*y=b;return strcmp(x->term->word,y->term->word);
}
ABCStatus abc_create_search_view(const Index *index,InvertedIndex *view)
{
    if(!index||!view||view->source||view->lists||view->count) return ABC_INVALID_ARGUMENT;
    int validation=index_validate_ex(index);
    if(validation!=0)return validation==-2?ABC_NO_MEMORY:ABC_INVALID_INDEX;
    if(index->num_terms>SIZE_MAX/sizeof(ABCPostingList) || (size_t)index->num_docs>SIZE_MAX/sizeof(DocLength)) return ABC_LIMIT_EXCEEDED;
    InvertedIndex fresh={0};fresh.source=index;ABCStatus status=ABC_NO_MEMORY;
    DocLength *docs=calloc(index->num_docs?(size_t)index->num_docs:1,sizeof *docs);
    if(!docs) return status;
    size_t n=0;for(const DocumentId *d=index->documents;d;d=d->next) {
        if(d->doc_id<=0){status=ABC_INVALID_INDEX;goto fail;}
        docs[n++].id=(size_t)d->doc_id;
    }
    qsort(docs,n,sizeof *docs,doc_compare);
    size_t total=0;
    for(const Term *t=index->head;t;t=t->next)for(const Posting *p=t->postings;p;p=p->next) {
        DocLength key={(size_t)p->doc_id,0};DocLength *d=bsearch(&key,docs,n,sizeof *docs,doc_compare);
        if(!d || (size_t)p->freq>SIZE_MAX-d->length || (size_t)p->freq>SIZE_MAX-total){status=ABC_LIMIT_EXCEEDED;goto fail;}
        d->length+=(size_t)p->freq;total+=(size_t)p->freq;
    }
    fresh.average_length=n?(double)total/(double)n:0;
    fresh.lists=calloc(index->num_terms?index->num_terms:1,sizeof *fresh.lists);
    if(!fresh.lists)goto fail;
    for(const Term *t=index->head;t;t=t->next) {
        ABCPostingList *list=&fresh.lists[fresh.count++];list->term=t;
        if((size_t)t->doc_count>SIZE_MAX/sizeof(CPosting)){status=ABC_LIMIT_EXCEEDED;goto fail;}
        list->postings=malloc((t->doc_count?(size_t)t->doc_count:1)*sizeof(CPosting));
        if(!list->postings)goto fail;
        for(const Posting *p=t->postings;p;p=p->next) {
            DocLength key={(size_t)p->doc_id,0};DocLength *d=bsearch(&key,docs,n,sizeof *docs,doc_compare);
            list->postings[list->count++]=(CPosting){(size_t)p->doc_id,(size_t)p->freq,d->length};
        }
    }
    qsort(fresh.lists,fresh.count,sizeof *fresh.lists,list_compare);
    free(docs);*view=fresh;return ABC_OK;
fail:
    free(docs);abc_clear_search_view(&fresh);return status;
}
const CPosting *abc_lookup_postings(const InvertedIndex *index,const char *word,size_t *count)
{
    if(!count)return NULL;
    *count=0;if(!index||!index->source||!word)return NULL;
    size_t lo=0,hi=index->count;
    while(lo<hi) {
        size_t mid=lo+(hi-lo)/2;int cmp=strcmp(word,index->lists[mid].term->word);
        if(!cmp){*count=index->lists[mid].count;return index->lists[mid].postings;}
        if(cmp<0)hi=mid;else lo=mid+1;
    }
    return NULL;
}

/* Analyze borrowed text through private metadata; publish only on success. */
ABCStatus abc_build_index_cached(DocumentCollection *collection, const TermTable *cache, Index **out)
{
    if(!collection||!out||*out||collection->count>collection->capacity||
       (collection->count&&!collection->documents))return ABC_INVALID_ARGUMENT;
    if(collection->count>INT_MAX||collection->count>SIZE_MAX/sizeof(Document))return ABC_LIMIT_EXCEEDED;
    DocumentCollection working=*collection;
    working.documents=malloc((collection->count?collection->count:1)*sizeof(Document));
    if(!working.documents)return ABC_NO_MEMORY;
    if(collection->count)memcpy(working.documents,collection->documents,collection->count*sizeof(Document));
    ABCStatus status=build_working_index(&working,cache,out);
    if(status==ABC_OK)for(size_t i=0;i<collection->count;++i){
        collection->documents[i].total_terms=working.documents[i].total_terms;
        collection->documents[i].unique_terms=working.documents[i].unique_terms;
        collection->documents[i].processed=working.documents[i].processed;
    }
    free(working.documents);return status;
}

ABCStatus abc_build_index(DocumentCollection *collection, Index **out)
{ return abc_build_index_cached(collection,NULL,out); }

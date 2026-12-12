#include "benchmark.h"
#include "report.h"
#include "../members/C/include/query_tokenizer.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "../members/B/src/safeio.h"


typedef struct { char **words; size_t count; int failed; } Words;
static void clear_words(Words *w) {
    for(size_t i=0;i<w->count;++i)free(w->words[i]);
    free(w->words);
}
static bool collect(const char *word,void *context) {
    Words *w=context;
    for(size_t i=0;i<w->count;++i)if(!strcmp(w->words[i],word))return true;
    if(w->count>=SIZE_MAX/sizeof *w->words-1){w->failed=1;return false;}
    void *p=realloc(w->words,(w->count+1)*sizeof *w->words);
    if(!p){w->failed=1;return false;}w->words=p;
    char *copy=malloc(strlen(word)+1);if(!copy){w->failed=1;return false;}
    strcpy(copy,word);w->words[w->count++]=copy;return true;
}
static int rank_compare(const void *aa,const void *bb) {
    const SearchHit *a=aa,*b=bb;
    if(a->score!=b->score)return a->score>b->score?-1:1;
    return (a->document_id>b->document_id)-(a->document_id<b->document_id);
}
/* Recompute df, document lengths and tf by scanning ALL resident raw documents.
   No inverted index, posting lists or cached per-document TermTable is used. */
SearchStatus linear_search_mode(const DocumentCollection *c,const char *query,size_t k,ScoringMode mode,SearchResults *out)
{
    if(!c||!query||!k||!out||(mode!=SCORE_TF&&mode!=SCORE_BM25))return SEARCH_INVALID_ARGUMENT;
    if(c->count>c->capacity||(c->count&&!c->documents))return SEARCH_INVALID_ARGUMENT;
    for(size_t i=0;i<c->count;++i)
        if(!c->documents[i].text||c->documents[i].id<0||strlen(c->documents[i].text)!=c->documents[i].text_length)
            return SEARCH_INVALID_ARGUMENT;
    Words w={0};SearchResults fresh=SEARCH_RESULTS_INIT;
    QueryTokenStatus token=query_collect_tokens(query,collect,&w);
    SearchStatus status=SEARCH_OK;size_t *matrix=NULL,*df=NULL,*lengths=NULL;
    if(w.failed||token==QUERY_TOKEN_NO_MEMORY)status=SEARCH_NO_MEMORY;
    else if(token!=QUERY_TOKEN_OK)status=SEARCH_LIMIT_EXCEEDED;
    else if(!w.count)status=SEARCH_EMPTY_QUERY;
    if(status!=SEARCH_OK)goto done;
    if(c->count>SIZE_MAX/sizeof(SearchHit)||c->count>SIZE_MAX/sizeof(size_t)/w.count){status=SEARCH_LIMIT_EXCEEDED;goto done;}
    matrix=calloc(c->count?c->count*w.count:1,sizeof *matrix);
    df=calloc(w.count,sizeof *df);lengths=calloc(c->count?c->count:1,sizeof *lengths);
    fresh.hits=calloc(c->count?c->count:1,sizeof *fresh.hits);
    if(!matrix||!df||!lengths||!fresh.hits){status=SEARCH_NO_MEMORY;goto done;}
    size_t total=0;
    for(size_t i=0;i<c->count;++i) {
        const Document *d=c->documents+i;
        char *copy=malloc(d->text_length+1);
        if(!copy){status=SEARCH_NO_MEMORY;goto done;}
        memcpy(copy,d->text,d->text_length+1);normalize_text(copy);char *p=copy;
        while(*p) {
            while(*p==' ')++p;
            if(!*p)break;
            char *word=p;while(*p&&*p!=' ')++p;if(*p)*p++='\0';
            if(total==SIZE_MAX){free(copy);status=SEARCH_LIMIT_EXCEEDED;goto done;}
            ++total;++lengths[i];
            for(size_t j=0;j<w.count;++j)if(!strcmp(word,w.words[j])){++matrix[i*w.count+j];break;}
        }
        free(copy);
        for(size_t j=0;j<w.count;++j)if(matrix[i*w.count+j])++df[j];
    }
    double average=c->count?(double)total/(double)c->count:0;
    for(size_t i=0;i<c->count;++i) {
        double score=0;
        for(size_t j=0;j<w.count;++j) {
            size_t tf=matrix[i*w.count+j];
            score+=mode==SCORE_TF?(double)tf:bm25_term(tf,df[j],c->count,lengths[i],average);
        }
        if(score>0)fresh.hits[fresh.count++]=(SearchHit){(size_t)c->documents[i].id,score,0,NULL};
    }
    qsort(fresh.hits,fresh.count,sizeof *fresh.hits,rank_compare);
    fresh.total_matches=fresh.count;if(fresh.count>k)fresh.count=k;
done:
    clear_words(&w);free(matrix);free(df);free(lengths);
    if(status!=SEARCH_OK){search_results_clear(&fresh);return status;}
    search_results_clear(out);*out=fresh;return SEARCH_OK;
}
SearchStatus linear_search(const DocumentCollection *c,const char *q,size_t k,SearchResults *out)
{ return linear_search_mode(c,q,k,SCORE_TF,out); }
int same_ranking(const SearchResults *a,const SearchResults *b) {
    if(!a||!b||(a->count&&!a->hits)||(b->count&&!b->hits))return 0;
    if(a->count!=b->count||a->total_matches!=b->total_matches) return 0;
    for(size_t i=0;i<a->count;++i)
        if(a->hits[i].document_id!=b->hits[i].document_id||a->hits[i].score!=b->hits[i].score) return 0;
    return 1;
}
int evaluate_ranking(const SearchResults *r,size_t k,const size_t *relevant,size_t n,Metrics *out) {
    if(!r||!out||!k||(n&&!relevant)||(r->count&&!r->hits)||r->count>r->total_matches) return -1;
    for(size_t i=0;i<n;++i) for(size_t j=0;j<i;++j) if(relevant[i]==relevant[j]) return -1;
    size_t hits=0;Metrics m={0};size_t limit=r->count<k?r->count:k;
    for(size_t i=0;i<limit;++i) {
        for(size_t j=0;j<i;++j) if(r->hits[j].document_id==r->hits[i].document_id) return -1;
        int found=0;for(size_t j=0;j<n;++j) if(r->hits[i].document_id==relevant[j]) found=1;
        if(found) {++hits;m.average_precision+=(double)hits/(double)(i+1);if(!m.reciprocal_rank)m.reciprocal_rank=1.0/(double)(i+1);}
    }
    m.precision=(double)hits/(double)k;
    m.recall=n?(double)hits/(double)n:0;
    m.average_precision=n?m.average_precision/(double)n:0;
    *out=m;return 0;
}
int benchmark_run(const System *s,const char *path,size_t rounds) {
    static const char *queries[]={"subject","aaj","zzzznonexistentbenchmarkword","space energy wind","SPACE space, energy!"};
    if(!s||!path||!s->index||!s->collection.count||rounds<5||rounds>100) return -1;
    SafeOutput output_file={0};
    FILE *f=safe_open(&output_file,path);if(!f)return -1;
    int failed=0;
    fputs("query,round,method,repetitions,seconds_per_query,matches,ranking,documents,unique_terms,top_k,clock_ticks_per_second,output_fields,queries_per_second\n",f);
    for(size_t q=0;q<sizeof queries/sizeof *queries&&!failed;++q) {
        SearchResults a=SEARCH_RESULTS_INIT,b=SEARCH_RESULTS_INIT;
        if(search_query_scores(&s->view,queries[q],s->collection.count,s->raw_tf?SCORE_TF:SCORE_BM25,&a)!=SEARCH_OK ||
           linear_search_mode(&s->collection,queries[q],s->collection.count,s->raw_tf?SCORE_TF:SCORE_BM25,&b)!=SEARCH_OK || !same_ranking(&a,&b)) failed=1;
        search_results_clear(&a);search_results_clear(&b);
        for(size_t round=0;round<rounds&&!failed;++round) for(size_t order=0;order<2&&!failed;++order) {
            int linear=(int)((round+order)%2);size_t reps=1;double elapsed=0;
            /* Adaptive repetitions avoid presenting sub-tick zeros as speedups.
               Timer includes query normalization, result allocation/ranking/free. */
            for(;;) {
                clock_t start=clock();if(start==(clock_t)-1){failed=1;break;}
                for(size_t i=0;i<reps;++i) {
                    SearchStatus st=linear?linear_search_mode(&s->collection,queries[q],10,s->raw_tf?SCORE_TF:SCORE_BM25,&a):search_query_scores(&s->view,queries[q],10,s->raw_tf?SCORE_TF:SCORE_BM25,&a);
                    if(st!=SEARCH_OK) {failed=1;break;}
                    search_results_clear(&a);
                }
                clock_t end=clock();if(end==(clock_t)-1||end<start){failed=1;break;}
                elapsed=(double)(end-start)/CLOCKS_PER_SEC;
                if(failed||elapsed>=0.05||reps>=65536)break;
                reps*=2;
            }
            if(!failed) {
                csv_text(f,queries[q]);fprintf(f,",%zu,%s,%zu,%.9f,",round+1,linear?"linear":"indexed",reps,elapsed/(double)reps);
                if(search_query_scores(&s->view,queries[q],10,s->raw_tf?SCORE_TF:SCORE_BM25,&a)!=SEARCH_OK)failed=1;
                fprintf(f,"%zu,%s,%zu,%zu,10,%ld,ID_score,%.6f\n",a.total_matches,s->raw_tf?"TF":"BM25",s->collection.count,s->index->num_terms,(long)CLOCKS_PER_SEC,elapsed>0?(double)reps/elapsed:0);search_results_clear(&a);
            }
        }
    }
    return safe_finish(&output_file,failed);
}

typedef struct {size_t query,id,grade;} Judgment;
typedef struct {size_t id;char *text;} EvalQuery;
int verify_queries(const System *s,const char *path) {
    if(!s||!path)return -1;
    FILE *f=fopen(path,"r");if(!f||!s->collection.count){if(f)fclose(f);return -1;}
    char *line=NULL;int read,failed=0;size_t count=0;
    while((read=read_alloc_line(f,&line))==1) {
        if(!*line||*line=='#'){free(line);line=NULL;continue;}
        char *tab=strchr(line,'\t');if(!tab){failed=1;break;}
        SearchResults a=SEARCH_RESULTS_INIT,b=SEARCH_RESULTS_INIT;
        if(search_query_scores(&s->view,tab+1,s->collection.count,s->raw_tf?SCORE_TF:SCORE_BM25,&a)!=SEARCH_OK||linear_search_mode(&s->collection,tab+1,s->collection.count,s->raw_tf?SCORE_TF:SCORE_BM25,&b)!=SEARCH_OK||!same_ranking(&a,&b))failed=1;
        search_results_clear(&a);search_results_clear(&b);free(line);line=NULL;if(failed)break;++count;
    }
    free(line);
    if(read<0)failed=1;
    if(fclose(f)!=0)failed=1;
    if(!failed)printf("Verified complete indexed/linear rankings for %zu queries.\n",count);
    return failed||!count?-1:0;
}
int evaluation_run(const System *s,const char *queries,const char *qrels,size_t k,const char *output) {
    if(!s||!queries||!qrels||!output)return -1;
    EvalQuery *qs=NULL;Judgment *js=NULL;size_t nq=0,nj=0;int failed=1,read;
    SafeOutput output_file={0};
    char line[8192];char *query_line=NULL;FILE *f=fopen(queries,"r"),*out=NULL;
    if(!s->index||!k||!f) {if(f)fclose(f);return -1;}
    while((read=read_alloc_line(f,&query_line))==1) {
        if(!*query_line||*query_line=='#'){free(query_line);query_line=NULL;continue;}
        char *tab=strchr(query_line,'\t');size_t id;
        if(!tab)goto done;
        *tab++='\0';
        if(parse_number(query_line,SIZE_MAX,&id)||!*tab)goto done;
        for(size_t i=0;i<nq;++i)if(qs[i].id==id)goto done;
        if(nq>=SIZE_MAX/sizeof *qs-1)goto done;
        void *p=realloc(qs,(nq+1)*sizeof *qs);if(!p)goto done;qs=p;
        qs[nq].text=malloc(strlen(tab)+1);if(!qs[nq].text)goto done;
        qs[nq].id=id;strcpy(qs[nq++].text,tab);free(query_line);query_line=NULL;
    }
    if(read<0||!nq)goto done;
    int close_status=fclose(f);f=NULL;
    if(close_status!=0)goto done;
    f=fopen(qrels,"r");if(!f)goto done;
    while((read=read_line(f,line,sizeof line))==1) {
        if(!*line||*line=='#')continue;
        char *a=strchr(line,'\t');if(!a)goto done;*a++='\0';
        char *b=strchr(a,'\t');if(!b)goto done;*b++='\0';
        Judgment j;
        if(parse_number(line,SIZE_MAX,&j.query)||parse_number(a,SIZE_MAX,&j.id)||parse_number(b,1,&j.grade))goto done;
        size_t i;for(i=0;i<nq;++i)if(qs[i].id==j.query)break;if(i==nq)goto done;
        const DocumentId *doc=s->index->documents;while(doc&&(size_t)doc->doc_id!=j.id)doc=doc->next;if(!doc)goto done;
        for(i=0;i<nj;++i)if(js[i].query==j.query&&js[i].id==j.id)goto done;
        if(nj>=SIZE_MAX/sizeof *js-1)goto done;
        void *p=realloc(js,(nj+1)*sizeof *js);if(!p)goto done;js=p;js[nj++]=j;
    }
    if(read<0)goto done;
    out=safe_open(&output_file,output);if(!out)goto done;
    fputs("query_id,k,relevant,precision_at_k,recall_at_k,rr_at_k,ap_at_k\n",out);
    Metrics sum={0};
    for(size_t i=0;i<nq;++i) {
        size_t *rel=malloc((nj?nj:1)*sizeof *rel),n=0,judged=0;
        SearchResults r=SEARCH_RESULTS_INIT;Metrics m;
        if(!rel)goto done;
        for(size_t j=0;j<nj;++j)if(js[j].query==qs[i].id){++judged;if(js[j].grade)rel[n++]=js[j].id;}
        if(!judged||search_query_mode(&s->view,qs[i].text,k,s->raw_tf?SCORE_TF:SCORE_BM25,&r)!=SEARCH_OK||evaluate_ranking(&r,k,rel,n,&m)) {
            free(rel);search_results_clear(&r);goto done;
        }
        fprintf(out,"%zu,%zu,%zu,%.9f,%.9f,%.9f,%.9f\n",qs[i].id,k,n,m.precision,m.recall,m.reciprocal_rank,m.average_precision);
        sum.precision+=m.precision;sum.recall+=m.recall;sum.reciprocal_rank+=m.reciprocal_rank;sum.average_precision+=m.average_precision;
        free(rel);search_results_clear(&r);
    }
    fprintf(out,"MACRO_MEAN,%zu,,%.9f,%.9f,%.9f,%.9f\n",k,sum.precision/nq,sum.recall/nq,sum.reciprocal_rank/nq,sum.average_precision/nq);
    failed=ferror(out)?1:0;
done:
    if(f&&fclose(f)!=0)failed=1;
    if(out&&safe_finish(&output_file,failed)!=0)failed=1;
    free(query_line);for(size_t i=0;i<nq;++i)free(qs[i].text);
    free(qs);free(js);return failed?-1:0;
}

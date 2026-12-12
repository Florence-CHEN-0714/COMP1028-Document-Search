#include "report.h"
#include <string.h>
#include "../members/B/src/safeio.h"
static const Document *document(const System *s, size_t id) {
    for (size_t i=0; i<s->collection.count; ++i)
        if ((size_t)s->collection.documents[i].id == id) return s->collection.documents+i;
    return NULL;
}
void csv_text(FILE *out, const char *text) {
    if(!out||!text)return;
    fputc('"',out);
    /* Spreadsheet text fields: neutralize formula-leading user text. */
    if (*text && strchr("=+-@\t\r\n",*text)) fputc('\'',out);
    for (; *text; ++text) { if (*text=='"') fputc('"',out); fputc(*text,out); }
    fputc('"',out);
}
void report_statistics(FILE *out, const System *s) {
    if(!out||!s)return;
    size_t tokens=0;
    fprintf(out,"Collection: %zu documents\n",s->collection.count);
    for (size_t i=0;i<s->collection.count;++i) {
        const Document *d=s->collection.documents+i; tokens+=d->total_terms;
        fprintf(out,"ID=%d bytes=%zu terms=%zu unique=%zu processed=%d path=%s\n",
                d->id,d->text_length,d->total_terms,d->unique_terms,d->processed,d->path);
    }
    fprintf(out,"Collection normalized tokens: %zu\n",tokens);
    IndexStatistics st;
    if (s->index && index_get_statistics(s->index,&st)==0)
        fprintf(out,"Index: documents=%zu unique=%zu postings=%zu tokens=%zu max_postings=%zu payload_estimate=%zu bytes\n",
            st.document_count,st.unique_term_count,st.posting_count,st.total_term_frequency,st.max_posting_length,st.allocated_payload_bytes);
    else fputs("Index: not built\n",out);
}
void report_results(FILE *out, const System *s) {
    if(!out||!s)return;
    fprintf(out,"Ranking: %s\n",s->raw_tf?"raw TF":"BM25");
    fprintf(out,"Query: %s | Top K=%zu | matches=%zu | returned=%zu\n",s->query?s->query:"",s->top_k,s->results.total_matches,s->results.count);
    if (!s->results.count) fputs("No matching documents.\n",out);
    for (size_t i=0;i<s->results.count;++i) {
        const SearchHit *h=s->results.hits+i; const Document *d=document(s,h->document_id);
        fprintf(out,"%zu. ID=%zu score=%.9g %s\n",i+1,h->document_id,h->score,d?d->path:"[index-only: path unavailable]");
    }
}
int report_export(const System *s, const char *path) {
    if(!s||!path)return -1;
    size_t len=strlen(path); SafeOutput output={0}; FILE *f=safe_open(&output,path); if (!f) return -1;
    if (len>=4 && strcmp(path+len-4,".csv")==0) {
        fprintf(f,"type,id,rank,score,total_terms,unique_terms,path_or_query\nranking,,,,,,%s\ntop_k,,,,,,%zu\nquery,,,,,,",s->raw_tf?"TF":"BM25",s->top_k); csv_text(f,s->query?s->query:""); fputc('\n',f);
        for(size_t i=0;i<s->collection.count;++i) {
            const Document *d=s->collection.documents+i;
            fprintf(f,"document,%d,,,%zu,%zu,",d->id,d->total_terms,d->unique_terms);csv_text(f,d->path);fputc('\n',f);
        }
        IndexStatistics st;
        if(s->index && index_get_statistics(s->index,&st)==0) {
            fprintf(f,"index,,,,%zu,%zu,\"documents=%zu;postings=%zu;payload_estimate=%zu\"\n",st.total_term_frequency,st.unique_term_count,st.document_count,st.posting_count,st.allocated_payload_bytes);
        }
        for(size_t i=0;i<s->results.count;++i) {
            const SearchHit *h=s->results.hits+i;const Document *d=document(s,h->document_id);
            fprintf(f,"hit,%zu,%zu,%.9g,,,",h->document_id,i+1,h->score);csv_text(f,d?d->path:"");fputc('\n',f);
        }
    } else { report_statistics(f,s);report_results(f,s); }
    return safe_finish(&output,0);
}

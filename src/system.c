#include "system.h"
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdint.h>
#include <limits.h>
#include <ctype.h>
#include "../members/B/src/safeio.h"

static void clear_analysis(System *s) {
    if(s->analysis_cache){
        for(size_t i=0;i<s->collection.count;++i)free_term_table(s->analysis_cache+i);
        free(s->analysis_cache);s->analysis_cache=NULL;
    }
}
static void clear_index(System *s) {
    search_results_clear(&s->results);
    abc_clear_search_view(&s->view);
    index_free(s->index); s->index = NULL;
    free(s->query); s->query=NULL; s->top_k = 0;
}
void system_clear(System *s) {
    if (!s) return;
    clear_analysis(s);clear_index(s); free_collection(&s->collection);
}
int system_load(System *s, const char *path) {
    if(!s||!path)return -1;
    DocumentCollection fresh = {0}; LoadReport report;
    int status = load_collection_dynamic(path, &fresh, &report);
    /* Reject partial loads so a mistyped manifest cannot silently alter IDs. */
    if (status != COLLECTION_OK) {
        fprintf(stderr, "Collection rejected: %s\n", collection_status_message(status));
        free_collection(&fresh); return -1;
    }
    if(fresh.count>SIZE_MAX/sizeof(TermTable)){free_collection(&fresh);return -1;}
    TermTable *cache=calloc(fresh.count?fresh.count:1,sizeof *cache);
    if(!cache){free_collection(&fresh);return -1;}
    /* Statistics are available immediately after loading, before B is built. */
    for (size_t i=0; i<fresh.count; ++i) {
        int processed=analyze_document(fresh.documents+i,cache+i);
        if (processed!=PROCESS_OK) {
            fprintf(stderr,"Collection analysis: %s\n",process_status_message(processed));
            for(size_t j=0;j<fresh.count;++j)free_term_table(cache+j);
            free(cache);free_collection(&fresh);return -1;
        }
    }
    system_clear(s); s->collection = fresh;s->analysis_cache=cache;
    return 0;
}
int system_build(System *s) {
    Index *fresh = NULL; InvertedIndex view = {0};
    if (!s) return -1;
    if (!s->collection.count) {fputs("Build requires a loaded nonempty collection.\n",stderr);return -1;}
    if(s->collection.count>s->collection.capacity||!s->collection.documents)return -1;
    if(s->collection.count>SIZE_MAX/sizeof(Document))return -1;
    Document *saved=malloc(s->collection.count*sizeof(Document));
    if(!saved)return -1;
    memcpy(saved,s->collection.documents,s->collection.count*sizeof(Document));
    ABCStatus status = abc_build_index_cached(&s->collection,s->analysis_cache, &fresh);
    if (status == ABC_OK) status = abc_create_search_view(fresh, &view);
    if (status != ABC_OK) {
        memcpy(s->collection.documents,saved,s->collection.count*sizeof(Document));
        free(saved);
        fprintf(stderr, "Build: %s\n", abc_status_message(status));
        abc_clear_search_view(&view); index_free(fresh); return -1;
    }
    free(saved);clear_analysis(s);
    clear_index(s); s->index = fresh; s->view = view; return 0;
}
static int restore_legacy(System *s, const char *path) {
    if(!s||!path)return -1;
    Index *fresh = index_load(path); InvertedIndex view = {0};
    if (!fresh) return -1;
    if (abc_create_search_view(fresh, &view) != ABC_OK) { index_free(fresh); return -1; }
    /* INDEX 2 has no path/content identity: detach the collection to prevent
       accidentally labeling a foreign index with stale document filenames. */
    system_clear(s); s->index = fresh; s->view = view; return 0;
}
int system_search(System *s, const char *query, size_t k) {
    if (!s || !query || !k) return -1;
    if (!s->index) {fputs("Search requires an index: build or load one first.\n",stderr);return -1;}
    char *fresh_query=malloc(strlen(query)+1);
    if(!fresh_query)return -1;
    strcpy(fresh_query,query);
    SearchStatus status=search_query_mode(&s->view,fresh_query,k,s->raw_tf?SCORE_TF:SCORE_BM25,&s->results);
    if(status!=SEARCH_OK) {
        fprintf(stderr,"Search failed: %s; previous results retained.\n",status==SEARCH_EMPTY_QUERY?"query contains no searchable letters":status==SEARCH_NO_MEMORY?"not enough memory":status==SEARCH_LIMIT_EXCEEDED?"capacity exceeded":"invalid argument");
        free(fresh_query);return -1;
    }
    free(s->query);s->query=fresh_query;s->top_k=k;return 0;
}
static void discard_line(FILE *in) {int ch;while((ch=fgetc(in))!=EOF&&ch!='\n'){} }
int read_alloc_line(FILE *in,char **out) {
    if(!in||!out)return -1;
    size_t n=0,cap=128;char *p=malloc(cap);int ch;
    if(!p){discard_line(in);return -1;}
    while((ch=fgetc(in))!=EOF&&ch!='\n') {
        if(!ch){free(p);discard_line(in);return -1;}
        if(n+1==cap){
            if(cap>SIZE_MAX/2){free(p);discard_line(in);return -1;}
            char *grown=realloc(p,cap*2);if(!grown){free(p);discard_line(in);return -1;}p=grown;cap*=2;
        }
        p[n++]=(char)ch;
    }
    if(ferror(in)){free(p);return -1;}
    if(ch==EOF&&!n){free(p);return 0;}
    if(n&&p[n-1]=='\r')--n;
    p[n]=0;*out=p;return 1;
}

int read_line(FILE *in, char *buffer, size_t capacity) {
    size_t n = 0; int ch, overflow = 0;
    if (!in || !buffer || capacity < 2) return -1;
    while ((ch = fgetc(in)) != EOF && ch != '\n') {
        if (ch == 0) overflow = 1;
        if (n+1 < capacity) buffer[n++] = (char)ch; else overflow = 1;
    }
    if (ferror(in)) return -1;
    if (ch == EOF && n == 0 && !overflow) return 0;
    if (n && buffer[n-1] == '\r') --n;
    buffer[n] = '\0'; return overflow ? -1 : 1;
}
int parse_number(const char *text, size_t maximum, size_t *value) {
    char *end; unsigned long long n;
    if (!text || !value || !isdigit((unsigned char)*text)) return -1;
    errno = 0; n = strtoull(text, &end, 10);
    if (errno || *end || n > SIZE_MAX || n > maximum) return -1;
    *value = (size_t)n; return 0;
}

/* SYSTEM 1 owns metadata and raw text in the same staged file as INDEX 2.
   This is an integrity checksum, not a cryptographic/authentication mechanism. */
static uint32_t snapshot_hash(const Document *d) {
    uint32_t h=UINT32_C(2166136261);
    uint64_t fields[]={(uint64_t)d->id,d->text_length,strlen(d->path),d->total_terms,d->unique_terms};
    for(size_t i=0;i<sizeof fields/sizeof *fields;++i)for(unsigned j=0;j<8;++j){h^=(uint32_t)((fields[i]>>(j*8))&255);h*=UINT32_C(16777619);}
    for(const unsigned char *p=(const unsigned char *)d->path;*p;++p){h^=*p;h*=UINT32_C(16777619);}
    for(size_t i=0;i<d->text_length;++i){h^=(unsigned char)d->text[i];h*=UINT32_C(16777619);}
    return h;
}
static int snapshot_validate(const System *s);
int system_save(const System *s,const char *path) {
    if(!s||!s->index||!path)return -1;
    if(!s->collection.count)return index_save(s->index,path);
    if(s->collection.count>s->collection.capacity||!s->collection.documents)return -1;
    for(size_t i=0;i<s->collection.count;++i){
        const Document *d=s->collection.documents+i;
        if(!d->text||!memchr(d->path,0,sizeof d->path)||strlen(d->text)!=d->text_length)return -1;
    }
    /* Validate before reserving output: never replace a good snapshot with an
       internally consistent index that describes different words/frequencies. */
    if(snapshot_validate(s)){
        fputs("Cannot save snapshot: index/text validation failed.\n",stderr);return -1;
    }
    SafeOutput output={0};FILE *f=safe_open(&output,path);if(!f)return -1;
    fprintf(f,"SYSTEM 1\n%d\n%zu\n",s->raw_tf!=0,s->collection.count);
    for(size_t i=0;i<s->collection.count;++i){
        const Document *d=s->collection.documents+i;size_t length=strlen(d->path);
        fprintf(f,"%d\n%zu\n%zu\n%zu\n%zu\n%u\n",d->id,d->text_length,length,d->total_terms,d->unique_terms,(unsigned)snapshot_hash(d));
        fwrite(d->path,1,length,f);fputc('\n',f);
        fwrite(d->text,1,d->text_length,f);fputc('\n',f);
    }
    return safe_finish(&output,index_write_stream(s->index,f));
}
static int snapshot_number(FILE *f,size_t maximum,size_t *out) {
    char line[64];return read_line(f,line,sizeof line)!=1||parse_number(line,maximum,out);
}
typedef struct {Document *doc;size_t terms,unique;} SnapshotRef;
static int snapshot_compare(const void *a,const void *b) {
    const SnapshotRef *x=a,*y=b;return (x->doc->id>y->doc->id)-(x->doc->id<y->doc->id);
}
static int snapshot_validate(const System *s) {
    if(!s||!s->index||s->collection.count>s->collection.capacity||
       (s->collection.count&&!s->collection.documents)||index_validate(s->index))return -1;
    if(s->collection.count!=(size_t)s->index->num_docs||s->collection.count>SIZE_MAX/sizeof(SnapshotRef))return -1;
    SnapshotRef *refs=calloc(s->collection.count?s->collection.count:1,sizeof *refs);if(!refs)return -1;
    for(size_t i=0;i<s->collection.count;++i)refs[i].doc=s->collection.documents+i;
    qsort(refs,s->collection.count,sizeof *refs,snapshot_compare);
    int failed=0;
    for(size_t i=1;i<s->collection.count;++i)if(refs[i-1].doc->id==refs[i].doc->id)failed=1;
    for(const DocumentId *id=s->index->documents;id&&!failed;id=id->next){
        Document d={0};d.id=id->doc_id;SnapshotRef key={&d,0,0};
        if(!bsearch(&key,refs,s->collection.count,sizeof *refs,snapshot_compare))failed=1;
    }
    for(const Term *t=s->index->head;t&&!failed;t=t->next){
        if(!t->postings||t->doc_count<=0){failed=1;break;}
        for(const Posting *p=t->postings;p;p=p->next){
            Document d={0};d.id=p->doc_id;SnapshotRef key={&d,0,0};
            SnapshotRef *ref=bsearch(&key,refs,s->collection.count,sizeof *refs,snapshot_compare);
            if(!ref||(size_t)p->freq>SIZE_MAX-ref->terms){failed=1;break;}
            ref->terms+=(size_t)p->freq;++ref->unique;
        }
    }
    for(size_t i=0;i<s->collection.count;++i)if(refs[i].terms!=refs[i].doc->total_terms||refs[i].unique!=refs[i].doc->unique_terms)failed=1;
    /* Counts alone cannot bind an index to its raw text. Reuse A's tokenizer on
       a metadata copy, then require each exact term/doc/frequency relationship.
       Structural validation plus the per-document counts above excludes extra
       postings; no replacement index or retrieval algorithm is constructed. */
    for(size_t i=0;i<s->collection.count&&!failed;++i){
        const Document *d=refs[i].doc;
        if(d->id<=0||!d->text||strlen(d->text)!=d->text_length){failed=1;break;}
        Document copy=*d;TermTable table={0};
        if(analyze_document(&copy,&table)!=PROCESS_OK||copy.total_terms!=d->total_terms||copy.unique_terms!=d->unique_terms)failed=1;
        for(size_t j=0;j<table.count&&!failed;++j){
            const Term *term=index_lookup(s->index,table.terms[j].term);
            const Posting *p=term?term->postings:NULL;
            while(p&&p->doc_id!=d->id)p=p->next;
            if(!p||(size_t)p->freq!=table.terms[j].frequency)failed=1;
        }
        free_term_table(&table);
    }
    free(refs);return failed?-1:0;
}
int system_restore(System *s,const char *path) {
    if(!s||!path)return -1;
    FILE *f=fopen(path,"rb");if(!f)return -1;
    char magic[16];int read=read_line(f,magic,sizeof magic);
    if(read!=1||strcmp(magic,"SYSTEM 1")){
        int closed=fclose(f);return closed? -1:restore_legacy(s,path);
    }
    System fresh={0};size_t mode,count;
    if(snapshot_number(f,1,&mode)||snapshot_number(f,INT_MAX,&count)||!count||count>SIZE_MAX/sizeof(Document))goto fail;
    fresh.raw_tf=(int)mode;
    fresh.collection.documents=calloc(count,sizeof(Document));if(!fresh.collection.documents)goto fail;
    fresh.collection.count=fresh.collection.capacity=count;
    for(size_t i=0;i<count;++i){
        Document *d=fresh.collection.documents+i;size_t id,bytes,path_length,total,unique,checksum;
        if(snapshot_number(f,INT_MAX,&id)||!id||snapshot_number(f,SIZE_MAX-1,&bytes)||
           snapshot_number(f,sizeof d->path-1,&path_length)||snapshot_number(f,SIZE_MAX,&total)||
           snapshot_number(f,total,&unique)||snapshot_number(f,UINT32_MAX,&checksum))goto fail;
        d->id=(int)id;d->text_length=bytes;d->total_terms=total;d->unique_terms=unique;
        if(fread(d->path,1,path_length,f)!=path_length||memchr(d->path,0,path_length)||fgetc(f)!='\n')goto fail;
        d->path[path_length]=0;d->text=malloc(bytes+1);if(!d->text)goto fail;
        if(fread(d->text,1,bytes,f)!=bytes||memchr(d->text,0,bytes)||fgetc(f)!='\n')goto fail;
        d->text[bytes]=0;d->processed=1;
        if(snapshot_hash(d)!=(uint32_t)checksum)goto fail;
    }
    fresh.index=index_read_stream(f);
    if(!fresh.index||snapshot_validate(&fresh)||abc_create_search_view(fresh.index,&fresh.view)!=ABC_OK)goto fail;
    if(fclose(f)!=0){system_clear(&fresh);return -1;}
    system_clear(s);*s=fresh;return 0;
fail:
    fclose(f);system_clear(&fresh);return -1;
}

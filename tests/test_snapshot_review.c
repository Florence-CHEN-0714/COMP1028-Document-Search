#include "system.h"
#include "benchmark.h"
#include "report.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#ifdef SNAPSHOT_GUARD
#include "memory.h"
#endif

/* Self-contained regression fixtures. Never modify user corpora. */
static void path_join(char *p,size_t n,const char *dir,const char *name) {
    int len=snprintf(p,n,"%s/%s",dir,name);assert(len>0&&(size_t)len<n);
}
static void write_bytes(const char *path,const char *text,size_t n) {
    FILE *f=fopen(path,"wb");assert(f);assert(fwrite(text,1,n,f)==n);assert(!fclose(f));
}
static char *read_bytes(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");assert(f&&!fseek(f,0,SEEK_END));long length=ftell(f);assert(length>=0);rewind(f);
    char *p=malloc((size_t)length+1);assert(p);assert(fread(p,1,(size_t)length,f)==(size_t)length&&!fclose(f));
    p[length]=0;*n=(size_t)length;return p;
}
static void identical_file(const char *path,const char *expected,size_t n) {
    size_t count;char *actual=read_bytes(path,&count);assert(count==n&&!memcmp(actual,expected,n));free(actual);
}
static void unchanged(const System *s,const System *old) {
    assert(s->index==old->index&&s->view.source==old->view.source&&s->view.lists==old->view.lists);
    assert(s->collection.documents==old->collection.documents&&s->collection.count==old->collection.count);
    assert(s->results.hits==old->results.hits&&s->results.count==old->results.count&&s->results.total_matches==old->results.total_matches);
    assert(s->query==old->query&&s->top_k==old->top_k&&s->raw_tf==old->raw_tf&&s->analysis_cache==old->analysis_cache);
    assert(!strcmp(s->query,"solar")&&s->results.count==2&&s->results.hits[0].document_id==1&&s->results.hits[0].score==2);
    assert(!strcmp(s->collection.documents[0].text,"solar solar wind"));
}
static Posting *posting(Term *t,int id) {
    for(Posting *p=t->postings;p;p=p->next)if(p->doc_id==id)return p;
    assert(0);return NULL;
}
static void swap_frequencies(Index *idx) {
    Term *a=index_lookup(idx,"solar"),*b=index_lookup(idx,"wind");assert(a&&b);
    for(int id=1;id<=2;++id){Posting *x=posting(a,id),*y=posting(b,id);int n=x->freq;x->freq=y->freq;y->freq=n;}
    assert(!index_validate(idx)); /* Every global AND per-document count is unchanged. */
}
typedef int (*Writer)(const System *,const char *);
static int legacy_save(const System *s,const char *path){return index_save(s->index,path);}
static void conflict_test(const System *s,const char *dir,const char *name,Writer writer) {
    char path[4096],side[4104];path_join(path,sizeof path,dir,name);assert(!writer(s,path));
    size_t n;char *old=read_bytes(path,&n);
    const char *suffixes[]={".tmp",".bak"};
    for(size_t i=0;i<2;++i){
        snprintf(side,sizeof side,"%s%s",path,suffixes[i]);write_bytes(side,"OTHER",5);
        assert(writer(s,path)==-1);identical_file(path,old,n);identical_file(side,"OTHER",5);
        assert(!remove(side));
    }
    free(old);
}
int main(int argc,char **argv) {
    assert(argc==2||argc==3);char doc[4096],manifest[4096],good[4096],bad[4096],freq_bad[4096],legacy[4096];
    path_join(manifest,sizeof manifest,argv[1],"documents.txt");FILE *f=fopen(manifest,"w");assert(f);
    const char *texts[]={"solar solar wind","solar wind wind",""};
    for(int i=0;i<3;++i){char name[32];snprintf(name,sizeof name,"doc%d.txt",i+1);path_join(doc,sizeof doc,argv[1],name);write_bytes(doc,texts[i],strlen(texts[i]));fprintf(f,"%s\n",doc);}
    assert(!fclose(f));System s={0};s.raw_tf=1;
    assert(!system_load(&s,manifest)&&!system_build(&s)&&!system_search(&s,"solar",3));
    path_join(good,sizeof good,argv[1],"good.snapshot");assert(!system_save(&s,good));
    size_t n;char *bytes=read_bytes(good,&n),*marker=strstr(bytes,"INDEX 2\n");assert(marker);
    char *word=strstr(marker,"\nsolar ");assert(word);memcpy(word+1,"lunar",5);
    path_join(bad,sizeof bad,argv[1],"same-count-word.snapshot");write_bytes(bad,bytes,n);
    memcpy(word+1,"solar",5);
    path_join(legacy,sizeof legacy,argv[1],"frequency.idx");swap_frequencies(s.index);assert(!index_save(s.index,legacy));
    size_t tail_n;char *tail=read_bytes(legacy,&tail_n);size_t head_n=(size_t)(marker-bytes);
    path_join(freq_bad,sizeof freq_bad,argv[1],"same-count-frequency.snapshot");
    f=fopen(freq_bad,"wb");assert(f);assert(fwrite(bytes,1,head_n,f)==head_n&&fwrite(tail,1,tail_n,f)==tail_n&&!fclose(f));free(tail);swap_frequencies(s.index);
    if(argc==3&&!strcmp(argv[2],"--reproduce")){
        Term *t=index_lookup(s.index,"solar");assert(t);memcpy(t->word,"lunar",5);
        char saved[4096];path_join(saved,sizeof saved,argv[1],"inconsistent-save.snapshot");int accepted_save=system_save(&s,saved)==0;
        memcpy(t->word,"solar",5);int accepted_restore=system_restore(&s,bad)==0;
        size_t solar=0,lunar=0;
        if(accepted_restore){assert(!system_search(&s,"solar",3));solar=s.results.count;assert(!system_search(&s,"lunar",3));lunar=s.results.count;}
        printf("BASELINE accepted inconsistent save=%d restore=%d; solar matches=%zu lunar matches=%zu (raw text contains solar, no lunar)\n",accepted_save,accepted_restore,solar,lunar);
        free(bytes);system_clear(&s);return accepted_save&&accepted_restore&&solar==0&&lunar==2?0:1;
    }
    System old=s;
    assert(system_restore(&s,bad)==-1);unchanged(&s,&old);
    assert(system_restore(&s,freq_bad)==-1);unchanged(&s,&old);
    Term *term=index_lookup(s.index,"solar");assert(term);memcpy(term->word,"lunar",5);assert(!index_validate(s.index));
    assert(system_save(&s,good)==-1);memcpy(term->word,"solar",5);unchanged(&s,&old);identical_file(good,bytes,n);
    swap_frequencies(s.index);assert(system_save(&s,good)==-1);swap_frequencies(s.index);unchanged(&s,&old);identical_file(good,bytes,n);
    assert(!system_save(&s,good));identical_file(good,bytes,n);
    System loaded={0};assert(!system_restore(&loaded,good)&&loaded.collection.count==3&&loaded.raw_tf==1);
    for(int mode=0;mode<2;++mode){s.raw_tf=loaded.raw_tf=mode;
        assert(!system_search(&s,"solar wind",3)&&!system_search(&loaded,"solar wind",3)&&same_ranking(&s.results,&loaded.results));
    }system_clear(&loaded);s.raw_tf=1;assert(!system_search(&s,"solar",3));old=s;
    conflict_test(&s,argv[1],"conflict.snapshot",system_save);
    conflict_test(&s,argv[1],"conflict.csv",report_export);
    conflict_test(&s,argv[1],"conflict.idx",legacy_save);unchanged(&s,&old);
#ifdef SNAPSHOT_GUARD
    size_t live=abc_test_live();int success=0;
    for(long budget=0;budget<300;++budget){
        abc_test_fail_after(budget);int status=system_save(&s,good);abc_test_fail_after(-1);
        assert(abc_test_live()==live);unchanged(&s,&old);identical_file(good,bytes,n);
        if(!status){success=1;break;}
    }assert(success);success=0;
    for(long budget=0;budget<300;++budget){
        abc_test_fail_after(budget);int status=system_restore(&s,good);abc_test_fail_after(-1);
        if(!status){success=1;break;}
        assert(abc_test_live()==live);unchanged(&s,&old);
    }assert(success);
#endif
    assert(!system_search(&s,"solar",3)&&s.results.count==2);
    assert(!index_save(s.index,legacy)&&!system_restore(&s,legacy)&&s.collection.count==0&&s.index);
    assert(!system_search(&s,"solar",3)&&s.results.count==2);system_clear(&s);
    /* Version 1 remains supported; it has no document metadata. */
    static const char v1[]="INDEX 1\n1 1\nsolar 2 1\n1 2\n";
    write_bytes(legacy,v1,sizeof v1-1);assert(!system_restore(&s,legacy)&&!system_search(&s,"solar",3)&&s.results.count==1);
    system_clear(&s);free(bytes);
#ifdef SNAPSHOT_GUARD
    abc_test_check_memory();assert(abc_test_live()==0);puts("PASS snapshot review guarded live allocations=0");
#endif
    puts("PASS snapshot review: equal-count word/frequency tampering rejected on save+restore, old state/files preserved; TF/BM25, empty document, INDEX1/2 and staging paths.");return 0;
}

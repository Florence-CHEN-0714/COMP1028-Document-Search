#include "system.h"
#include "benchmark.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#ifdef BENCHMARK_GUARD
#include "memory.h"
#endif

static char input[4096],output[4096],other[4104];
static void join(char *out,size_t cap,const char *dir,const char *name) {
    int n=snprintf(out,cap,"%s/%s",dir,name);assert(n>0&&(size_t)n<cap);
}
static void write_file(const char *path,const char *text,size_t n) {
    FILE *f=fopen(path,"wb");assert(f&&fwrite(text,1,n,f)==n&&!fclose(f));
}
static char *read_file(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");assert(f&&!fseek(f,0,SEEK_END));
    long size=ftell(f);assert(size>=0);rewind(f);char *bytes=malloc((size_t)size+1);assert(bytes);
    assert(fread(bytes,1,(size_t)size,f)==(size_t)size&&!fclose(f));
    bytes[size]=0;*n=(size_t)size;return bytes;
}
static void identical(const char *path,const char *bytes,size_t n) {
    size_t length;char *actual=read_file(path,&length);
    assert(length==n&&!memcmp(actual,bytes,n));free(actual);
}
static void unchanged(const System *s,const System *old) {
    assert(s->collection.documents==old->collection.documents&&s->collection.count==old->collection.count);
    assert(s->index==old->index&&s->view.source==old->view.source&&s->view.lists==old->view.lists);
    assert(s->results.hits==old->results.hits&&s->results.count==old->results.count&&s->results.total_matches==old->results.total_matches);
    assert(s->query==old->query&&s->top_k==old->top_k&&s->raw_tf==old->raw_tf&&s->analysis_cache==old->analysis_cache);
    assert(!strcmp(s->query,"solar")&&s->results.count==2&&s->results.hits[0].document_id==1);
    assert((!strcmp(s->collection.documents[0].text,"Solar energy solar.\r\n")||
            !strcmp(s->collection.documents[0].text,"Solar energy solar.\n"))&&!index_validate(s->index));
#ifdef BENCHMARK_GUARD
    abc_test_check_memory();
#endif
}
static void rejected(System *s,const System *old,const char *bytes,size_t n) {
    write_file(input,bytes,n);write_file(output,"ORIGINAL",8);
    assert(benchmark_run_file(s,input,output,5)==-1);
    identical(output,"ORIGINAL",8);identical(input,bytes,n);unchanged(s,old);
    snprintf(other,sizeof other,"%s.tmp",output);assert(!fopen(other,"rb"));
}
int main(int argc,char **argv) {
    assert(argc==2);System s={0};
    assert(!system_load(&s,"config/sample_documents.txt")&&!system_build(&s)&&!system_search(&s,"solar",5));
    System old=s;join(input,sizeof input,argv[1],"queries.tsv");join(output,sizeof output,argv[1],"benchmark.csv");
    const char *bad[]={"","# comments only\n \t\r\n","1 solar\n","\tsolar\n","0\tsolar\n","-1\tsolar\n","+1\tsolar\n"," 1\tsolar\n","184467440737095516160\tsolar\n","1\t\n","1\t123 !!!\n","1\tsolar\n01\twind\n","1\tsolar\nwrong\n"};
    for(size_t i=0;i<sizeof bad/sizeof *bad;++i)rejected(&s,&old,bad[i],strlen(bad[i]));
    const char nul[]="1\tsolar\n2\twind\0hidden\n";rejected(&s,&old,nul,sizeof nul-1);
    assert(benchmark_run_file(&s,"missing-benchmark-query-file.tsv",output,5)==-1);
    assert(benchmark_run_file(&s,argv[1],output,5)==-1);identical(output,"ORIGINAL",8);
    const char *valid="\xef\xbb\xbf# comment\r\n \t\r\n17\tSoLaR, \"wind\"!\r\n42\tzzzznomatchword";
    write_file(input,valid,strlen(valid));
    assert(benchmark_run_file(NULL,input,output,5)==-1);
    assert(benchmark_run_file(&s,NULL,output,5)==-1&&benchmark_run_file(&s,input,NULL,5)==-1);
    assert(benchmark_run_file(&s,input,output,4)==-1&&benchmark_run_file(&s,input,output,101)==-1);
    assert(benchmark_run_file(&s,input,input,5)==-1);identical(input,valid,strlen(valid));
    System empty={0};assert(benchmark_run_file(&empty,input,output,5)==-1);
    const char *suffixes[]={".tmp",".bak"};
    for(size_t i=0;i<2;++i) {
        snprintf(other,sizeof other,"%s%s",output,suffixes[i]);write_file(other,"BLOCKER",7);
        assert(benchmark_run_file(&s,input,output,5)==-1);identical(output,"ORIGINAL",8);
        identical(other,"BLOCKER",7);assert(!remove(other));unchanged(&s,&old);
    }
#ifdef BENCHMARK_GUARD
    size_t live=abc_test_live();
    for(long budget=0;budget<65;++budget) {
        abc_test_fail_after(budget);int result=benchmark_run_file(&s,input,output,5);abc_test_fail_after(-1);
        assert(result==-1&&abc_test_live()==live);unchanged(&s,&old);identical(output,"ORIGINAL",8);
        snprintf(other,sizeof other,"%s.tmp",output);assert(!fopen(other,"rb"));
    }
    puts("PASS 65 targeted allocation failures: state/output preserved, live allocations unchanged");
#endif
    for(int mode=0;mode<2;++mode) {
        s.raw_tf=mode;old=s;join(output,sizeof output,argv[1],mode?"file_tf.csv":"file_bm25.csv");
        assert(!benchmark_run_file(&s,input,output,5));unchanged(&s,&old);
    }
    join(output,sizeof output,argv[1],"legacy.csv");assert(!benchmark_run(&s,output,5));unchanged(&s,&old);
    /* More than one vector capacity, repeated text and CSV formula protection. */
    FILE *f=fopen(input,"wb");assert(f);
    for(size_t i=1;i<=9;++i)fprintf(f,"%zu\t+zzzznomatchword\n",i);
    assert(!fclose(f));join(output,sizeof output,argv[1],"grow.csv");assert(!benchmark_run_file(&s,input,output,5));
    /* A full 64 KiB single token must not be truncated to the old 64-byte limit. */
    size_t length=65536;char *long_query=malloc(length+4);assert(long_query);
    memcpy(long_query,"9\t",2);memset(long_query+2,'a',length);long_query[length+2]='\n';long_query[length+3]=0;
    write_file(input,long_query,length+3);join(output,sizeof output,argv[1],"long.csv");
    assert(!benchmark_run_file(&s,input,output,5));identical(input,long_query,length+3);free(long_query);unchanged(&s,&old);
    system_clear(&s);
#ifdef BENCHMARK_GUARD
    abc_test_check_memory();assert(abc_test_live()==0);puts("PASS guarded final live allocations=0");
#endif
    puts("PASS benchmark query-file parsing, recovery, state, staging, CSV and legacy API");return 0;
}

#include "system.h"
#include "benchmark.h"
#include <string.h>
#include <time.h>
int main(int argc,char **argv) {
    int raw_tf=0;
    if(argc>1&&!strcmp(argv[argc-1],"--tf")){raw_tf=1;--argc;}
    if(argc==1)return interface_run();
    System s={0};s.raw_tf=raw_tf;int status=-1;
    printf("Ranking: %s\n",raw_tf?"raw TF":"BM25");
    int is_benchmark=!strcmp(argv[1],"--benchmark");
    if(((argc==4||argc==5)&&is_benchmark)||(argc==7&&strcmp(argv[1],"--evaluate")==0)||(argc==6&&strcmp(argv[1],"--validate")==0)) {
        clock_t start=clock();
        if(system_load(&s,argv[2])||system_build(&s))goto done;
        clock_t end=clock();
        IndexStatistics st;
        if(index_get_statistics(s.index,&st))goto done;
        printf("Collection/index: documents=%zu terms=%zu postings=%zu tokens=%zu estimated_payload=%zu build_seconds=%.6f\n",st.document_count,st.unique_term_count,st.posting_count,st.total_term_frequency,st.allocated_payload_bytes,(double)(end-start)/CLOCKS_PER_SEC);
        if(is_benchmark)status=argc==5?benchmark_run_file(&s,argv[3],argv[4],5):benchmark_run(&s,argv[3],5);
        else if(argc==7) {size_t k;if(!parse_number(argv[5],1000000,&k)&&k)status=evaluation_run(&s,argv[3],argv[4],k,argv[6]);}
        else {
            size_t ks[]={5,10,20,s.collection.count};char path[4096];
            status=verify_queries(&s,argv[3]);
            for(size_t i=0;i<4&&!status;++i) {
                int len=snprintf(path,sizeof path,"%s_K%zu.csv",argv[5],ks[i]);
                if(len<0||(size_t)len>=sizeof path){status=-1;break;}
                status=evaluation_run(&s,argv[3],argv[4],ks[i],path);
            }
        }
    } else fputs("Usage: search.exe [--benchmark manifest [queries.tsv] output.csv | --evaluate manifest queries.tsv qrels.tsv K output.csv | --validate manifest queries.tsv qrels.tsv output_prefix] [--tf]\n",stderr);
done:
    system_clear(&s);if(status)fputs("Batch operation failed.\n",stderr);return status?1:0;
}

#include "system.h"
#include "report.h"
#include "benchmark.h"
#include <stdint.h>
#include <stdlib.h>

static int prompt(const char *label,char *buf,size_t n) {
    fputs(label,stdout);fflush(stdout);int r=read_line(stdin,buf,n);
    if(r<0)fputs("Input too long or invalid.\n",stderr);
    return r;
}
int interface_run(void) {
    System s={0};char line[4096],path[4096],extra[4096];size_t option,k;int r;
    for(;;) {
        printf("\nDocument Search | documents=%zu index=%s results=%zu\n",s.collection.count,s.index?"ready":"not built",s.results.count);
        puts(s.raw_tf?"Ranking: raw TF (baseline)":"Ranking: BM25 (default)");
        puts("1 Load collection  2 Build index  3 Statistics  4 Search\n5 View document  6 Export TXT/CSV  7 Save index  8 Load index\n9 Benchmark  10 Evaluate qrels  11 Toggle BM25/TF  0 Exit");
        r=prompt("Choice: ",line,sizeof line);if(!r)break;if(r<0){if(ferror(stdin))break;continue;}
        if(parse_number(line,11,&option)) {puts("Invalid choice (0-11).");continue;}
        if(!option)break;
        int status=-1;
        switch(option) {
        case 11:
            s.raw_tf=!s.raw_tf;search_results_clear(&s.results);free(s.query);s.query=NULL;s.top_k=0;
            puts(s.raw_tf?"Ranking: raw TF":"Ranking: BM25");status=0;break;
        case 1:
            if(prompt("Document manifest: ",path,sizeof path)==1)status=system_load(&s,path);
            break;
        case 2:status=system_build(&s);break;
        case 3:report_statistics(stdout,&s);status=0;break;
        case 4: {
            char *query=NULL;fputs("Query: ",stdout);fflush(stdout);
            int read=read_alloc_line(stdin,&query);
            if(read!=1){free(query);break;}
            if(prompt("Top K (1-1000000): ",extra,sizeof extra)==1&&!parse_number(extra,1000000,&k)&&k) {
                status=system_search(&s,query,k);if(!status)report_results(stdout,&s);
            } else puts("Top K must be an integer from 1 to 1000000.");
            free(query);break;
        }
        case 5:
            if(prompt("Document ID: ",line,sizeof line)!=1||parse_number(line,SIZE_MAX,&k))break;
            for(size_t i=0;i<s.collection.count;++i)if((size_t)s.collection.documents[i].id==k){preview_document(s.collection.documents+i,2000);status=0;break;}
            if(status)puts("Document ID is unavailable in the loaded collection (index-only mode has no previews).");
            break;
        case 6:
            if(prompt("Output path (.csv or .txt; existing file is replaced): ",path,sizeof path)==1)status=report_export(&s,path);
            break;
        case 7:
            if(s.index&&prompt("Index output path (existing file is replaced): ",path,sizeof path)==1)status=system_save(&s,path);
            break;
        case 8:
            puts("SYSTEM snapshots restore paths, text and ranking mode; legacy INDEX files load in index-only mode.");
            if(prompt("Index input path: ",path,sizeof path)==1)status=system_restore(&s,path);
            break;
        case 9:
            if(!s.index||!s.collection.count){puts("Benchmark requires a loaded collection and its index.");break;}
            if(prompt("Queries TSV (blank = built-in 5-query suite): ",extra,sizeof extra)!=1)break;
            if(prompt("Benchmark CSV output path: ",path,sizeof path)==1)
                status=*extra?benchmark_run_file(&s,extra,path,5):benchmark_run(&s,path,5);
            break;
        case 10:
            if(prompt("Queries TSV: ",path,sizeof path)!=1)break;
            if(prompt("Qrels TSV: ",extra,sizeof extra)!=1)break;
            if(prompt("K: ",line,sizeof line)!=1||parse_number(line,1000000,&k)||!k)break;
            if(prompt("Evaluation CSV output path: ",line,sizeof line)==1)status=evaluation_run(&s,path,extra,k,line);
            break;
        }
        puts(status==0?"Operation completed.":"Operation failed. Check input, files and required loaded/built state.");
        if(feof(stdin)||ferror(stdin))break;
    }
    system_clear(&s);return 0;
}

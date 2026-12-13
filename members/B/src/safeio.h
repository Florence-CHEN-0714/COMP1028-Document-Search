#ifndef SAFE_OUTPUT_H
#define SAFE_OUTPUT_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
/* Portable C11 staged replacement. Write/close failures preserve destination.
   Not a filesystem transaction: a power loss between renames can leave .bak.
   Existing .tmp/.bak files cause failure, never silent overwriting. */
typedef struct { FILE *file; char *temporary; char *backup; const char *target; } SafeOutput;
/* MSVCRT lacks C11's x mode. This console application is single-process;
   simultaneous writers to the same output path are not supported. */
static inline FILE *safe_reserve(const char *path) {
    FILE *existing=fopen(path,"rb");
    if(existing){
        fclose(existing);errno=EEXIST;
        fprintf(stderr,"Save blocked: staging file already exists: %s\n",path);
        return NULL;
    }
    if(errno!=ENOENT){
        fprintf(stderr,"Cannot access staging path: %s (%s)\n",path,strerror(errno));return NULL;
    }
    FILE *reserved=fopen(path,"wb");
    if(!reserved)fprintf(stderr,"Cannot create staging file: %s (%s)\n",path,strerror(errno));
    return reserved;
}
static inline FILE *safe_open(SafeOutput *s,const char *path) {
    *s=(SafeOutput){0};
    if(!path || strlen(path)>SIZE_MAX-5)return NULL;
    size_t n=strlen(path)+5;
    s->temporary=malloc(n);s->backup=malloc(n);s->target=path;
    if(!s->temporary||!s->backup)goto fail;
    snprintf(s->temporary,n,"%s.tmp",path);snprintf(s->backup,n,"%s.bak",path);
    s->file=safe_reserve(s->temporary);
    if(!s->file)goto fail;
    return s->file;
fail:
    free(s->temporary);free(s->backup);*s=(SafeOutput){0};return NULL;
}
static inline int safe_finish(SafeOutput *s,int failed) {
    if(!s->file)return -1;
    if(ferror(s->file))failed=1;
    if(fclose(s->file)!=0)failed=1;
    s->file=NULL;
    if(!failed) {
        FILE *old=fopen(s->target,"rb");
        if(old) {
            if(fclose(old)!=0)failed=1;
            FILE *reservation=failed?NULL:safe_reserve(s->backup);
            if(!reservation)failed=1;
            else if(fclose(reservation)!=0){remove(s->backup);failed=1;}
            else {
                if(remove(s->backup)!=0||rename(s->target,s->backup)!=0)failed=1;
                else if(rename(s->temporary,s->target)!=0) {
                    /* If rollback also fails, retain .bak for manual recovery. */
                    (void)rename(s->backup,s->target);failed=1;
                } else if(remove(s->backup)!=0)failed=1;
            }
        } else if(errno!=ENOENT||rename(s->temporary,s->target)!=0)failed=1;
    }
    if(failed)remove(s->temporary);
    free(s->temporary);free(s->backup);*s=(SafeOutput){0};return failed?-1:0;
}
#endif

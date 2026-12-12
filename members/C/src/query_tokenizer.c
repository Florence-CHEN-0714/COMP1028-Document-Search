#include "../include/query_tokenizer.h"
#include "tokenizer.h"
#include <stdlib.h>
#include <string.h>
QueryTokenStatus query_collect_tokens(const char *text, bool (*visitor)(const char *,void *),void *context)
{
    size_t size=strlen(text)+1; char *copy=malloc(size);
    if(!copy) return QUERY_TOKEN_NO_MEMORY;
    memcpy(copy,text,size); normalize_text(copy);
    char *p=copy; QueryTokenStatus status=QUERY_TOKEN_OK;
    while(*p) {
        while(*p==' ') ++p;
        if(!*p) break;
        char *word=p; while(*p && *p!=' ') ++p;
        if(*p) *p++='\0';
        if(!visitor(word,context)) { status=QUERY_TOKEN_STOPPED; break; }
    }
    free(copy); return status;
}

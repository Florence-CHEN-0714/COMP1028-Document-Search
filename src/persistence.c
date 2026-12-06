#include <stdio.h>
#include <string.h>
#include "persistence.h"

#define STR_(x) #x
#define STR(x)  STR_(x)

//saving

int index_save(const Index *idx, const char *filename)
{
    if (idx == NULL || filename == NULL) {
        return -1;
    }

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "INDEX 1\n");
    fprintf(fp, "%d %zu\n", idx->num_docs, idx->num_terms);

    for (const Term *t = idx->head; t != NULL; t = t->next) {
        fprintf(fp, "%s %d\n", t->word, t->total_freq);

        for (const Posting *p = t->postings; p != NULL; p = p->next) {
            fprintf(fp, "%d %d\n", p->doc_id, p->freq);
        }
    }
    fclose(fp);
    return 0;
}
//loading
Index index_load(Index *idx, char *filename){
    if (idx == NULL || filename == NULL) {
        return -1;
    }
    idx ->head = NULL;

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return -1;
    }

    int version;
    if (fscanf(fp, "INDEX %d", &version) != 1) { 
        fclose(fp); 
        return -1; 
    }

    if (fscanf(fp, "%d %zu", &idx->num_docs, &idx->num_terms) != 2) {
        fclose(fp); 
        return -1; 
    }
    //terms
    Term *tail= NULL; 
    //for every term
    for (size_t i=0; i < idx->num_terms; i++){
        char word[256];
        int total_freq;
       
        if(fscanf(fp,"%255s %d", word, &total_freq)!=2){ //error check to make sure both variables are read
            fclose(fp);
            return -1;
        }  
        Term *t = malloc(sizeof(Term));

        if (t == NULL){ //Check if malloc succeeded
            fclose(fp);
            return -1;

        }

        strcpy(t->word, word); //copy word into word in struct Term
        t->total_freq = total_freq;
        t->postings = NULL;
        t->next = NULL;

        if(tail==NULL){
            idx->head=t; //idx's head field points at t
        }else{
            tail->next=t;// tail's next field points at t
        }

        tail=t; //tail points at t
        
        

        //posting
            Posting *ptail = NULL;

            int freq_sum=0;

            while(freq_sum<total_freq){
                int doc_id, freq;
                if(fscanf(fp, "%d %d", &doc_id, &freq)!=2){
                    fclose(fp);
                    return -1;
                }
                Posting *p = malloc(sizeof(Posting));

                if(p==NULL){
                    fclose(fp);
                    return -1;
                }

                p -> doc_id= doc_id;
                p -> freq = freq;
                p -> next = NULL;

                if(ptail==NULL){
                    t->postings=p;
                }else{
                    ptail->next=p;
                }
                ptail=p;
                freq_sum=freq+freq_sum;

            }
    }

        fclose(fp);
        return 0;
    }



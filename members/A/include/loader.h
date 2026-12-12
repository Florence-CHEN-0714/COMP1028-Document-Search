#ifndef LOADER_H
#define LOADER_H

#include "common.h"

enum LoadStatus {
    LOAD_OK,
    LOAD_OPEN_ERROR,
    LOAD_READ_ERROR,
    LOAD_TOO_LARGE,
    LOAD_BAD_ARGUMENT,
    LOAD_MEMORY_ERROR,
    LOAD_INVALID_TEXT,
    LOAD_PATH_TOO_LONG
};

enum CollectionStatus {
    COLLECTION_OK,
    COLLECTION_PARTIAL,
    COLLECTION_EMPTY,
    COLLECTION_ALL_FAILED,
    COLLECTION_OPEN_ERROR,
    COLLECTION_READ_ERROR,
    COLLECTION_CAPACITY_ERROR,
    COLLECTION_PATH_TOO_LONG,
    COLLECTION_BAD_ARGUMENT,
    COLLECTION_MEMORY_ERROR,
    COLLECTION_INVALID_LIST
};

typedef struct {
    size_t attempted;
    size_t loaded;
    size_t failed;
} LoadReport;

void init_document(Document *document);
void free_document(Document *document);
void init_collection(DocumentCollection *collection);
void free_collection(DocumentCollection *collection);
const char *load_status_message(int status);
const char *collection_status_message(int status);
int load_document(const char *path, int id, Document *document);
int load_collection(const char *list_path, Document documents[], int capacity);
int load_collection_with_report(const char *list_path, Document documents[],
                                int capacity, LoadReport *report);
int load_collection_dynamic(const char *list_path, DocumentCollection *collection,
                            LoadReport *report);
Document *find_document_by_id(Document documents[], int count, int id);
void print_document_summary(const Document *document);
void preview_document(const Document *document, size_t max_chars);

#endif

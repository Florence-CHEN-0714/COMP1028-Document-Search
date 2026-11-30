#ifndef LOADER_H
#define LOADER_H

#include "common.h"

enum LoadStatus {
    LOAD_OK,
    LOAD_OPEN_ERROR,
    LOAD_READ_ERROR,
    LOAD_TOO_LARGE,
    LOAD_BAD_ARGUMENT
};

int load_document(const char *path, int id, Document *document);
int load_collection(const char *list_path, Document documents[], int capacity);
Document *find_document_by_id(Document documents[], int count, int id);
void print_document_summary(const Document *document);
void preview_document(const Document *document, size_t max_chars);

#endif

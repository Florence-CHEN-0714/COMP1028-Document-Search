#include <stdio.h>
#include <string.h>
#include "loader.h"

int load_document(const char *path, int id, Document *document)
{
    FILE *file;
    int ch;
    size_t length = 0;
    int status = LOAD_OK;

    if (path == NULL || document == NULL || id <= 0) {
        return LOAD_BAD_ARGUMENT;
    }
    if (path[0] == '\0' || strlen(path) >= MAX_PATH_LENGTH) {
        return LOAD_BAD_ARGUMENT;
    }
    file = fopen(path, "r");
    if (file == NULL) {
        return LOAD_OPEN_ERROR;
    }
    while ((ch = fgetc(file)) != EOF) {
        if (length == MAX_TEXT_LENGTH - 1) {
            status = LOAD_TOO_LARGE;
            break;
        }
        if (ch == '\0') {
            status = LOAD_BAD_ARGUMENT;
            break;
        }
        document->text[length] = (char)ch;
        length++;
    }
    if (ferror(file)) {
        status = LOAD_READ_ERROR;
    }
    if (fclose(file) != 0) {
        status = LOAD_READ_ERROR;
    }
    document->text[length] = '\0';
    if (status != LOAD_OK) {
        document->text[0] = '\0';
        return status;
    }
    document->id = id;
    strcpy(document->path, path);
    document->total_terms = 0;
    document->unique_terms = 0;
    document->processed = 0;
    return LOAD_OK;
}

int load_collection(const char *list_path, Document documents[], int capacity)
{
    FILE *list;
    char path[MAX_PATH_LENGTH + 2];
    size_t length;
    int count = 0;
    int status;

    if (list_path == NULL || documents == NULL || capacity <= 0) {
        return -1;
    }
    list = fopen(list_path, "r");
    if (list == NULL) {
        fprintf(stderr, "Cannot open collection list: %s\n", list_path);
        return -1;
    }
    while (fgets(path, sizeof(path), list) != NULL) {
        length = strcspn(path, "\r\n");
        path[length] = '\0';
        if (length == 0) {
            continue;
        }
        if (length >= MAX_PATH_LENGTH || count == capacity) {
            fprintf(stderr, "Collection path or document capacity exceeded.\n");
            fclose(list);
            return -1;
        }
        status = load_document(path, count + 1, &documents[count]);
        if (status == LOAD_OK) {
            count++;
        } else {
            fprintf(stderr, "Skipped: %s (load status %d)\n", path, status);
        }
    }
    if (ferror(list)) {
        fprintf(stderr, "Cannot read collection list.\n");
        fclose(list);
        return -1;
    }
    if (fclose(list) != 0) {
        return -1;
    }
    return count;
}

Document *find_document_by_id(Document documents[], int count, int id)
{
    int i;

    if (documents == NULL || count < 0 || id <= 0) {
        return NULL;
    }
    for (i = 0; i < count; i++) {
        if (documents[i].id == id) {
            return &documents[i];
        }
    }
    return NULL;
}

void print_document_summary(const Document *document)
{
    if (document == NULL) {
        return;
    }
    printf("ID: %d | Path: %s\n", document->id, document->path);
    if (document->processed) {
        printf("Total terms: %zu | Unique terms: %zu\n",
               document->total_terms, document->unique_terms);
    } else {
        printf("Text statistics: not available\n");
    }
}

void preview_document(const Document *document, size_t max_chars)
{
    size_t i = 0;

    if (document == NULL) {
        return;
    }
    if (document->text[0] == '\0') {
        puts("(empty document)");
        return;
    }
    while (i < max_chars && document->text[i] != '\0') {
        putchar(document->text[i]);
        i++;
    }
    if (i > 0 && document->text[i - 1] != '\n') {
        putchar('\n');
    }
    if (document->text[i] != '\0') {
        puts("[preview truncated]");
    }
}

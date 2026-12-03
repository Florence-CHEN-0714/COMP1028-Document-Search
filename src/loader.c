#include <stdio.h>
#include <string.h>
#include "loader.h"

const char *load_status_message(int status)
{
    switch (status) {
        case LOAD_OK:
            return "Document loaded successfully";
        case LOAD_OPEN_ERROR:
            return "Cannot open document";
        case LOAD_READ_ERROR:
            return "Cannot read or close document";
        case LOAD_TOO_LARGE:
            return "Document exceeds the text capacity";
        case LOAD_BAD_ARGUMENT:
            return "Invalid argument or unsupported text content";
        default:
            return "Unknown document loading status";
    }
}

const char *collection_status_message(int status)
{
    switch (status) {
        case COLLECTION_OK:
            return "All documents loaded successfully";
        case COLLECTION_PARTIAL:
            return "Some documents could not be loaded";
        case COLLECTION_EMPTY:
            return "The document list contains no paths";
        case COLLECTION_ALL_FAILED:
            return "None of the listed documents could be loaded";
        case COLLECTION_OPEN_ERROR:
            return "Cannot open the document list";
        case COLLECTION_READ_ERROR:
            return "Cannot read or close the document list";
        case COLLECTION_CAPACITY_ERROR:
            return "Document array capacity exceeded";
        case COLLECTION_PATH_TOO_LONG:
            return "A document path is too long";
        case COLLECTION_BAD_ARGUMENT:
            return "Invalid collection argument";
        default:
            return "Unknown collection loading status";
    }
}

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
    LoadReport report;
    int status;

    status = load_collection_with_report(list_path, documents, capacity, &report);
    if (status == COLLECTION_OK || status == COLLECTION_PARTIAL ||
        status == COLLECTION_EMPTY || status == COLLECTION_ALL_FAILED) {
        return (int)report.loaded;
    }

    fprintf(stderr, "%s\n", collection_status_message(status));
    return -1;
}

int load_collection_with_report(const char *list_path, Document documents[],
                                int capacity, LoadReport *report)
{
    FILE *list;
    char path[MAX_PATH_LENGTH + 2];
    size_t length;
    int status = COLLECTION_OK;
    int document_status;

    if (report == NULL) {
        return COLLECTION_BAD_ARGUMENT;
    }
    report->attempted = 0;
    report->loaded = 0;
    report->failed = 0;

    if (list_path == NULL || documents == NULL || capacity <= 0) {
        return COLLECTION_BAD_ARGUMENT;
    }
    if (list_path[0] == '\0') {
        return COLLECTION_BAD_ARGUMENT;
    }
    list = fopen(list_path, "r");
    if (list == NULL) {
        return COLLECTION_OPEN_ERROR;
    }
    while (fgets(path, sizeof(path), list) != NULL) {
        length = strcspn(path, "\r\n");
        path[length] = '\0';
        if (length == 0) {
            continue;
        }
        if (length >= MAX_PATH_LENGTH) {
            status = COLLECTION_PATH_TOO_LONG;
            break;
        }
        if (report->loaded == (size_t)capacity) {
            status = COLLECTION_CAPACITY_ERROR;
            break;
        }

        report->attempted++;
        document_status = load_document(path, (int)report->loaded + 1,
                                        &documents[report->loaded]);
        if (document_status == LOAD_OK) {
            report->loaded++;
        } else {
            report->failed++;
            fprintf(stderr, "Skipped: %s (%s)\n", path,
                    load_status_message(document_status));
        }
    }
    if (ferror(list)) {
        status = COLLECTION_READ_ERROR;
    }
    if (fclose(list) != 0) {
        status = COLLECTION_READ_ERROR;
    }
    if (status != COLLECTION_OK) {
        return status;
    }
    if (report->attempted == 0) {
        return COLLECTION_EMPTY;
    }
    if (report->loaded == 0) {
        return COLLECTION_ALL_FAILED;
    }
    if (report->failed > 0) {
        return COLLECTION_PARTIAL;
    }
    return COLLECTION_OK;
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

#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "loader.h"

void init_document(Document *document)
{
    if (document != NULL) {
        document->id = 0;
        document->path[0] = '\0';
        document->text = NULL;
        document->text_length = 0;
        document->total_terms = 0;
        document->unique_terms = 0;
        document->processed = 0;
    }
}

void free_document(Document *document)
{
    if (document != NULL) {
        free(document->text);
        init_document(document);
    }
}

void init_collection(DocumentCollection *collection)
{
    if (collection != NULL) {
        collection->documents = NULL;
        collection->count = 0;
        collection->capacity = 0;
    }
}

void free_collection(DocumentCollection *collection)
{
    size_t i;
    if (collection != NULL) {
        for (i = 0; i < collection->count; i++) {
            free_document(&collection->documents[i]);
        }
        free(collection->documents);
        init_collection(collection);
    }
}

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
            return "Document exceeds the addressable text capacity";
        case LOAD_BAD_ARGUMENT:
            return "Invalid document argument";
        case LOAD_MEMORY_ERROR:
            return "Cannot allocate document memory";
        case LOAD_INVALID_TEXT:
            return "Embedded NUL byte in text";
        case LOAD_PATH_TOO_LONG:
            return "Document path is too long";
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
        case COLLECTION_MEMORY_ERROR:
            return "Cannot allocate collection memory";
        case COLLECTION_INVALID_LIST:
            return "Embedded NUL byte in the document list";
        default:
            return "Unknown collection loading status";
    }
}

int load_document(const char *path, int id, Document *document)
{
    Document result = {0};
    FILE *file;
    char *grown;
    size_t capacity = 4096;
    int ch;
    int status = LOAD_OK;

    if (path == NULL || document == NULL || path[0] == '\0' || id <= 0) {
        return LOAD_BAD_ARGUMENT;
    }
    if (strlen(path) >= MAX_PATH_LENGTH) {
        return LOAD_PATH_TOO_LONG;
    }
    file = fopen(path, "rb");
    if (file == NULL) {
        return LOAD_OPEN_ERROR;
    }
    result.text = malloc(capacity);
    if (result.text == NULL) {
        fclose(file);
        return LOAD_MEMORY_ERROR;
    }
    while ((ch = fgetc(file)) != EOF) {
        if (ch == '\0') {
            status = LOAD_INVALID_TEXT;
            break;
        }
        if (result.text_length == capacity - 1) {
            if (capacity > SIZE_MAX / 2) {
                status = LOAD_TOO_LARGE;
                break;
            }
            grown = realloc(result.text, capacity * 2);
            if (grown == NULL) {
                status = LOAD_MEMORY_ERROR;
                break;
            }
            result.text = grown;
            capacity *= 2;
        }
        result.text[result.text_length] = (char)ch;
        result.text_length++;
    }
    if (ferror(file)) {
        status = LOAD_READ_ERROR;
    }
    if (fclose(file) != 0) {
        status = LOAD_READ_ERROR;
    }
    if (status != LOAD_OK) {
        free_document(&result);
        return status;
    }
    result.text[result.text_length] = '\0';
    result.id = id;
    strcpy(result.path, path);
    free_document(document);
    *document = result;
    return LOAD_OK;
}

static int read_list_line(FILE *file, char line[], size_t capacity)
{
    size_t length = 0;
    int ch;
    while ((ch = fgetc(file)) != EOF && ch != '\n') {
        if (ch == '\0') {
            return -2;
        }
        if (length == capacity - 1) {
            return -1;
        }
        line[length] = (char)ch;
        length++;
    }
    line[length] = '\0';
    if (ferror(file)) {
        return -3;
    }
    if (ch == EOF && length == 0) {
        return 0;
    }
    return 1;
}

static int resolve_path(const char *list_path, const char *entry, char path[])
{
    const char *p;
    size_t prefix = 0;
    size_t length = strlen(entry);
    int absolute = entry[0] == '/' || entry[0] == '\\' ||
                   (length >= 2 && entry[1] == ':');
    if (!absolute) {
        for (p = list_path; *p != '\0'; p++) {
            if (*p == '/' || *p == '\\') {
                prefix = (size_t)(p - list_path) + 1;
            }
        }
    }
    if (prefix >= MAX_PATH_LENGTH || length >= MAX_PATH_LENGTH - prefix) {
        return 0;
    }
    memcpy(path, list_path, prefix);
    memcpy(path + prefix, entry, length + 1);
    return 1;
}

static int read_collection(const char *list_path, DocumentCollection *result,
                           LoadReport *report, size_t limit)
{
    Document document = {0};
    Document *grown;
    FILE *list;
    char line[MAX_PATH_LENGTH + 5];
    char path[MAX_PATH_LENGTH];
    char *entry;
    size_t length;
    size_t line_number = 0;
    size_t next_capacity;
    int line_status;
    int document_status;
    int status = COLLECTION_OK;

    list = fopen(list_path, "rb");
    if (list == NULL) {
        return COLLECTION_OPEN_ERROR;
    }
    while ((line_status = read_list_line(list, line, sizeof(line))) == 1) {
        line_number++;
        entry = line;
        if (line_number == 1 && strlen(entry) >= 3 &&
            memcmp(entry, "\xEF\xBB\xBF", 3) == 0) {
            entry += 3;
        }
        while (isspace((unsigned char)*entry)) {
            entry++;
        }
        length = strlen(entry);
        while (length > 0 && isspace((unsigned char)entry[length - 1])) {
            length--;
            entry[length] = '\0';
        }
        if (length == 0) {
            continue;
        }
        if (!resolve_path(list_path, entry, path)) {
            status = COLLECTION_PATH_TOO_LONG;
            break;
        }
        if (result->count == limit) {
            status = COLLECTION_CAPACITY_ERROR;
            break;
        }
        if (report->attempted == SIZE_MAX) {
            status = COLLECTION_CAPACITY_ERROR;
            break;
        }
        report->attempted++;
        document_status = load_document(path, (int)result->count + 1, &document);
        if (document_status != LOAD_OK) {
            report->failed++;
            fprintf(stderr, "List line %zu: %s (%s)\n", line_number, path,
                    load_status_message(document_status));
            if (document_status == LOAD_MEMORY_ERROR) {
                status = COLLECTION_MEMORY_ERROR;
                break;
            }
            if (document_status == LOAD_TOO_LARGE) {
                status = COLLECTION_CAPACITY_ERROR;
                break;
            }
            continue;
        }
        if (result->count == result->capacity) {
            if (result->capacity > SIZE_MAX / 2) {
                status = COLLECTION_CAPACITY_ERROR;
            } else {
                if (result->capacity == 0) {
                    next_capacity = 8;
                } else {
                    next_capacity = result->capacity * 2;
                }
                if (next_capacity > limit) {
                    next_capacity = limit;
                }
                if (next_capacity > SIZE_MAX / sizeof(*grown)) {
                    status = COLLECTION_CAPACITY_ERROR;
                } else {
                    grown = realloc(result->documents, next_capacity * sizeof(*grown));
                    if (grown == NULL) {
                        status = COLLECTION_MEMORY_ERROR;
                    } else {
                        result->documents = grown;
                        result->capacity = next_capacity;
                    }
                }
            }
            if (status != COLLECTION_OK) {
                report->failed++;
                break;
            }
        }
        result->documents[result->count] = document;
        init_document(&document);
        result->count++;
        report->loaded++;
    }
    if (line_status == -1) {
        status = COLLECTION_PATH_TOO_LONG;
    } else if (line_status == -2) {
        status = COLLECTION_INVALID_LIST;
    } else if (line_status == -3 || ferror(list)) {
        status = COLLECTION_READ_ERROR;
    }
    if (fclose(list) != 0) {
        status = COLLECTION_READ_ERROR;
    }
    free_document(&document);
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

static int collection_completed(int status)
{
    return status == COLLECTION_OK || status == COLLECTION_PARTIAL ||
           status == COLLECTION_EMPTY || status == COLLECTION_ALL_FAILED;
}

static void clear_report(LoadReport *report)
{
    report->attempted = 0;
    report->loaded = 0;
    report->failed = 0;
}

int load_collection_dynamic(const char *list_path, DocumentCollection *collection,
                            LoadReport *report)
{
    DocumentCollection result = {0};
    int status;
    if (report == NULL) {
        return COLLECTION_BAD_ARGUMENT;
    }
    clear_report(report);
    if (list_path == NULL || list_path[0] == '\0' || collection == NULL) {
        return COLLECTION_BAD_ARGUMENT;
    }
    status = read_collection(list_path, &result, report, INT_MAX);
    if (!collection_completed(status)) {
        free_collection(&result);
        return status;
    }
    free_collection(collection);
    *collection = result;
    return status;
}

int load_collection_with_report(const char *list_path, Document documents[],
                                int capacity, LoadReport *report)
{
    DocumentCollection result = {0};
    size_t i;
    int status;
    if (report == NULL) {
        return COLLECTION_BAD_ARGUMENT;
    }
    clear_report(report);
    if (list_path == NULL || list_path[0] == '\0' || documents == NULL || capacity <= 0) {
        return COLLECTION_BAD_ARGUMENT;
    }
    status = read_collection(list_path, &result, report, (size_t)capacity);
    if (!collection_completed(status)) {
        free_collection(&result);
        return status;
    }
    for (i = 0; i < (size_t)capacity; i++) {
        free_document(&documents[i]);
    }
    for (i = 0; i < result.count; i++) {
        documents[i] = result.documents[i];
    }
    free(result.documents);
    return status;
}

int load_collection(const char *list_path, Document documents[], int capacity)
{
    LoadReport report;
    int status = load_collection_with_report(list_path, documents, capacity, &report);
    if (collection_completed(status)) {
        return (int)report.loaded;
    }
    fprintf(stderr, "%s\n", collection_status_message(status));
    return -1;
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
    printf("Text bytes: %zu\n", document->text_length);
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
    if (document->text == NULL) {
        puts("(document not loaded)");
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

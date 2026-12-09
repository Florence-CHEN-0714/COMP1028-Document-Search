#include <stdint.h>
#include <stdio.h>
#include "loader.h"
#include "tokenizer.h"

int main(int argc, char *argv[])
{
    DocumentCollection collection = {0};
    TermTable table = {0};
    LoadReport report;
    const char *list_path = "documents.txt";
    size_t total = 0;
    size_t processed = 0;
    size_t i;
    int status;
    int failed = 0;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [document-list.txt]\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        list_path = argv[1];
    }
    status = load_collection_dynamic(list_path, &collection, &report);
    printf("Loading result: %s\n", collection_status_message(status));
    printf("Attempted: %zu | Loaded: %zu | Failed: %zu\n",
           report.attempted, report.loaded, report.failed);
    if (status != COLLECTION_OK && status != COLLECTION_PARTIAL) {
        free_collection(&collection);
        return 1;
    }
    if (status == COLLECTION_PARTIAL) {
        failed = 1;
    }
    for (i = 0; i < collection.count; i++) {
        status = analyze_document(&collection.documents[i], &table);
        print_document_summary(&collection.documents[i]);
        if (status != PROCESS_OK) {
            fprintf(stderr, "Cannot analyze ID %d: %s\n",
                    collection.documents[i].id, process_status_message(status));
            failed = 1;
            continue;
        }
        if (collection.documents[i].total_terms > SIZE_MAX - total) {
            fprintf(stderr, "Total term count exceeds size_t capacity\n");
            failed = 1;
            break;
        }
        total += collection.documents[i].total_terms;
        processed++;
    }
    printf("Successfully processed documents: %zu\n", processed);
    printf("Total terms in successfully processed documents: %zu\n", total);
    free_term_table(&table);
    free_collection(&collection);
    return failed;
}

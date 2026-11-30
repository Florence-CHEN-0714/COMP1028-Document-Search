#include <stdio.h>
#include "loader.h"
#include "tokenizer.h"

int main(void)
{
    static Document documents[MAX_DOCUMENTS];
    static TermTable table;
    Document *selected;
    size_t total = 0;
    size_t j;
    int count;
    int i;
    int status;
    int failed = 0;

    count = load_collection("documents.txt", documents, MAX_DOCUMENTS);

    if (count < 0) {
        return 1;
    }

    printf("Loaded documents: %d\n", count);

    for (i = 0; i < count; i++) {
        status = analyze_document(&documents[i], &table);

        print_document_summary(&documents[i]);

        if (status != PROCESS_OK) {
            fprintf(stderr, "Cannot analyze ID %d (status %d)\n",
                    documents[i].id, status);
            failed = 1;
            continue;
        }

        total += documents[i].total_terms;

        puts("Term frequencies (first 10 unique terms):");

        for (j = 0; j < table.count && j < 10; j++) {
            printf("  %s: %zu\n",
                   table.terms[j].term,
                   table.terms[j].frequency);
        }
    }

    printf("Total terms in successfully processed documents: %zu\n", total);

    selected = find_document_by_id(documents, count, 1);

    if (selected != NULL) {
        puts("Preview of ID 1 (up to 60 characters):");
        preview_document(selected, 60);
    }

    return failed;
}
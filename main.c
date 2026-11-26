#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "loader.h"
#include "tokenizer.h"

static void run_self_tests(TermTable *table)
{
    static Document document;
    char token[4];
    size_t position = 0;

    document.id = 7;
    strcpy(document.text, "Space space, SHUTTLE! 123");
    assert(analyze_document(&document, table) == PROCESS_OK);
    assert(document.total_terms == 3 && document.unique_terms == 2);
    assert(document.processed == 1 && table->count == 2);
    assert(strcmp(table->terms[0].term, "space") == 0);
    assert(table->terms[0].frequency == 2);
    assert(strcmp(table->terms[1].term, "shuttle") == 0);
    assert(table->terms[1].frequency == 1);
    assert(strcmp(document.text, "Space space, SHUTTLE! 123") == 0);
    assert(analyze_document(&document, table) == PROCESS_OK);
    assert(document.total_terms == 3 && table->terms[0].frequency == 2);
    assert(find_document_by_id(&document, 1, 7) == &document);
    assert(find_document_by_id(&document, 1, 99) == NULL);
    document.text[0] = '\0';
    assert(analyze_document(&document, table) == PROCESS_OK);
    assert(document.processed == 1 && document.total_terms == 0);
    assert(document.unique_terms == 0 && table->count == 0);
    strcpy(document.text, "123 !!!\n\t");
    assert(analyze_document(&document, table) == PROCESS_OK);
    assert(document.total_terms == 0 && table->count == 0);
    memset(document.text, 'a', MAX_TERM_LENGTH);
    document.text[MAX_TERM_LENGTH] = '\0';
    assert(analyze_document(&document, table) == PROCESS_TOKEN_TOO_LONG);
    assert(document.processed == 0 && table->count == 0);
    assert(document.total_terms == 0 && document.unique_terms == 0);
    assert(next_token("abcdef ok", &position, token, sizeof(token)) == -1);
    assert(next_token("abcdef ok", &position, token, sizeof(token)) == 1);
    assert(strcmp(token, "ok") == 0);
    puts("Self-tests passed.");
}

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

    run_self_tests(&table);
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
            printf("  %s: %zu\n", table.terms[j].term, table.terms[j].frequency);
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

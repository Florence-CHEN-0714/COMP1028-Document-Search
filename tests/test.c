#include <stdio.h>
#include <string.h>
#include "loader.h"
#include "tokenizer.h"

static int checks = 0;
static int failures = 0;

static void check(int condition, const char *name)
{
    checks++;

    if (condition) {
        printf("PASS: %s\n", name);
    } else {
        failures++;
        printf("FAIL: %s\n", name);
    }
}

static void run_self_tests(TermTable *table)
{
    static Document document;
    char token[4];
    size_t position = 0;

    document.id = 7;
    strcpy(document.text, "Space space, SHUTTLE! 123");

    check(analyze_document(&document, table) == PROCESS_OK,
          "Normal text: processing succeeds");

    check(document.total_terms == 3 && document.unique_terms == 2,
          "Normal text: 3 total terms and 2 unique terms");

    check(document.processed == 1 && table->count == 2,
          "Normal text: processed flag and table count");

    check(strcmp(table->terms[0].term, "space") == 0,
          "First term: space");

    check(table->terms[0].frequency == 2,
          "Frequency of space: 2");

    check(strcmp(table->terms[1].term, "shuttle") == 0,
          "Second term: shuttle");

    check(table->terms[1].frequency == 1,
          "Frequency of shuttle: 1");

    check(strcmp(document.text, "Space space, SHUTTLE! 123") == 0,
          "Original text is preserved");

    check(analyze_document(&document, table) == PROCESS_OK,
          "Repeated processing succeeds");

    check(document.total_terms == 3 && table->terms[0].frequency == 2,
          "Repeated processing does not accumulate counts");

    check(find_document_by_id(&document, 1, 7) == &document,
          "Document ID 7 is found");

    check(find_document_by_id(&document, 1, 99) == NULL,
          "Document ID 99 is not found");

    document.text[0] = '\0';

    check(analyze_document(&document, table) == PROCESS_OK,
          "Empty text: processing succeeds");

    check(document.processed == 1 && document.total_terms == 0,
          "Empty text: processed with zero total terms");

    check(document.unique_terms == 0 && table->count == 0,
          "Empty text: no unique terms or table entries");

    strcpy(document.text, "123 !!!\n\t");

    check(analyze_document(&document, table) == PROCESS_OK,
          "Non-letter text: processing succeeds");

    check(document.total_terms == 0 && table->count == 0,
          "Non-letter text: no terms");

    memset(document.text, 'a', MAX_TERM_LENGTH);
    document.text[MAX_TERM_LENGTH] = '\0';

    check(analyze_document(&document, table) == PROCESS_TOKEN_TOO_LONG,
          "Overlong word: error is reported");

    check(document.processed == 0 && table->count == 0,
          "Overlong word: no completed result");

    check(document.total_terms == 0 && document.unique_terms == 0,
          "Overlong word: document counts are zero");

    check(next_token("abcdef ok", &position, token, sizeof(token)) == -1,
          "Small token buffer: long word is rejected");

    check(next_token("abcdef ok", &position, token, sizeof(token)) == 1,
          "Small token buffer: next word is read");

    check(strcmp(token, "ok") == 0,
          "Small token buffer: next word is ok");
}

static size_t get_test_frequency(const TermTable *table, const char *term)
{
    size_t i;

    for (i = 0; i < table->count; i++) {
        if (strcmp(table->terms[i].term, term) == 0) {
            return table->terms[i].frequency;
        }
    }

    return 0;
}

static void run_document_tests(TermTable *table)
{
    static Document document;
    static char original[MAX_TEXT_LENGTH];
        const char *paths[] = {
        "docs/doc01.txt",
        "docs/doc02.txt",
        "docs/doc03.txt"
    };
    const size_t expected_total[] = {1918, 1306, 238};
    const size_t expected_unique[] = {861, 586, 142};
    const size_t expected_space[] = {29, 15, 1};
    const size_t expected_shuttle[] = {16, 20, 0};
    int i;
    int status;

    for (i = 0; i < 3; i++) {
        printf("\nTesting: %s\n", paths[i]);

        status = load_document(paths[i], i + 1, &document);
        check(status == LOAD_OK, "Real document: loading succeeds");

        if (status != LOAD_OK) {
            printf("Load status: %d\n", status);
            continue;
        }

        check(document.id == i + 1 && strcmp(document.path, paths[i]) == 0,
              "Real document: ID and path are correct");

        strcpy(original, document.text);

        status = analyze_document(&document, table);
        check(status == PROCESS_OK, "Real document: processing succeeds");

        if (status != PROCESS_OK) {
            printf("Process status: %d\n", status);
            continue;
        }

        printf("Total: %zu | Unique: %zu | space: %zu | shuttle: %zu\n",
               document.total_terms, document.unique_terms,
               get_test_frequency(table, "space"),
               get_test_frequency(table, "shuttle"));

        check(document.processed == 1 &&
              document.total_terms == expected_total[i] &&
              document.unique_terms == expected_unique[i] &&
              table->count == expected_unique[i],
              "Real document: term counts are correct");

        check(get_test_frequency(table, "space") == expected_space[i],
              "Real document: frequency of space is correct");

        check(get_test_frequency(table, "shuttle") == expected_shuttle[i],
              "Real document: frequency of shuttle is correct");

        check(strcmp(document.text, original) == 0,
              "Real document: original text is preserved");

        status = analyze_document(&document, table);
        check(status == PROCESS_OK,
              "Real document: repeated processing succeeds");

        if (status != PROCESS_OK) {
            printf("Process status: %d\n", status);
            continue;
        }

        check(document.processed == 1 &&
              document.total_terms == expected_total[i] &&
              document.unique_terms == expected_unique[i] &&
              table->count == expected_unique[i] &&
              get_test_frequency(table, "space") == expected_space[i] &&
              get_test_frequency(table, "shuttle") == expected_shuttle[i] &&
              strcmp(document.text, original) == 0,
              "Real document: repeated processing preserves results");
    }
}

int main(void)
{
    static TermTable table;

    run_self_tests(&table);
    run_document_tests(&table);

    printf("Checks: %d | Passed: %d | Failed: %d\n",
           checks, checks - failures, failures);

    if (failures > 0) {
        return 1;
    }

    return 0;
}
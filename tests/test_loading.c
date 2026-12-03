#include <stdio.h>
#include <string.h>
#include "loader.h"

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

static void check_collection(const char *path, int capacity,
                             int expected_status, size_t expected_attempted,
                             size_t expected_loaded, size_t expected_failed)
{
    static Document documents[3];
    LoadReport report = {99, 99, 99};
    int status;

    printf("\nCase: %s | Capacity: %d\n", path, capacity);
    status = load_collection_with_report(path, documents, capacity, &report);
    check(status == expected_status, "Collection status");
    check(report.attempted == expected_attempted, "Attempted count");
    check(report.loaded == expected_loaded, "Loaded count");
    check(report.failed == expected_failed, "Failed count");
    check(report.attempted == report.loaded + report.failed,
          "Attempted equals loaded plus failed");
}

int main(void)
{
    static Document documents[3];
    LoadReport report;
    int status;

    check_collection("tests/loader_cases/valid.txt", 3,
                     COLLECTION_OK, 3, 3, 0);
    check_collection("tests/loader_cases/partial.txt", 3,
                     COLLECTION_PARTIAL, 3, 2, 1);
    check_collection("tests/loader_cases/all_failed.txt", 3,
                     COLLECTION_ALL_FAILED, 2, 0, 2);
    check_collection("tests/loader_cases/empty.txt", 3,
                     COLLECTION_EMPTY, 0, 0, 0);
    check_collection("tests/loader_cases/blank_lines.txt", 3,
                     COLLECTION_EMPTY, 0, 0, 0);
    check_collection("tests/loader_cases/not_present_list.txt", 3,
                     COLLECTION_OPEN_ERROR, 0, 0, 0);
    check_collection("tests/loader_cases/valid.txt", 1,
                     COLLECTION_CAPACITY_ERROR, 1, 1, 0);
    check_collection("tests/loader_cases/long_path.txt", 3,
                     COLLECTION_PATH_TOO_LONG, 0, 0, 0);
    check_collection("tests/loader_cases/valid.txt", 0,
                     COLLECTION_BAD_ARGUMENT, 0, 0, 0);
    check_collection("tests/loader_cases/valid.txt", -1,
                     COLLECTION_BAD_ARGUMENT, 0, 0, 0);
    check_collection("", 3, COLLECTION_BAD_ARGUMENT, 0, 0, 0);

    report.attempted = 99;
    report.loaded = 99;
    report.failed = 99;
    status = load_collection_with_report(NULL, documents, 3, &report);
    check(status == COLLECTION_BAD_ARGUMENT, "NULL list path is rejected");
    check(report.attempted == 0 && report.loaded == 0 && report.failed == 0,
          "Invalid call resets report");

    status = load_collection_with_report("documents.txt", NULL, 3, &report);
    check(status == COLLECTION_BAD_ARGUMENT, "NULL document array is rejected");
    status = load_collection_with_report("documents.txt", documents, 3, NULL);
    check(status == COLLECTION_BAD_ARGUMENT, "NULL report is rejected");

    status = load_collection_with_report("tests/loader_cases/partial.txt",
                                         documents, 3, &report);
    check(status == COLLECTION_PARTIAL && report.loaded == 2,
          "Partial collection is available");
    check(documents[0].id == 1 && documents[1].id == 2,
          "Successful documents keep consecutive IDs");
    check(strcmp(documents[0].path, "docs/doc01.txt") == 0 &&
          strcmp(documents[1].path, "docs/doc03.txt") == 0,
          "Successful documents keep their paths");

    check(load_collection("tests/loader_cases/valid.txt", documents, 3) == 3,
          "Old interface: success returns count");
    check(load_collection("tests/loader_cases/partial.txt", documents, 3) == 2,
          "Old interface: partial result returns count");
    check(load_collection("tests/loader_cases/empty.txt", documents, 3) == 0,
          "Old interface: empty list returns zero");
    check(load_collection("tests/loader_cases/all_failed.txt", documents, 3) == 0,
          "Old interface: all failed returns zero");
    check(load_collection("tests/loader_cases/not_present_list.txt",
                          documents, 3) == -1,
          "Old interface: list error returns minus one");
    check(load_collection("tests/loader_cases/valid.txt", documents, 1) == -1,
          "Old interface: capacity error returns minus one");

    check(strcmp(load_status_message(LOAD_OPEN_ERROR),
                 "Cannot open document") == 0,
          "Document errors have readable messages");
    check(strcmp(collection_status_message(COLLECTION_EMPTY),
                 "The document list contains no paths") == 0,
          "Collection statuses have readable messages");

    printf("\nChecks: %d | Passed: %d | Failed: %d\n",
           checks, checks - failures, failures);
    if (failures > 0) {
        return 1;
    }
    return 0;
}

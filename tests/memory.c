#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "memory.h"

/* Test-only guard bytes and allocation records; never part of the library. */
#define GUARD sizeof(max_align_t)
typedef struct Allocation {
    unsigned char *raw;
    void *pointer;
    size_t size;
    struct Allocation *next;
} Allocation;
static Allocation *allocations;
static long remaining = -1;
static size_t live;

static void check_one(const Allocation *a)
{
    for (size_t i = 0; i < GUARD; i++) {
        assert(a->raw[i] == 0xa5);
        assert(a->raw[GUARD + a->size + i] == 0x5a);
    }
}

void abc_test_check_memory(void)
{
    for (Allocation *a = allocations; a; a = a->next) {
        check_one(a);
    }
}

void *abc_test_malloc(size_t size)
{
    if (remaining == 0 || size > SIZE_MAX - 2 * GUARD) {
        return NULL;
    }
    if (remaining > 0) {
        remaining--;
    }
    Allocation *a = malloc(sizeof(*a));
    if (a == NULL) {
        return NULL;
    }
    a->raw = malloc(size + 2 * GUARD);
    if (a->raw == NULL) {
        free(a);
        return NULL;
    }
    a->pointer = a->raw + GUARD;
    a->size = size;
    memset(a->raw, 0xa5, GUARD);
    memset(a->raw + GUARD + size, 0x5a, GUARD);
    a->next = allocations;
    allocations = a;
    live++;
    return a->pointer;
}

void abc_test_free(void *pointer)
{
    if (pointer == NULL) {
        return;
    }
    Allocation **link = &allocations;
    while (*link != NULL && (*link)->pointer != pointer) {
        link = &(*link)->next;
    }
    assert(*link != NULL); /* Detect unknown pointers and double frees. */
    Allocation *a = *link;
    check_one(a);
    *link = a->next;
    memset(a->raw, 0xdd, a->size + 2 * GUARD);
    free(a->raw);
    free(a);
    live--;
}

void *abc_test_calloc(size_t count, size_t size)
{
    if (size != 0 && count > SIZE_MAX / size) {
        return NULL;
    }
    size_t total = count * size;
    void *pointer = abc_test_malloc(total);
    if (pointer) {
        memset(pointer, 0, total);
    }
    return pointer;
}

void *abc_test_realloc(void *pointer, size_t size)
{
    if (pointer == NULL) {
        return abc_test_malloc(size);
    }
    if (size == 0) {
        abc_test_free(pointer);
        return NULL;
    }
    Allocation *a = allocations;
    while (a && a->pointer != pointer) {
        a = a->next;
    }
    assert(a);
    check_one(a);
    void *replacement = abc_test_malloc(size);
    if (replacement) {
        memcpy(replacement, pointer, a->size < size ? a->size : size);
        abc_test_free(pointer);
    }
    return replacement;
}

void abc_test_fail_after(long count) { remaining = count; }
size_t abc_test_live(void) { return live; }

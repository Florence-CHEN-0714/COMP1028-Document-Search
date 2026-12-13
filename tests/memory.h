#ifndef ABC_TEST_MEMORY_H
#define ABC_TEST_MEMORY_H
#include <stddef.h>
void *abc_test_malloc(size_t size);
void *abc_test_calloc(size_t count, size_t size);
void *abc_test_realloc(void *pointer, size_t size);
void abc_test_free(void *pointer);
void abc_test_fail_after(long count);
size_t abc_test_live(void);
void abc_test_check_memory(void);
#endif

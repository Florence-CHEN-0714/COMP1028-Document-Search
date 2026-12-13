#ifndef ABC_TEST_HOOKS_H
#define ABC_TEST_HOOKS_H
#include <stdlib.h>
#include "memory.h"
#define malloc abc_test_malloc
#define calloc abc_test_calloc
#define realloc abc_test_realloc
#define free abc_test_free
#endif

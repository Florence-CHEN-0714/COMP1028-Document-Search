#ifndef persistence_h
#define persistence_h

#include "index.h"

// Save
int index_save(const Index *idx, const char *filename);

// Load
Index *index_load(const char *filename);

/* Stream helpers do not close FILE; caller owns error/commit handling. */
#include <stdio.h>
int index_write_stream(const Index *,FILE *);
Index *index_read_stream(FILE *);
#endif // persistence_h

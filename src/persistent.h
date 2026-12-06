#ifndef persistence_h
#define persistence_h

#include "index.h"

// Save
int index_save(const Index *idx, const char *filename);

// Load
Index index_load(Index *idx, char *filename);

#endif // persistence_h

#ifndef D_REPORT_H
#define D_REPORT_H
#include "system.h"
void report_statistics(FILE *out, const System *s);
void report_results(FILE *out, const System *s);
int report_export(const System *s, const char *path);
void csv_text(FILE *out, const char *text);
#endif

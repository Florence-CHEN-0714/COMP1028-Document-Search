#include<stdio.h>
typedef void (*WordFn)(const char *word, void *ctx);

static void tokenize(char *text, WordFn fn, void *ctx) {
    char *start = NULL;
    size_t i;

    for (i = 0; ; i++) {
        int inWord = (text[i] != '\0') && isWordChar(&text[i]);

        if (inWord) {
            if (start == NULL) {
                start = &text[i];
            }
        } else {
            if (start != NULL) {
                char saved = text[i];
                text[i] = '\0';
                fn(start, ctx);
                text[i] = saved;
                start = NULL;
            }
            if (text[i] == '\0') {
                break;
            }
        }
    }
}

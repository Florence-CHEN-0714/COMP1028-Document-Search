
#include <stdio.h>

#define MAX_WORDS 50

int splitWords(char text[], char *words[], int maxWords);

int main(void) {

    char text[] =
        "Despite a widespread belief to the contrary, "
        "the Saturn V blueprints have not been lost. "
        "They are kept at Marshall Space Flight Center "
        "on microfilm.";

    char *words[MAX_WORDS];

    int count;
    int i;

    count = splitWords(text, words, MAX_WORDS);

    if (count == -1) {
        printf("Too many words.\n");
        return 1;
    }

    printf("Document ID: 1\n");
    printf("Words from doc01.txt:\n");

    for (i = 0; i < count; i++) {
        printf("%s\n", words[i]);
    }

    printf("Total words: %d\n", count);

    return 0;
}

int splitWords(char text[], char *words[], int maxWords) {

    int i = 0;
    int count = 0;
    int inWord = 0;

    while (text[i] != '\0') {

        if (text[i] >= 'A' && text[i] <= 'Z') {
            text[i] = text[i] - 'A' + 'a';
        }

        if (text[i] >= 'a' && text[i] <= 'z') {

            if (inWord == 0) {

                if (count == maxWords) {
                    return -1;
                }

                words[count] = &text[i];
                count++;
                inWord = 1;
            }

        } else {
            text[i] = '\0';
            inWord = 0;
        }

        i++;
    }

    return count;
}

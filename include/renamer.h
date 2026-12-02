#ifndef FUAP_RENAMER_H
#define FUAP_RENAMER_H

#include <stddef.h>
#include <string.h>
#include <stdbool.h>

enum FileFilterMode {
    FILTER_INCLUDE,
    FILTER_EXCLUDE,
    FILTER_NOFILTER
};

struct FileExtensionFilter {
    const char **extensionStrings;
    size_t extensionCount;
    enum FileFilterMode filterMode;
};

typedef struct {
    char **filenames;
    size_t count;
} FilteredFileList;

static bool stringsEqualIgnoreCase(const char *s1, const char *s2);
static bool endsWithString(const char *filename, const char *target);
int compareLengthDesc(const void *a, const void *b);
void sortArrayOfStringsByLength(char *arr[], size_t count);
bool validateFile(const char *filename, struct FileExtensionFilter filter);
FilteredFileList filterFiles(const char *filenames[], struct FileExtensionFilter filter);


#endif
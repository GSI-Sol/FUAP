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

static bool stringsEqualIgnoreCase(const char *s1, const char *s2);
static const char *getExtensionPosition(const char *filename);
static bool containsString(const char *arr[], size_t size, const char *target);
bool validateFile(const char *filename, struct FileExtensionFilter filter);

#endif
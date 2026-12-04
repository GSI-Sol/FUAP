#ifndef FUAP_RENAMER_H
#define FUAP_RENAMER_H

#include <stddef.h>
#include <stdbool.h>

enum FileFilterMode {
    FILTER_INCLUDE,
    FILTER_EXCLUDE,
    FILTER_NOFILTER
};

enum FileFilterStatus {
    FILTER_SUCCESS,
    FILTER_EMPTY_INPUT,
    FILTER_INVALID_INPUT,
    FILTER_MEMORY_ERROR
};

struct FileExtensionFilter {
    const char **extensionStrings;
    size_t extensionCount;
    enum FileFilterMode filterMode;
};

typedef struct {
    const char **filenames;
    size_t count;
    enum FileFilterStatus resultCode;

} FileFilterResult;

bool validateFile(const char *filename, struct FileExtensionFilter filter);
FileFilterResult filterFiles(const char **filenames, const size_t filecount, struct FileExtensionFilter filter);
#endif
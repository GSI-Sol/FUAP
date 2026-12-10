#ifndef FUAP_RENAMER_H
#define FUAP_RENAMER_H

#include <stddef.h>
#include <stdbool.h>

enum FileFilterMode 
{
    FILTER_INCLUDE,
    FILTER_EXCLUDE,
    FILTER_NOFILTER
};

enum FileFilterStatus 
{
    FILTER_SUCCESS,
    FILTER_EMPTY_INPUT,
    FILTER_INVALID_INPUT, 
    FILTER_MEMORY_ERROR
};

enum RenameOperation 
{
    RENAME_PREPEND_PREFIX,
    RENAME_APPEND_SUFFIX
};

enum RenameStatus 
{
    RENAME_SUCCESS,
    RENAME_INVALID_INPUT,
    RENAME_MEMORY_ERROR,
    RENAME_TRUNCATED_FILEPATH,
    RENAME_SOURCE_NOT_FOUND,
    RENAME_DESTINATION_EXISTS,
    RENAME_FILESYSTEM_ERROR
};

struct FileExtensionFilter 
{
    const char **extensionStrings;
    size_t extensionCount;
    enum FileFilterMode filterMode;
};

typedef struct 
{
    const char **filenames;
    size_t count;
    enum FileFilterStatus resultCode;

} FileFilterResult;

bool validateFile(const char *filename, struct FileExtensionFilter filter);
FileFilterResult filterFiles(const char **filenames, const size_t filecount, struct FileExtensionFilter filter);
#endif
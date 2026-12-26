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
    RENAME_INVALID_TARGET,
    RENAME_MEMORY_ERROR,
    RENAME_TRUNCATED_FILEPATH,
    RENAME_SOURCE_NOT_FOUND,
    RENAME_DESTINATION_EXISTS,
    RENAME_FILESYSTEM_ERROR
};

typedef struct 
{
    const char **extensionStrings;
    size_t extensionCount;
    enum FileFilterMode filterMode;
} FileExtensionFilter;

typedef struct 
{
    const char **filenames;
    size_t count;
    enum FileFilterStatus resultCode;

} FileFilterResult;

typedef struct
{
    const char *originalFilename;
    char *newFilename;
    enum RenameStatus status;
} RenameFileResult;

typedef struct
{
    RenameFileResult *fileResults;
    size_t count;
    size_t renamedCount;
    size_t skippedCount;
    size_t failedCount;
    enum RenameStatus resultCode;
} RenameFilesResult;

typedef struct
{
    const char *originalDirectoryName;
    char *newDirectoryName;
    enum RenameStatus status;
} RenameDirectoryResult;

typedef struct
{
    RenameDirectoryResult *directoryResults;
    size_t count;
    size_t renamedCount;
    size_t skippedCount;
    size_t failedCount;
    enum RenameStatus resultCode;
} RenameDirectoriesResult;

typedef struct
{
    const char *originalName;
    char *newName;
    enum RenameStatus status;
} RenameItemResult;

typedef struct
{
    RenameItemResult *itemResults;
    size_t count;
    size_t renamedCount;
    size_t skippedCount;
    size_t failedCount;
    enum RenameStatus resultCode;
} RenameItemsResult;

char *generateNewFilename(const char *filename, 
                          const char *text, 
                          enum RenameOperation operation);
void freeRenameFilesResult(RenameFilesResult *result);
bool validateFile(const char *filename, 
                  FileExtensionFilter filter);
FileFilterResult filterFiles(const char **filenames, 
                             const size_t filecount, 
                             FileExtensionFilter filter);
RenameFilesResult renameFiles(const char *workingDirectory, 
                              const char **filenames, 
                              const size_t filecount, 
                              const char *text, 
                              enum RenameOperation operation, 
                              bool overwrite);
void freeRenameDirectoriesResult(RenameDirectoriesResult *result);
void freeRenameItemsResult(RenameItemsResult *result);

RenameDirectoriesResult renameDirectories(
    const char *workingDirectory,
    const char **directoryNames,
    const size_t directoryCount,
    const char *text,
    enum RenameOperation operation,
    bool overwrite
);

RenameItemsResult renameItems(
    const char *workingDirectory,
    const char **items,
    const size_t itemCount,
    const char *text,
    enum RenameOperation operation,
    bool overwrite
);

#endif
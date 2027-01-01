#include <renamer.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/stat.h>
#include <errno.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
#endif

enum FilepathStatus
{
    FILEPATH_EXISTS,
    FILEPATH_NOT_FOUND,
    FILEPATH_ERROR
};

static enum FilepathStatus filepathExists(const char *filename)
{
    if (!filename)
    {
        return FILEPATH_ERROR;
    }

    struct stat buffer;
    int result;

#ifdef _WIN32
    result = stat(filename, &buffer);
#else
    result = lstat(filename, &buffer);
#endif

    if (result == 0)
    {
        return FILEPATH_EXISTS;
    }

    if (errno == ENOENT || errno == ENOTDIR)
    {
        return FILEPATH_NOT_FOUND;
    }

    return FILEPATH_ERROR;
}

static bool isRegularFile(const char *filename)
{
    if (!filename)
    {
        return false;
    }

#ifdef _WIN32
    DWORD attributes = GetFileAttributesA(filename);

    if (attributes == INVALID_FILE_ATTRIBUTES)
    {
        return false;
    }

    // Reject symbolic links and other reparse points.
    if (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
    {
        return false;
    }

    return (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;

#else
    struct stat buffer;

    if (lstat(filename, &buffer) != 0)
    {
        return false;
    }

    return S_ISREG(buffer.st_mode);
#endif

}

static bool isDirectory(const char *path)
{
    if (!path)
    {
        return false;
    }

#ifdef _WIN32
    DWORD attributes = GetFileAttributesA(path);

    if (attributes == INVALID_FILE_ATTRIBUTES)
    {
        return false;
    }

    if (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
    {
        return false;
    }

    return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;

#else
    struct stat pathStat;

    if (lstat(path, &pathStat) != 0)
    {
        return false;
    }

    return S_ISDIR(pathStat.st_mode);
#endif
}

static int replaceFile(const char *sourcePath, const char *destinationPath)
{
#ifdef _WIN32
    return ReplaceFileA(
        destinationPath,
        sourcePath,
        NULL,
        0,
        NULL,
        NULL
    ) ? 0 : -1;
#else
    return rename(sourcePath, destinationPath);
#endif
}

static bool stringsEqualIgnoreCase(const char *s1, const char *s2) 
{
    
    if (!s1 || !s2)
    {
        return false;
    }


    while (*s1 && *s2) 
    {
        if (tolower((unsigned char)*s1) != tolower((unsigned char)*s2)) {
            return false;
        }
        s1++;
        s2++;
    }

    return *s1 == *s2;
}

static bool endsWithString(const char *filename, const char *target) 
{
    if (!filename || !target)
    {
        return false;
    }

    if (strlen(filename) < strlen(target))
    {
        return false;
    }

    const char *extension = filename + strlen(filename) - strlen(target);

    return stringsEqualIgnoreCase(extension, target);

}

static bool isEmptyOrWhitespace(const char *str) {
    if (str == NULL) {
        return true;
    }

    while (*str != '\0') {
        if (!isspace((unsigned char)*str)) {
            return false;
        }
        str++;
    }

    return true;
}

static char *prependPrefix(const char *filename, const char *prefix)
{
    if (!filename || !prefix)
    {
        return NULL;
    }

    size_t filenameLength = strlen(filename);
    size_t prefixLength = strlen(prefix);

    if (prefixLength > SIZE_MAX - filenameLength - 1)
    {
        return NULL;
    }

    size_t newFilenameLength = filenameLength + prefixLength;

    char *newFilename = malloc(newFilenameLength + 1);
    if (!newFilename) 
    {
        return NULL;
    }

    strcpy(newFilename, prefix);
    strcat(newFilename, filename);

    return newFilename;
}

static char *appendSuffix(const char *filename, const char *suffix)
{
    if (!filename || !suffix)
    {
        return NULL;
    }

    size_t filenameLength = strlen(filename);
    size_t suffixLength = strlen(suffix);

    if (suffixLength > SIZE_MAX - filenameLength - 1)
    {
        return NULL;
    }

    size_t newFilenameLength = filenameLength + suffixLength;

    char *newFilename = malloc(newFilenameLength + 1);
    if (!newFilename)
    {
        return NULL;
    }

    const char *dot = strchr(filename, '.');

    //Default insertion position is the end of the filename.
    size_t insertionPosition = filenameLength;

    //Only treat the dot as an extension separator when it is neither the first nor the last character.
    if (dot && dot != filename)
    {
        if (*(dot + 1) == '\0')
        {
            // A trailing dot: insert the suffix immediately before it.
            insertionPosition = filenameLength - 1;
        }
        else
        {
            // Otherwise, insert before the first dot.
            insertionPosition = (size_t)(dot - filename);
        }
    }

    //Copy everything before the insertion position.
    memcpy(newFilename, filename, insertionPosition);

    //Copy the suffix immediately after that portion.
    memcpy(newFilename + insertionPosition, suffix, suffixLength);

    //Copy the rest of the original filename, including the dot.
    // The +1 also copies the terminating '\0'.
    memcpy(
        newFilename + insertionPosition + suffixLength,
        filename + insertionPosition,
        filenameLength - insertionPosition + 1
    );

    return newFilename;
}

bool validateFile(const char *filename, FileExtensionFilter filter)
{
    if (!filename)
    {
        return false;
    }

    if (filter.filterMode != FILTER_INCLUDE &&
    filter.filterMode != FILTER_EXCLUDE &&
    filter.filterMode != FILTER_NOFILTER)
    {
        return false;
    }

    if (filter.filterMode == FILTER_NOFILTER)
    {
        return true;
    }

    if (!filter.extensionStrings || filter.extensionCount == 0)
    {
        return false;
    }

    for (size_t i = 0; i < filter.extensionCount; i++)
    {
        if (!filter.extensionStrings[i] || filter.extensionStrings[i][0] == '\0')
        {
            return false;
        }
    }

    for (size_t i = 0; i < filter.extensionCount; i++)
    {
        if (endsWithString(filename, filter.extensionStrings[i]))
        {
            switch (filter.filterMode) 
            {
                case FILTER_INCLUDE:
                    return true;
                case FILTER_EXCLUDE:
                    return false;
                default:
                    return false;
            }

        }
    }

    switch (filter.filterMode) 
    {
        case FILTER_INCLUDE:
            return false;
        case FILTER_EXCLUDE:
            return true;
        default:
            return false;
    }

}

typedef struct
{
    char *newFilename;
    enum RenameStatus status;
} RenameFileOperationResult;

typedef struct
{
    char *newDirectoryName;
    enum RenameStatus status;
} RenameDirectoryOperationResult;

static RenameFileOperationResult renameFile(
    const char *workingDirectory,
    const char *filename,
    const char *text,
    enum RenameOperation operation,
    bool overwrite)
{
    size_t workingDirectoryLength = 0;
    size_t filenameLength = 0;
    size_t textLength = 0;

    if (!workingDirectory || strlen(workingDirectory) == 0 ||
        !filename || strlen(filename) == 0 ||
        !text || strlen(text) == 0)
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }
    else
    {
        workingDirectoryLength = strlen(workingDirectory);
        filenameLength = strlen(filename);
        textLength = strlen(text);
    }

    if (operation != RENAME_PREPEND_PREFIX &&
        operation != RENAME_APPEND_SUFFIX)
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (workingDirectoryLength > SIZE_MAX - filenameLength - 2 ||
        filenameLength > SIZE_MAX - textLength - 1)
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (stringsEqualIgnoreCase(filename, ".") ||
        stringsEqualIgnoreCase(filename, ".."))
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (strchr(filename, '/') || strchr(filename, '\\') ||
        strchr(text, '/') || strchr(text, '\\') ||
        strchr(filename, ':') || strchr(text, ':'))
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (isEmptyOrWhitespace(filename))
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    char *newFilename = generateNewFilename(filename, text, operation);

    if (!newFilename)
    {
        return (RenameFileOperationResult) {
            .newFilename = NULL,
            .status = RENAME_MEMORY_ERROR
        };
    }

    size_t newFilenameLength = strlen(newFilename);

    if (workingDirectoryLength > SIZE_MAX - newFilenameLength - 2)
    {
        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_INVALID_INPUT
        };
    }

    size_t oldFilePathLength = workingDirectoryLength + filenameLength + 2;
    size_t newFilePathLength = workingDirectoryLength + newFilenameLength + 2;

    char *oldFilePath = malloc(oldFilePathLength);
    char *newFilePath = malloc(newFilePathLength);

    if (!oldFilePath || !newFilePath)
    {
        free(oldFilePath);
        free(newFilePath);

        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_MEMORY_ERROR
        };
    }

    int oldPathResult = snprintf(
        oldFilePath, oldFilePathLength, "%s/%s",
        workingDirectory, filename);

    int newPathResult = snprintf(
        newFilePath, newFilePathLength, "%s/%s",
        workingDirectory, newFilename);

    if (oldPathResult < 0 || newPathResult < 0)
    {
        free(oldFilePath);
        free(newFilePath);

        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    if ((size_t)oldPathResult >= oldFilePathLength ||
        (size_t)newPathResult >= newFilePathLength)
    {
        free(oldFilePath);
        free(newFilePath);

        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_TRUNCATED_FILEPATH
        };
    }

    // Check whether the source exists.
    enum FilepathStatus sourceStatus = filepathExists(oldFilePath);

    if (sourceStatus == FILEPATH_NOT_FOUND)
    {
        free(oldFilePath);
        free(newFilePath);

        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_SOURCE_NOT_FOUND
        };
    }

    if (!isRegularFile(oldFilePath))
    {
        free(oldFilePath);
        free(newFilePath);

        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    // Check whether the destination exists.
    enum FilepathStatus destinationStatus = filepathExists(newFilePath);

    if (destinationStatus == FILEPATH_ERROR)
    {
        free(oldFilePath);
        free(newFilePath);

        return (RenameFileOperationResult) {
            .newFilename = newFilename,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    if (destinationStatus == FILEPATH_EXISTS)
    {
        if (!isRegularFile(newFilePath))
        {
            free(oldFilePath);
            free(newFilePath);

            return (RenameFileOperationResult) {
                .newFilename = newFilename,
                .status = RENAME_FILESYSTEM_ERROR
            };
        }

        if (!overwrite)
        {
            free(oldFilePath);
            free(newFilePath);

            return (RenameFileOperationResult) {
                .newFilename = newFilename,
                .status = RENAME_DESTINATION_EXISTS
            };
        }
    }

    // Perform the appropriate filesystem operation.
    int renameResult;

    if (destinationStatus == FILEPATH_EXISTS && overwrite)
    {
        renameResult = replaceFile(oldFilePath, newFilePath);
    }
    else
    {
        renameResult = rename(oldFilePath, newFilePath);
    }

    free(oldFilePath);
    free(newFilePath);

    return (RenameFileOperationResult) {
        .newFilename = newFilename,
        .status = (renameResult == 0)
            ? RENAME_SUCCESS
            : RENAME_FILESYSTEM_ERROR
    };
}

static RenameDirectoryOperationResult renameDirectory(
    const char *workingDirectory,
    const char *directoryName,
    const char *text,
    enum RenameOperation operation,
    bool overwrite)
{
    (void)overwrite;

    size_t workingDirectoryLength = 0;
    size_t directoryNameLength = 0;
    size_t textLength = 0;

    if (!workingDirectory || strlen(workingDirectory) == 0 ||
        !directoryName || strlen(directoryName) == 0 ||
        !text || strlen(text) == 0)
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }
    else
    {
        workingDirectoryLength = strlen(workingDirectory);
        directoryNameLength = strlen(directoryName);
        textLength = strlen(text);
    }

    if (operation != RENAME_PREPEND_PREFIX &&
    operation != RENAME_APPEND_SUFFIX)
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (workingDirectoryLength > SIZE_MAX - directoryNameLength - 2 ||
        directoryNameLength > SIZE_MAX - textLength - 1)
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (stringsEqualIgnoreCase(directoryName, ".") ||
    stringsEqualIgnoreCase(directoryName, ".."))
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (strchr(directoryName, '/') || strchr(directoryName, '\\') ||
        strchr(text, '/') || strchr(text, '\\') ||
        strchr(directoryName, ':') || strchr(text, ':'))
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    if (isEmptyOrWhitespace(directoryName))
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_INVALID_INPUT
        };
    }

    char *newDirectoryName = generateNewFilename(
                            directoryName,
                            text,
                            operation
                            );

    if (!newDirectoryName)
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = NULL,
            .status = RENAME_MEMORY_ERROR
        };
    }

    size_t newDirectoryNameLength = strlen(newDirectoryName);

    if (workingDirectoryLength > SIZE_MAX - newDirectoryNameLength - 2)
    {
        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_INVALID_INPUT
        };
    }

    size_t oldDirectoryPathLength = workingDirectoryLength + directoryNameLength + 2;
    size_t newDirectoryPathLength = workingDirectoryLength + newDirectoryNameLength + 2;

    char *oldDirectoryPath = malloc(oldDirectoryPathLength);
    char *newDirectoryPath = malloc(newDirectoryPathLength);

    if (!oldDirectoryPath || !newDirectoryPath)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_MEMORY_ERROR
        };
    }

    int oldPathLength = snprintf(
        oldDirectoryPath,
        oldDirectoryPathLength,
        "%s/%s",
        workingDirectory,
        directoryName
    );

    int newPathLength = snprintf(
        newDirectoryPath,
        newDirectoryPathLength,
        "%s/%s",
        workingDirectory,
        newDirectoryName
    );

    if (oldPathLength < 0 || newPathLength < 0)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    if ((size_t)oldPathLength >= oldDirectoryPathLength ||
        (size_t)newPathLength >= newDirectoryPathLength)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_TRUNCATED_FILEPATH
        };
    }

    enum FilepathStatus sourceStatus = filepathExists(oldDirectoryPath);

    if (sourceStatus == FILEPATH_NOT_FOUND)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_SOURCE_NOT_FOUND
        };
    }

    if (sourceStatus == FILEPATH_ERROR)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    if (!isDirectory(oldDirectoryPath))
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_INVALID_TARGET
        };
    }

    enum FilepathStatus destinationStatus = filepathExists(newDirectoryPath);

    if (destinationStatus == FILEPATH_ERROR)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    if (destinationStatus == FILEPATH_EXISTS)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_DESTINATION_EXISTS
        };
    }

    if (rename(oldDirectoryPath, newDirectoryPath) != 0)
    {
        free(oldDirectoryPath);
        free(newDirectoryPath);

        return (RenameDirectoryOperationResult) {
            .newDirectoryName = newDirectoryName,
            .status = RENAME_FILESYSTEM_ERROR
        };
    }

    free(oldDirectoryPath);
    free(newDirectoryPath);

    return (RenameDirectoryOperationResult) {
        .newDirectoryName = newDirectoryName,
        .status = RENAME_SUCCESS
    };

}

FileFilterResult filterFiles(const char **filenames, const size_t filecount, FileExtensionFilter filter)
{
    FileFilterResult result = {
                                .count = 0,
                                .filenames = NULL,
                                .resultCode = FILTER_SUCCESS
                              };
    

    
    if (filenames == NULL && filecount > 0)
    {
        result.resultCode = FILTER_INVALID_INPUT;
        return result;
    }

    else if (filter.filterMode != FILTER_NOFILTER && filter.filterMode != FILTER_INCLUDE && filter.filterMode != FILTER_EXCLUDE)
    {
        result.resultCode = FILTER_INVALID_INPUT;
        return result;
    }

    else if (filter.filterMode != FILTER_NOFILTER && filter.extensionCount > 0 && filter.extensionStrings == NULL)
    {
        result.resultCode = FILTER_INVALID_INPUT;
        return result;
    }

    else if (filecount > SIZE_MAX / sizeof *result.filenames)
    {
        result.resultCode = FILTER_INVALID_INPUT;
    }

    else if ((filecount == 0))
    {
        result.resultCode = FILTER_EMPTY_INPUT;
    }

    else
    {
        if (filter.filterMode != FILTER_NOFILTER)
        {
            if (filter.extensionCount == 0 || filter.extensionStrings == NULL)
            {
                result.resultCode = FILTER_INVALID_INPUT;
                return result;
            }
        
            for (size_t i =  0; i < filter.extensionCount; i++)
            {
                if (filter.extensionStrings[i] == NULL || filter.extensionStrings[i][0] == '\0')
                {
                    result.resultCode = FILTER_INVALID_INPUT;
                    return result;
                }
            }
        }
        
        result.filenames =  malloc(filecount * sizeof *result.filenames);

        if ((result.filenames == NULL))
        {
            result.resultCode = FILTER_MEMORY_ERROR;
        }

        else
        {
            for (size_t i =  0; i < filecount; i++) 
            {
                if (filenames[i] == NULL)
                {
                    free(result.filenames);
                    result.filenames = NULL;
                    result.resultCode = FILTER_INVALID_INPUT;
                    result.count = 0;
                    return result;
                }

                if (validateFile(filenames[i], filter))
                {
                    result.count++;
                    result.filenames[result.count-1] = filenames[i];
                }
            
            }

            if (result.count > 0)
            {
                const char **resizedFilenamesArray = realloc(result.filenames, result.count * sizeof *result.filenames); 

                if (resizedFilenamesArray == NULL)
                {
                    free(result.filenames);
                    result.filenames = NULL;
                    result.resultCode = FILTER_MEMORY_ERROR;
                    result.count = 0;
                }

                else
                {
                    result.filenames = resizedFilenamesArray;
                }

            }

            else
            {
                free(result.filenames);
                result.filenames = NULL;
            }
            
        }
 
    }

    return result;
}

RenameFilesResult renameFiles(const char *workingDirectory, const char **filenames, const size_t filecount, const char *text, enum RenameOperation operation, bool overwrite)
{
    RenameFilesResult result = {
        .fileResults = NULL,
        .count = 0,
        .renamedCount = 0,
        .skippedCount = 0,
        .failedCount = 0,
        .resultCode = RENAME_SUCCESS
    };

    if (!workingDirectory || strlen(workingDirectory) == 0 || !filenames || filecount == 0 || !text || strlen(text) == 0)
    {
        result.resultCode = RENAME_INVALID_INPUT;
        return result;
    }

    if (operation != RENAME_PREPEND_PREFIX && operation != RENAME_APPEND_SUFFIX)
    {
        result.resultCode = RENAME_INVALID_INPUT;
        return result;
    }

    if (filecount > SIZE_MAX / sizeof *result.fileResults)
    {
        result.resultCode = RENAME_INVALID_INPUT;
        return result;
    }

    result.fileResults = malloc(filecount * sizeof *result.fileResults);
    if (!result.fileResults)
    {
        result.resultCode = RENAME_MEMORY_ERROR;
        return result;
    }

    for (size_t i = 0; i < filecount; i++)
    {
        const char *filename = filenames[i];
        RenameFileOperationResult renameResult = renameFile(workingDirectory, filename, text, operation, overwrite);
        
        result.fileResults[i].originalFilename = filename;
        result.fileResults[i].newFilename = renameResult.newFilename;
        result.fileResults[i].status = renameResult.status;

        switch (renameResult.status)
        {
            case RENAME_SUCCESS:
                result.renamedCount++;
                break;
            case RENAME_DESTINATION_EXISTS:
                result.skippedCount++;
                break;
            default:
                result.failedCount++;
                break;
        }
    }

    result.count = filecount;

    return result;
}

RenameDirectoriesResult renameDirectories(
    const char *workingDirectory,
    const char **directoryNames,
    const size_t directoryCount,
    const char *text,
    enum RenameOperation operation,
    bool overwrite
)
{
    RenameDirectoriesResult result = {
        .directoryResults = NULL,
        .count = 0,
        .renamedCount = 0,
        .skippedCount = 0,
        .failedCount = 0,
        .resultCode = RENAME_SUCCESS
    };

    if (!workingDirectory || strlen(workingDirectory) == 0 ||
    !directoryNames || directoryCount == 0 ||
    !text || strlen(text) == 0 ||
    (operation != RENAME_PREPEND_PREFIX &&
     operation != RENAME_APPEND_SUFFIX))
    {
        result.resultCode = RENAME_INVALID_INPUT;
        return result;
    }

    if (directoryCount > SIZE_MAX / sizeof(RenameDirectoryResult))
    {
        result.resultCode = RENAME_MEMORY_ERROR;
        return result;
    }

    result.directoryResults = calloc(
        directoryCount,
        sizeof(RenameDirectoryResult)
    );

    if (!result.directoryResults)
    {
        result.resultCode = RENAME_MEMORY_ERROR;
        return result;
    }

    result.count = directoryCount;

    for (size_t i = 0; i < directoryCount; i++)
    {
        RenameDirectoryOperationResult operationResult = renameDirectory(
            workingDirectory,
            directoryNames[i],
            text,
            operation,
            overwrite
        );

        result.directoryResults[i].originalDirectoryName = directoryNames[i];
        result.directoryResults[i].newDirectoryName = operationResult.newDirectoryName;
        result.directoryResults[i].status = operationResult.status;
    }
}

void freeRenameFilesResult(RenameFilesResult *result)
{
    if (!result)
    {
        return;
    }

    if (result->fileResults)
    {
        for (size_t i = 0; i < result->count; i++)
        {
            free(result->fileResults[i].newFilename);
        }
    }

    free(result->fileResults);

    *result = (RenameFilesResult){0};
}

char *generateNewFilename(const char *filename, const char *text, enum RenameOperation operation)
{
    if (!filename || !text || strlen(filename) == 0 || strlen(text) == 0)
    {
        return NULL;
    }

    switch (operation)
    {
        case RENAME_PREPEND_PREFIX:
            return prependPrefix(filename, text);
        case RENAME_APPEND_SUFFIX:
            return appendSuffix(filename, text);
        default:
            return NULL;
    }
}
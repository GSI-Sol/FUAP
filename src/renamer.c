#include <renamer.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/stat.h> 

static bool filepathExists(char *filename) 
{
  struct _stat64i32  buffer;   
  return (stat (filename, &buffer) == 0);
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

static int compareLengthDesc(const void *a, const void *b) 
{
    const char *str1 = *(const char * const *)a;
    const char *str2 = *(const char * const *)b;

    size_t len1 = strlen(str1);
    size_t len2 = strlen(str2);

    if (len2 > len1) return 1;
    if (len2 < len1) return -1;
    
    return strcmp(str1, str2); 
}

static void sortArrayOfStringsByLength(const char **arr, size_t count)
{
    qsort(arr, count, sizeof(char *), compareLengthDesc);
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

    const char *dot = strrchr(filename, '.');

    //Default insertion position is the end of the filename.
    size_t insertionPosition = filenameLength;

    //Only treat the dot as an extension separator when it is neither the first nor the last character.
    if (dot && dot != filename && *(dot + 1) != '\0')
    {
        //Calculate the position of the dot relative to filename.
        insertionPosition = (size_t)(dot - filename);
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

bool validateFile(const char *filename, struct FileExtensionFilter filter)
{ 
    if (!filename)
    {
        return false;
    }

    if (filter.filterMode == FILTER_NOFILTER)
    {
        return true;
    }
    
    // TODO: refactor by moving the sort in another function and call in orchestrating function once exists:
    // filtering string so longer extensiosn get checked first
    sortArrayOfStringsByLength(filter.extensionStrings, filter.extensionCount);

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

static enum RenameStatus renameFile(const char *workingDirectory, const char *filename, const char *text, enum RenameOperation operation, bool overwrite)
{
    if (!workingDirectory || strlen(workingDirectory) == 0 || !filename || strlen(filename) == 0 || !text || strlen(text) == 0)
    {
        return RENAME_INVALID_INPUT;
    }

    if (operation != RENAME_PREPEND_PREFIX && operation != RENAME_APPEND_SUFFIX)
    {
        return RENAME_INVALID_INPUT;
    }

    if (strlen(workingDirectory) > SIZE_MAX - strlen(filename) - 2)
    {
        return RENAME_INVALID_INPUT;
    }

    if (strlen(filename) > SIZE_MAX - strlen(text) - 1)
    {
        return RENAME_INVALID_INPUT;
    }

    char *newFilename = prependPrefix(filename, text);

    switch (operation) 
    {
        case RENAME_PREPEND_PREFIX:
        {
            if (!newFilename)
            {
                return RENAME_MEMORY_ERROR;
            }
        }
        case RENAME_APPEND_SUFFIX:
        {
            char *newFilename = appendSuffix(filename, text);
            if (!newFilename)
            {
                return RENAME_MEMORY_ERROR;
            }
        }
    }

        char *oldFilePath = malloc(strlen(workingDirectory) + strlen(filename) + 2);
        char *newFilePath = malloc(strlen(workingDirectory) + strlen(newFilename) + 2);

        if (!oldFilePath || !newFilePath)
        {
            free(newFilename);
            free(oldFilePath);
            free(newFilePath);
            
            return RENAME_MEMORY_ERROR;

        }

        if (!filepathExists(oldFilePath))
        {

            free(newFilename);
            free(oldFilePath);
            free(newFilePath);
            
            return RENAME_SOURCE_NOT_FOUND;
        }

        if (filepathExists(newFilePath))
        {
            if (!overwrite)
            {
                free(newFilename);
                free(oldFilePath);
                free(newFilePath);

                return RENAME_DESTINATION_EXISTS;
            }
            
            else
            {
                remove(newFilePath);
            }
        }

        int renameResult = rename(oldFilePath, newFilePath);

        free(newFilename);
        free(oldFilePath);
        free(newFilePath);

        if (renameResult == 0)
        {
            return RENAME_SUCCESS;
        }
        
        else
        {
            return RENAME_FILESYSTEM_ERROR;
        }
}

FileFilterResult filterFiles(const char **filenames, const size_t filecount, struct FileExtensionFilter filter)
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
                if (filter.extensionStrings[i] == NULL)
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
#include <renamer.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

static bool stringsEqualIgnoreCase(const char *s1, const char *s2) {
    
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

    if(stringsEqualIgnoreCase(extension, target))
    {
        return true;
    }
    
    else
    {
        return false;
    }
    

}

int compareLengthDesc(const void *a, const void *b) {
    const char *str1 = *(const char **)a;
    const char *str2 = *(const char **)b;

    size_t len1 = strlen(str1);
    size_t len2 = strlen(str2);

    if (len2 > len1) return 1;
    if (len2 < len1) return -1;
    
    return strcmp(str1, str2); 
}

// Wrapper function to sort the array
void sortArrayOfStringsByLength(char *arr[], size_t count) {
    qsort(arr, count, sizeof(char *), compareLengthDesc);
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
    
    // TODO: refactor by moving the sort in another cuntion and call in orchestrating function once exists:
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

FilteredFileList filterFiles(const char *filenames[], struct FileExtensionFilter filter)
{
    int filenamesLength = sizeof(filenames) / sizeof(filenames[0]);

    FilteredFileList result = {
                                .filenames =  malloc(filenamesLength * sizeof(char *)),  
                                .count = 0
                              };

    for (int i = 0; i < filenamesLength; i++) 
    {
        if (validateFile(filenames[i], filter))
        {
            result.count++;
            result.filenames[result.count-1] = filenames[i];
        }
        
    }

    result.filenames = realloc(result.filenames, result.count * sizeof(char));

    return result;
}
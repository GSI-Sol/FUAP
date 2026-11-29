#include <renamer.h>
#include <string.h>

static bool stringsEqualIgnoreCase(const char *s1, const char *s2) {
    
    if (!s1||!s2)
    {
        if (!s1&&!s2)
        {
            return true;
        }
        
        else
        {
            return false;
        }
        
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

static const char *getExtensionPosition(const char *filename)
{
    const char *dot = strrchr(filename, '.');

    if (dot == NULL || dot == filename)
        return filename + strlen(filename);

    return dot;
}

static bool containsString(const char *arr[], size_t size, const char *target) 
{
    for (size_t i = 0; i < size; i++) {
        // strcmp returns 0 when two strings are identical
        if (strcmp(arr[i], target) == 0) {
            return true;
        }
    }
    return false;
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
    
    const char *extension = getExtensionPosition(filename);

    bool extensionFound = false;

    if (containsString(filter.extensionStrings, filter.extensionCount, extension))
    {
        extensionFound = true;
    }

    switch (filter.filterMode) 
    {
        case FILTER_INCLUDE:
            return extensionFound;
        case FILTER_EXCLUDE:
            return !extensionFound;
        default:
            return false;
    }
    
}
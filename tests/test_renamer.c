#include <renamer.h>
#include <stdio.h>
#include <stdlib.h>

static int testsPassed = 0;
static int testsFailed = 0;

#define CHECK(condition) do { \
    if (condition) { \
        testsPassed++; \
    } else { \
        testsFailed++; \
        printf("FAIL: %s (line %d)\n", #condition, __LINE__); \
    } \
} while (0)

static void testValidateFileInclude(void)
{
    const char *extensions[] = { ".jpg", ".png" };

    struct FileExtensionFilter filter = {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(validateFile("photo.jpg", filter));
    CHECK(validateFile("image.PNG", filter));
    CHECK(!validateFile("document.pdf", filter));
}

static void testValidateFileExclude(void)
{
    const char *extensions[] = { ".jpg", ".png" };

    struct FileExtensionFilter filter = {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_EXCLUDE
    };

    CHECK(!validateFile("photo.jpg", filter));
    CHECK(!validateFile("image.PNG", filter));
    CHECK(validateFile("document.pdf", filter));
}

static void testValidateFileNoFilter(void)
{
    struct FileExtensionFilter filter = {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_NOFILTER
    };

    CHECK(validateFile("photo.jpg", filter));
    CHECK(validateFile("document.pdf", filter));
    CHECK(validateFile("archive.tar.gz", filter));
    CHECK(validateFile("README", filter));
}

static void testValidateFileLongestExtension(void)
{
    const char *extensions[] = { ".gz", ".tar.gz" };

    struct FileExtensionFilter filter = {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(validateFile("backup.tar.gz", filter));
    CHECK(validateFile("backup.gz", filter));
    CHECK(!validateFile("backup.tar", filter));
}

int main(void)
{
    printf("TESTING FUAP RENAMER MODULE: \n");

    testValidateFileInclude();
    testValidateFileExclude();
    testValidateFileNoFilter();
    testValidateFileLongestExtension();

    printf("\nResults: %d passed, %d failed\n", testsPassed, testsFailed);

    return testsFailed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    
}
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

int main(void)
{
    printf("TESTING FUAP RENAMER MODULE: \n");

    testValidateFileInclude();
    testValidateFileExclude();

    printf("\nResults: %d passed, %d failed\n", testsPassed, testsFailed);

    return testsFailed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    
}
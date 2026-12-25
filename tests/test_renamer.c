#include <renamer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _WIN32
    #include <direct.h>
#else
    #include <sys/stat.h>
    #include <unistd.h>
#endif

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

static int createTestDirectory(const char *path)
{
#ifdef _WIN32
    return _mkdir(path);
#else
    return mkdir(path, 0700);
#endif
}

static int removeTestDirectory(const char *path)
{
#ifdef _WIN32
    return _rmdir(path);
#else
    return rmdir(path);
#endif
}

//tests for validateFile()

static void testValidateFileInclude(void)
{
    const char *extensions[] = { ".jpg", ".png" };

    FileExtensionFilter filter = 
    {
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

    FileExtensionFilter filter = 
    {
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
    FileExtensionFilter filter = 
    {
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

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(validateFile("backup.tar.gz", filter));
    CHECK(validateFile("backup.gz", filter));
    CHECK(!validateFile("backup.tar", filter));
}

static void testValidateFileInvalidMode(void)
{
    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = (enum FileFilterMode)99
    };

    CHECK(!validateFile("photo.jpg", filter));
}

static void testValidateFileNullExtensionArray(void)
{
    FileExtensionFilter filter =
    {
        .extensionStrings = NULL,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(!validateFile("photo.jpg", filter));
}

static void testValidateFileZeroExtensionCount(void)
{
    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 0,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(!validateFile("photo.jpg", filter));
}

static void testValidateFileNullExtensionEntry(void)
{
    const char *extensions[] = { ".jpg", NULL };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(!validateFile("photo.jpg", filter));
}

static void testValidateFileNullFilename(void)
{
    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(!validateFile(NULL, filter));
}

static void testValidateFileEmptyExtension(void)
{
    const char *extensions[] = { "" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    CHECK(!validateFile("photo.jpg", filter));
}

static void testFilterFilesInclude(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf",
        "image.png",
        "archive.zip"
    };

    const char *extensions[] = { ".jpg", ".png" };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(
                                            filenames,
                                            4,
                                            filter
                                          );

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);
    CHECK(strcmp(result.filenames[1], "image.png") == 0);

    free(result.filenames);
}

static void testFilterFilesExclude(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf",
        "image.png",
        "archive.zip"
    };

    const char *extensions[] = { ".jpg", ".png" };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_EXCLUDE
    };

    FileFilterResult result = filterFiles(
                                            filenames,
                                            4,
                                            filter
                                         );

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "document.pdf") == 0);
    CHECK(strcmp(result.filenames[1], "archive.zip") == 0);

    free(result.filenames);
}

static void testFilterFilesNoFilter(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf",
        "archive.tar.gz",
        "README"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_NOFILTER
    };

    FileFilterResult result = filterFiles(
                                            filenames,
                                            4,
                                            filter
                                         );

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 4);
    CHECK(result.filenames != NULL);

    for (size_t i = 0; i < result.count; i++)
    {
        CHECK(strcmp(result.filenames[i], filenames[i]) == 0);
    }

    free(result.filenames);
}

static void testFilterFilesEmptyInput(void)
{
    const char **filenames = NULL;

    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(
                                            filenames,
                                            0,
                                            filter
                                         );

    CHECK(result.resultCode == FILTER_EMPTY_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);
}

static void testFilterFilesNullFilenameArrayPositiveCount(void)
{
    const char **filenames = NULL;

    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(
                                            filenames,
                                            2,
                                            filter
                                         );

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);
}

static void testFilterFilesNullFilenameEntry(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        NULL,
        "document.pdf"
    };

    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(
                                            filenames,
                                            3,
                                            filter
                                        );

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesIncludeNoExtensions(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 2, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesExcludeNoExtensions(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_EXCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 2, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesIncludeNullExtensionArray(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = NULL,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 2, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesIncludeNullExtensionEntry(void)
{
    const char *filenames[] = {
        "photo.jpg",
        "document.pdf"
    };

    const char *extensions[] = 
    {
        ".jpg",
        NULL
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 2, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesNoFilterEmptyInput(void)
{
    const char **filenames = NULL;

    FileExtensionFilter filter = 
    {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_NOFILTER
    };

    FileFilterResult result = filterFiles(filenames, 0, filter);

    CHECK(result.resultCode == FILTER_EMPTY_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesNoMatches(void)
{
    const char *filenames[] = 
    {
        "document.pdf",
        "archive.zip",
        "notes.txt"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesAllMatch(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "image.png",
        "picture.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 3);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);
    CHECK(strcmp(result.filenames[1], "image.png") == 0);
    CHECK(strcmp(result.filenames[2], "picture.jpg") == 0);

    free(result.filenames);
}

static void testFilterFilesExcludeAllMatch(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "image.png",
        "picture.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_EXCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesExcludeNoMatches(void)
{
    const char *filenames[] = 
    {
        "document.pdf",
        "archive.zip",
        "notes.txt"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_EXCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 3);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "document.pdf") == 0);
    CHECK(strcmp(result.filenames[1], "archive.zip") == 0);
    CHECK(strcmp(result.filenames[2], "notes.txt") == 0);

    free(result.filenames);
}

static void testFilterFilesInvalidFilterMode(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf"
    };

    const char *extensions[] = 
    {
        ".jpg"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = (enum FileFilterMode)999
    };

    FileFilterResult result = filterFiles(filenames, 2, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesNoFilterIgnoresExtensions(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "document.pdf"
    };

    const char *extensions[] = 
    {
        ".jpg",
        NULL
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_NOFILTER
    };

    FileFilterResult result = filterFiles(filenames, 2, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);
    CHECK(strcmp(result.filenames[1], "document.pdf") == 0);

    free(result.filenames);
}

static void testFilterFilesIncludeNoFileExtension(void)
{
    const char *filenames[] = 
    {
        "README",
        "LICENSE",
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);

    free(result.filenames);
}

static void testFilterFilesExcludeNoFileExtension(void)
{
    const char *filenames[] = 
    {
        "README",
        "LICENSE",
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_EXCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "README") == 0);
    CHECK(strcmp(result.filenames[1], "LICENSE") == 0);

    free(result.filenames);
}

static void testFilterFilesCompoundExtensions(void)
{
    const char *filenames[] = 
    {
        "backup.tar.gz",
        "archive.gz",
        "document.tar",
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".gz",
        ".tar.gz"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 4, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "backup.tar.gz") == 0);
    CHECK(strcmp(result.filenames[1], "archive.gz") == 0);

    free(result.filenames);
}

static void testFilterFilesCaseInsensitive(void)
{
    const char *filenames[] = 
    {
        "photo.JPG",
        "image.png",
        "picture.JpG",
        "document.pdf"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".PNG"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 4, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 3);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.JPG") == 0);
    CHECK(strcmp(result.filenames[1], "image.png") == 0);
    CHECK(strcmp(result.filenames[2], "picture.JpG") == 0);

    free(result.filenames);
}

static void testFilterFilesDuplicateExtensions(void)
{
    const char *filenames[] = 
    {
        "photo.jpg",
        "image.png",
        "document.pdf"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".JPG",
        ".png",
        ".PNG"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 4,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);
    CHECK(strcmp(result.filenames[1], "image.png") == 0);

    free(result.filenames);
}

static void testFilterFilesFilenameIsExtension(void)
{
    const char *filenames[] = 
    {
        ".jpg",
        ".png",
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 3);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], ".jpg") == 0);
    CHECK(strcmp(result.filenames[1], ".png") == 0);
    CHECK(strcmp(result.filenames[2], "photo.jpg") == 0);

    free(result.filenames);
}

static void testFilterFilesTrailingDot(void)
{
    const char *filenames[] = 
    {
        "README.",
        "document",
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);

    free(result.filenames);
}

static void testFilterFilesMultipleDots(void)
{
    const char *filenames[] = 
    {
        "report.final.draft.txt",
        "backup.old.version.zip",
        "photo.final.jpg"
    };

    const char *extensions[] = 
    {
        ".txt",
        ".jpg"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 3, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "report.final.draft.txt") == 0);
    CHECK(strcmp(result.filenames[1], "photo.final.jpg") == 0);

    free(result.filenames);
}

static void testFilterFilesFilenameShorterThanExtension(void)
{
    const char *filenames[] = 
    {
        "a",
        "ab",
        ".",
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".jpeg",
        ".png"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 4, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesSingleExtension(void)
{
    const char *filenames[] = {
        "photo.jpg",
        "document.pdf",
        "image.JPG",
        "archive.zip"
    };

    const char *extensions[] = {
        ".jpg"
    };

    FileExtensionFilter filter = {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 4, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 2);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);
    CHECK(strcmp(result.filenames[1], "image.JPG") == 0);

    free(result.filenames);
}

static void testFilterFilesNoFilterSingleFilename(void)
{
    const char *filenames[] = {
        "README"
    };

    FileExtensionFilter filter = {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_NOFILTER
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "README") == 0);

    free(result.filenames);
}

static void testFilterFilesExcludeSingleFilename(void)
{
    const char *filenames[] = 
    {
        "README"
    };

    const char *extensions[] = 
    {
        ".jpg"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_EXCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "README") == 0);

    free(result.filenames);
}

static void testFilterFilesIncludeSingleFilename(void)
{
    const char *filenames[] = 
    {
        "photo.jpg"
    };

    const char *extensions[] = 
    {
        ".jpg"
    };

    FileExtensionFilter filter = 
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.filenames != NULL);
    CHECK(strcmp(result.filenames[0], "photo.jpg") == 0);

    free(result.filenames);
}
static void testFilterFilesAllocationOverflow(void)
{
    const char *filenames[] = {"example.txt"};

    FileExtensionFilter filter = 
    {
        .extensionStrings = NULL,
        .extensionCount = 0,
        .filterMode = FILTER_NOFILTER
    };

    FileFilterResult result = filterFiles
    (
        filenames,
        SIZE_MAX / sizeof(const char *) + 1,
        filter
    );

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);
}

static void testFilterFilesEmptyExtensionString(void)
{
    const char *filenames[] = { "photo.jpg" };
    const char *extensions[] = { "" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesNullExtensionEntry(void)
{
    const char *filenames[] = { "photo.jpg" };
    const char *extensions[] = { ".jpg", NULL };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 2,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesZeroExtensionCount(void)
{
    const char *filenames[] = { "photo.jpg" };
    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 0,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesNullExtensionArray(void)
{
    const char *filenames[] = { "photo.jpg" };

    FileExtensionFilter filter =
    {
        .extensionStrings = NULL,
        .extensionCount = 1,
        .filterMode = FILTER_INCLUDE
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testFilterFilesInvalidMode(void)
{
    const char *filenames[] = { "photo.jpg" };
    const char *extensions[] = { ".jpg" };

    FileExtensionFilter filter =
    {
        .extensionStrings = extensions,
        .extensionCount = 1,
        .filterMode = (enum FileFilterMode)99
    };

    FileFilterResult result = filterFiles(filenames, 1, filter);

    CHECK(result.resultCode == FILTER_INVALID_INPUT);
    CHECK(result.count == 0);
    CHECK(result.filenames == NULL);

    free(result.filenames);
}

static void testRenameFilesPrependPrefix(void)
{
    const char *directory = "fuap_test_temp";
    const char *originalFilename = "report.txt";
    const char *expectedFilename = "_backup_report.txt";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_temp/report.txt", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    fclose(file);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup_",
        RENAME_PREPEND_PREFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_temp/_backup_report.txt", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_temp/_backup_report.txt") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesAppendSuffix(void)
{
    const char *directory = "fuap_test_temp_suffix";
    const char *originalFilename = "report.txt";
    const char *expectedFilename = "report_backup.txt";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }
    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_temp_suffix/report.txt", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(file) == 0);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_temp_suffix/report_backup.txt", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_temp_suffix/report_backup.txt") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesAppendSuffixCompoundExtension(void)
{
    const char *directory = "fuap_test_temp_compound";
    const char *originalFilename = "archive.tar.gz";
    const char *expectedFilename = "archive_backup.tar.gz";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }
    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_temp_compound/archive.tar.gz", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(file) == 0);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_temp_compound/archive_backup.tar.gz", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_temp_compound/archive_backup.tar.gz") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesAppendSuffixMultipleDots(void)
{
    const char *directory = "fuap_test_temp_multiple_dots";
    const char *originalFilename = "my.document.draft";
    const char *expectedFilename = "my_backup.document.draft";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }
    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_temp_multiple_dots/my.document.draft", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(file) == 0);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_temp_multiple_dots/my_backup.document.draft", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_temp_multiple_dots/my_backup.document.draft") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesAppendSuffixHiddenFile(void)
{
    const char *directory = "fuap_test_temp_hidden";
    const char *originalFilename = ".gitignore";
    const char *expectedFilename = ".gitignore_backup";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }
    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_temp_hidden/.gitignore", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(file) == 0);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_temp_hidden/.gitignore_backup", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_temp_hidden/.gitignore_backup") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesAppendSuffixNoExtension(void)
{
    const char *directory = "fuap_test_no_extension";
    const char *originalFilename = "no_extension_file";
    const char *expectedFilename = "no_extension_file_backup";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }
    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_no_extension/no_extension_file", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(file) == 0);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_no_extension/no_extension_file_backup", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_no_extension/no_extension_file_backup") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesSourceNotFound(void)
{
    const char *directory = "fuap_test_source_not_found";
    const char *originalFilename = "missing.txt";

    // Create an empty test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Attempt to rename a file that does not exist.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the batch result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 1);

    // Verify the individual file result.
    CHECK(result.fileResults != NULL);

    if (result.fileResults != NULL)
    {
        CHECK(result.fileResults[0].status == RENAME_SOURCE_NOT_FOUND);
        CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
        CHECK(strcmp(result.fileResults[0].newFilename, "missing_backup.txt") == 0);
    }

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesDestinationExistsNoOverwrite(void)
{
    const char *directory = "fuap_test_destination_exists";
    const char *originalFilename = "report.txt";
    const char *destinationFilename = "report_backup.txt";

    // Create the test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create the source file.
    FILE *originalFile = fopen(
        "fuap_test_destination_exists/report.txt",
        "w"
    );
    CHECK(originalFile != NULL);

    if (!originalFile)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(originalFile) == 0);

    // Create the destination file.
    FILE *destinationFile = fopen(
        "fuap_test_destination_exists/report_backup.txt",
        "w"
    );
    CHECK(destinationFile != NULL);

    if (!destinationFile)
    {
        remove("fuap_test_destination_exists/report.txt");
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(destinationFile) == 0);

    const char *filenames[] = { originalFilename };

    // Attempt to rename without allowing overwrites.
    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the batch result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 1);
    CHECK(result.failedCount == 0);

    // Verify the individual file result.
    CHECK(result.fileResults != NULL);

    if (result.fileResults != NULL)
    {
        CHECK(result.fileResults[0].status == RENAME_DESTINATION_EXISTS);
        CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
        CHECK(strcmp(result.fileResults[0].newFilename, destinationFilename) == 0);
    }

    // Verify that both files still exist.
    FILE *file = fopen(
        "fuap_test_destination_exists/report.txt",
        "r"
    );
    CHECK(file != NULL);

    if (file)
    {
        CHECK(fclose(file) == 0);
    }

    file = fopen(
        "fuap_test_destination_exists/report_backup.txt",
        "r"
    );
    CHECK(file != NULL);

    if (file)
    {
        CHECK(fclose(file) == 0);
    }

    freeRenameFilesResult(&result);

    CHECK(remove("fuap_test_destination_exists/report.txt") == 0);
    CHECK(remove("fuap_test_destination_exists/report_backup.txt") == 0);
    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesDestinationIsDirectory(void)
{
    const char *directory = "fuap_test_destination_directory";
    const char *originalFilename = "report.txt";
    const char *destinationFilename = "report_backup.txt";

    // Create the working directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create the source file.
    FILE *originalFile = fopen(
        "fuap_test_destination_directory/report.txt",
        "w"
    );
    CHECK(originalFile != NULL);

    if (!originalFile)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(originalFile) == 0);

    // Create a directory with the intended destination filename.
    if (createTestDirectory(
        "fuap_test_destination_directory/report_backup.txt"
    ) != 0)
    {
        CHECK(false);
        remove("fuap_test_destination_directory/report.txt");
        removeTestDirectory(directory);
        return;
    }

    CHECK(true);

    const char *filenames[] = { originalFilename };

    // Attempt to rename without allowing overwrites.
    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the batch result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 1);

    // Verify the individual file result.
    CHECK(result.fileResults != NULL);

    if (result.fileResults != NULL)
    {
        CHECK(result.fileResults[0].status == RENAME_FILESYSTEM_ERROR);
        CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
        CHECK(strcmp(result.fileResults[0].newFilename, destinationFilename) == 0);
    }

    // Verify that the source file still exists.
    FILE *file = fopen(
        "fuap_test_destination_directory/report.txt",
        "r"
    );
    CHECK(file != NULL);

    if (file)
    {
        CHECK(fclose(file) == 0);
    }

    // Verify that the destination directory still exists.
    CHECK(createTestDirectory(
        "fuap_test_destination_directory/report_backup.txt"
    ) != 0);

    freeRenameFilesResult(&result);

    // Clean up.
    CHECK(remove("fuap_test_destination_directory/report.txt") == 0);
    CHECK(removeTestDirectory("fuap_test_destination_directory/report_backup.txt") == 0);
    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesSourceIsDirectory(void)
{
    const char *directory = "fuap_test_source_directory";
    const char *sourceDirectoryName = "nested";
    const char *sourcePath =
        "fuap_test_source_directory/nested";

    // Create the working directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create a directory that will be passed as the source.
    if (createTestDirectory(sourcePath) != 0)
    {
        CHECK(false);
        removeTestDirectory(directory);
        return;
    }

    CHECK(true);

    const char *filenames[] = { sourceDirectoryName };

    // Attempt to rename the directory as though it were a regular file.
    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the batch result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 1);

    // Verify the individual result.
    CHECK(result.fileResults != NULL);

    if (result.fileResults != NULL)
    {
        CHECK(result.fileResults[0].status == RENAME_FILESYSTEM_ERROR);
        CHECK(strcmp(result.fileResults[0].originalFilename, sourceDirectoryName) == 0);
        CHECK(strcmp(result.fileResults[0].newFilename, "nested_backup") == 0);
    }

    freeRenameFilesResult(&result);

    // Verify that the original directory still exists.
    CHECK(removeTestDirectory(sourcePath) == 0);

    // Clean up the working directory.
    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesOverwriteExistingFile(void)
{
    const char *directory = "fuap_test_overwrite";
    const char *originalFilename = "report.txt";
    const char *destinationFilename = "report_backup.txt";

    const char *sourcePath = "fuap_test_overwrite/report.txt";
    const char *destinationPath = "fuap_test_overwrite/report_backup.txt";

    const char *sourceContent = "Original source content";
    const char *destinationContent = "Previous destination content";

    // Create the working directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create the source file.
    FILE *sourceFile = fopen(sourcePath, "w");
    CHECK(sourceFile != NULL);

    if (!sourceFile)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fputs(sourceContent, sourceFile) >= 0);
    CHECK(fclose(sourceFile) == 0);

    // Create the existing destination file.
    FILE *destinationFile = fopen(destinationPath, "w");
    CHECK(destinationFile != NULL);

    if (!destinationFile)
    {
        remove(sourcePath);
        removeTestDirectory(directory);
        return;
    }

    CHECK(fputs(destinationContent, destinationFile) >= 0);
    CHECK(fclose(destinationFile) == 0);

    const char *filenames[] = { originalFilename };

    // Attempt to rename while allowing overwrites.
    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        true
    );

    // Verify the batch result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    // Verify the individual file result.
    CHECK(result.fileResults != NULL);

    if (result.fileResults != NULL)
    {
        CHECK(result.fileResults[0].status == RENAME_SUCCESS);
        CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
        CHECK(strcmp(result.fileResults[0].newFilename, destinationFilename) == 0);
    }

    // Verify that the source file no longer exists.
    FILE *file = fopen(sourcePath, "r");
    CHECK(file == NULL);

    if (file)
    {
        CHECK(fclose(file) == 0);
    }

    // Verify that the destination contains the source's original content.
    file = fopen(destinationPath, "r");
    CHECK(file != NULL);

    if (file)
    {
        char buffer[64] = {0};

        CHECK(fgets(buffer, sizeof buffer, file) != NULL);
        CHECK(strcmp(buffer, sourceContent) == 0);
        CHECK(strcmp(buffer, destinationContent) != 0);

        CHECK(fclose(file) == 0);
    }

    freeRenameFilesResult(&result);

    // Clean up.
    CHECK(remove(destinationPath) == 0);
    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesMixedResults(void)
{
    const char *directory = "fuap_test_mixed_results";

    const char *filenames[] = {
        "report.txt",
        "existing.txt",
        "missing.txt"
    };

    // Create the test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    // Create report.txt.
    FILE *file = fopen("fuap_test_mixed_results/report.txt", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    fclose(file);

    // Create existing.txt.
    file = fopen("fuap_test_mixed_results/existing.txt", "w");
    CHECK(file != NULL);

    if (!file)
    {
        remove("fuap_test_mixed_results/report.txt");
        removeTestDirectory(directory);
        return;
    }

    fclose(file);

    // Create the destination that will cause a collision.
    file = fopen("fuap_test_mixed_results/existing_backup.txt", "w");
    CHECK(file != NULL);

    if (!file)
    {
        remove("fuap_test_mixed_results/report.txt");
        remove("fuap_test_mixed_results/existing.txt");
        removeTestDirectory(directory);
        return;
    }

    fclose(file);

    // Process all three filenames in one batch.
    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        3,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the batch-level result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 3);

    // Verify the individual results.
    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(result.fileResults[1].status == RENAME_DESTINATION_EXISTS);
    CHECK(result.fileResults[2].status == RENAME_SOURCE_NOT_FOUND);

    // Verify the counters.
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 1);
    CHECK(result.failedCount == 1);

    // Release the allocated result data.
    freeRenameFilesResult(&result);

    // Clean up the test files.
    remove("fuap_test_mixed_results/report_backup.txt");
    remove("fuap_test_mixed_results/existing.txt");
    remove("fuap_test_mixed_results/existing_backup.txt");

    removeTestDirectory(directory);
}

static void testRenameFilesNullFilenameEntry(void)
{
    const char *directory = "fuap_test_null_filename";

    const char *filenames[] = {
        "report.txt",
        NULL
    };

    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    FILE *file = fopen("fuap_test_null_filename/report.txt", "w");

    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    fclose(file);

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        2,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 2);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(result.fileResults[1].status == RENAME_INVALID_INPUT);

    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 1);

    freeRenameFilesResult(&result);

    remove("fuap_test_null_filename/report_backup.txt");
    removeTestDirectory(directory);
}

static void testRenameFilesEmptyFilenameEntry(void)
{
    const char *directory = "fuap_test_empty_filename";

    const char *filenames[] = {
        "report.txt",
        ""
    };

    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    FILE *file = fopen("fuap_test_empty_filename/report.txt", "w");

    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    fclose(file);

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        2,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 2);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(result.fileResults[1].status == RENAME_INVALID_INPUT);

    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 1);

    freeRenameFilesResult(&result);

    remove("fuap_test_empty_filename/report_backup.txt");
    removeTestDirectory(directory);
}

static void testRenameFilesEmptyWorkingDirectory(void)
{
    const char *filenames[] = {
        "report.txt"
    };

    RenameFilesResult result = renameFiles(
        "",
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    CHECK(result.resultCode == RENAME_INVALID_INPUT);
    CHECK(result.fileResults == NULL);
    CHECK(result.count == 0);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    freeRenameFilesResult(&result);
}

static void testRenameFilesEmptyText(void)
{
    const char *directory = "fuap_test_empty_text";

    const char *filenames[] = {
        "report.txt"
    };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "",
        RENAME_APPEND_SUFFIX,
        false
    );

    CHECK(result.resultCode == RENAME_INVALID_INPUT);
    CHECK(result.fileResults == NULL);
    CHECK(result.count == 0);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    freeRenameFilesResult(&result);
}

static void testRenameFilesInvalidOperation(void)
{
    const char *directory = "fuap_test_invalid_operation";

    const char *filenames[] = {
        "report.txt"
    };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        (enum RenameOperation)-1,
        false
    );

    CHECK(result.resultCode == RENAME_INVALID_INPUT);
    CHECK(result.fileResults == NULL);
    CHECK(result.count == 0);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    freeRenameFilesResult(&result);
}

#ifndef _WIN32
// Test function or registration limited by preprocessor directive to avoid running on Windows, as trailing dot filenames are not valid on Windows.
static void testRenameFilesAppendSuffixTrailingDot(void)
{
    const char *directory = "fuap_test_temp_trailing_dot";
    const char *originalFilename = "report.";
    const char *expectedFilename = "report_backup.";

    // Create test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }
    CHECK(true);

    // Create an actual test file.
    FILE *file = fopen("fuap_test_temp_trailing_dot/report.", "w");
    CHECK(file != NULL);

    if (!file)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(file) == 0);

    // Rename the file.
    const char *filenames[] = { originalFilename };

    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 1);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    CHECK(result.fileResults[0].status == RENAME_SUCCESS);
    CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
    CHECK(strcmp(result.fileResults[0].newFilename, expectedFilename) == 0);

    // Verify filesystem state.
    FILE *renamedFile = fopen("fuap_test_temp_trailing_dot/report_backup.", "r");
    CHECK(renamedFile != NULL);

    if (renamedFile)
    {
        fclose(renamedFile);
    }

    CHECK(remove("fuap_test_temp_trailing_dot/report_backup.") == 0);

    freeRenameFilesResult(&result);

    CHECK(removeTestDirectory(directory) == 0);
}


static void testRenameFilesDestinationIsSymbolicLink(void)
{
    const char *directory = "fuap_test_destination_symlink";
    const char *originalFilename = "report.txt";
    const char *targetFilename = "target.txt";
    const char *destinationFilename = "report_backup.txt";

    const char *sourcePath =
        "fuap_test_destination_symlink/report.txt";
    const char *targetPath =
        "fuap_test_destination_symlink/target.txt";
    const char *linkPath =
        "fuap_test_destination_symlink/report_backup.txt";

    // Create the working directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create the source file.
    FILE *sourceFile = fopen(sourcePath, "w");
    CHECK(sourceFile != NULL);

    if (!sourceFile)
    {
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(sourceFile) == 0);

    // Create the symbolic-link target file.
    FILE *targetFile = fopen(targetPath, "w");
    CHECK(targetFile != NULL);

    if (!targetFile)
    {
        remove(sourcePath);
        removeTestDirectory(directory);
        return;
    }

    CHECK(fclose(targetFile) == 0);

    // Create a symbolic link as the intended destination.
#ifdef _WIN32
    DWORD flags = 0;

    #ifdef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
        flags |= SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE;
    #endif

    BOOL linkCreated = CreateSymbolicLinkA(
        linkPath,
        targetFilename,
        flags
    );

    if (!linkCreated)
    {
        printf("SKIP: Symbolic-link creation unavailable on this Windows system.\n");

        remove(sourcePath);
        remove(targetPath);
        removeTestDirectory(directory);
        return;
    }
#else
    if (symlink(targetFilename, linkPath) != 0)
    {
        CHECK(false);

        remove(sourcePath);
        remove(targetPath);
        removeTestDirectory(directory);
        return;
    }
#endif

    CHECK(true);

    const char *filenames[] = { originalFilename };

    // Attempt to rename without allowing overwrites.
    RenameFilesResult result = renameFiles(
        directory,
        filenames,
        1,
        "_backup",
        RENAME_APPEND_SUFFIX,
        false
    );

    // Verify the batch result.
    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 1);

    // Verify the individual file result.
    CHECK(result.fileResults != NULL);

    if (result.fileResults != NULL)
    {
        CHECK(result.fileResults[0].status == RENAME_FILESYSTEM_ERROR);
        CHECK(strcmp(result.fileResults[0].originalFilename, originalFilename) == 0);
        CHECK(strcmp(result.fileResults[0].newFilename, destinationFilename) == 0);
    }

    // Verify that the source file remains intact.
    FILE *file = fopen(sourcePath, "r");
    CHECK(file != NULL);

    if (file)
    {
        CHECK(fclose(file) == 0);
    }

    // Verify that the target file remains intact.
    file = fopen(targetPath, "r");
    CHECK(file != NULL);

    if (file)
    {
        CHECK(fclose(file) == 0);
    }

    freeRenameFilesResult(&result);

    // Remove the symbolic link without removing its target.
    CHECK(remove(linkPath) == 0);

    // Clean up the remaining files and directory.
    CHECK(remove(sourcePath) == 0);
    CHECK(remove(targetPath) == 0);
    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesOverwriteReadOnlyDestination(void)
{
    const char *directory = "fuap_test_readonly_destination";
    const char *originalFilename = "report.txt";
    const char *destinationFilename = "report_backup.txt";
    const char *originalContent = "Original source content";
    const char *destinationContent = "Previous destination content";

    // Create the test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create the source file.
    FILE *sourceFile = fopen(
        "fuap_test_readonly_destination/report.txt",
        "w"
    );

    CHECK(sourceFile != NULL);

    if (!sourceFile)
    {
        removeTestDirectory(directory);
        return;
    }

    fputs(originalContent, sourceFile);
    fclose(sourceFile);

    // Create the destination file.
    FILE *destinationFile = fopen(
        "fuap_test_readonly_destination/report_backup.txt",
        "w"
    );

    CHECK(destinationFile != NULL);

    if (!destinationFile)
    {
        remove("fuap_test_readonly_destination/report.txt");
        removeTestDirectory(directory);
        return;
    }

    fputs(destinationContent, destinationFile);
    fclose(destinationFile);

    // Make the destination file read-only.
    DWORD attributes = GetFileAttributesA(
        "fuap_test_readonly_destination/report_backup.txt"
    );

    CHECK(attributes != INVALID_FILE_ATTRIBUTES);

    if (attributes == INVALID_FILE_ATTRIBUTES)
    {
        remove("fuap_test_readonly_destination/report.txt");
        remove("fuap_test_readonly_destination/report_backup.txt");
        removeTestDirectory(directory);
        return;
    }

    CHECK(SetFileAttributesA(
        "fuap_test_readonly_destination/report_backup.txt",
        attributes | FILE_ATTRIBUTE_READONLY
    ) != 0);

    // Attempt to overwrite the read-only destination.
    RenameFilesResult result = renameFiles(
        directory,
        (const char *[]){ originalFilename },
        1,
        "backup",
        RENAME_APPEND_SUFFIX,
        true
    );

    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.failedCount == 1);
    CHECK(result.fileResults[0].status == RENAME_FILESYSTEM_ERROR);

    freeRenameFilesResult(&result);

    // Verify that the source file still exists and retains its content.
    sourceFile = fopen(
        "fuap_test_readonly_destination/report.txt",
        "r"
    );

    CHECK(sourceFile != NULL);

    if (sourceFile)
    {
        char buffer[64] = {0};
        fgets(buffer, sizeof buffer, sourceFile);

        CHECK(strcmp(buffer, originalContent) == 0);
        fclose(sourceFile);
    }

    // Verify that the destination still contains its original content.
    destinationFile = fopen(
        "fuap_test_readonly_destination/report_backup.txt",
        "r"
    );

    CHECK(destinationFile != NULL);

    if (destinationFile)
    {
        char buffer[64] = {0};
        fgets(buffer, sizeof buffer, destinationFile);

        CHECK(strcmp(buffer, destinationContent) == 0);
        fclose(destinationFile);
    }

    // Remove the read-only attribute before cleanup.
    attributes = GetFileAttributesA(
        "fuap_test_readonly_destination/report_backup.txt"
    );

    if (attributes != INVALID_FILE_ATTRIBUTES)
    {
        CHECK(SetFileAttributesA(
            "fuap_test_readonly_destination/report_backup.txt",
            attributes & ~FILE_ATTRIBUTE_READONLY
        ) != 0);
    }

    // Clean up.
    CHECK(remove("fuap_test_readonly_destination/report.txt") == 0);
    CHECK(remove("fuap_test_readonly_destination/report_backup.txt") == 0);
    CHECK(removeTestDirectory(directory) == 0);
}

static void testRenameFilesOverwriteBrokenSymbolicLink(void)
{
    const char *directory = "fuap_test_broken_symlink";
    const char *originalFilename = "report.txt";
    const char *destinationFilename = "report_backup.txt";
    const char *missingTarget = "missing_target.txt";

    // Create the test directory.
    if (createTestDirectory(directory) != 0)
    {
        CHECK(false);
        return;
    }

    CHECK(true);

    // Create the source file.
    FILE *sourceFile = fopen(
        "fuap_test_broken_symlink/report.txt",
        "w"
    );

    CHECK(sourceFile != NULL);

    if (!sourceFile)
    {
        removeTestDirectory(directory);
        return;
    }

    fputs("Original source content", sourceFile);
    fclose(sourceFile);

    // Create a symbolic link pointing to a nonexistent file.
    CHECK(symlink(
        missingTarget,
        "fuap_test_broken_symlink/report_backup.txt"
    ) == 0);

    // Attempt to overwrite the broken symbolic link.
    RenameFilesResult result = renameFiles(
        directory,
        (const char *[]){ originalFilename },
        1,
        "backup",
        RENAME_APPEND_SUFFIX,
        true
    );

    CHECK(result.resultCode == RENAME_SUCCESS);
    CHECK(result.count == 1);
    CHECK(result.renamedCount == 0);
    CHECK(result.failedCount == 1);
    CHECK(result.fileResults[0].status == RENAME_FILESYSTEM_ERROR);

    freeRenameFilesResult(&result);

    // Verify that the source file still exists.
    sourceFile = fopen(
        "fuap_test_broken_symlink/report.txt",
        "r"
    );

    CHECK(sourceFile != NULL);

    if (sourceFile)
    {
        char buffer[64] = {0};
        fgets(buffer, sizeof buffer, sourceFile);

        CHECK(strcmp(buffer, "Original source content") == 0);
        fclose(sourceFile);
    }

    // Verify that the destination is still a symbolic link.
    struct stat buffer;

    CHECK(lstat(
        "fuap_test_broken_symlink/report_backup.txt",
        &buffer
    ) == 0);

    CHECK(S_ISLNK(buffer.st_mode));

    // Verify that the symbolic link target is still missing.
    CHECK(access(
        "fuap_test_broken_symlink/report_backup.txt",
        F_OK
    ) != 0);

    // Clean up.
    CHECK(remove("fuap_test_broken_symlink/report.txt") == 0);
    CHECK(remove("fuap_test_broken_symlink/report_backup.txt") == 0);
    CHECK(removeTestDirectory(directory) == 0);
}

#endif

static void testGenerateNewFilenamePrefix(void)
{
    char *result = generateNewFilename(
        "report.txt",
        "_backup_",
        RENAME_PREPEND_PREFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, "_backup_report.txt") == 0);
        free(result);
    }
}

static void testGenerateNewFilenameSuffix(void)
{
    char *result = generateNewFilename(
        "report.txt",
        "_backup",
        RENAME_APPEND_SUFFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, "report_backup.txt") == 0);
        free(result);
    }
}

static void testGenerateNewFilenameTrailingDot(void)
{
    char *result = generateNewFilename(
        "report.",
        "_backup",
        RENAME_APPEND_SUFFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, "report_backup.") == 0);
        free(result);
    }
}

static void testGenerateNewFilenameCompoundExtension(void)
{
    char *result = generateNewFilename(
        "archive.tar.gz",
        "_backup",
        RENAME_APPEND_SUFFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, "archive_backup.tar.gz") == 0);
        free(result);
    }
}

static void testGenerateNewFilenameInvalidInputs(void)
{
    CHECK(generateNewFilename(NULL, "_backup", RENAME_APPEND_SUFFIX) == NULL);

    CHECK(generateNewFilename("report.txt", NULL, RENAME_APPEND_SUFFIX) == NULL);

    CHECK(generateNewFilename("", "_backup", RENAME_APPEND_SUFFIX) == NULL);

    CHECK(generateNewFilename("report.txt", "", RENAME_APPEND_SUFFIX) == NULL);

    CHECK(generateNewFilename("report.txt", "_backup", (enum RenameOperation)99) == NULL);
}

static void testGenerateNewFilenameMultipleDots(void)
{
    char *result = generateNewFilename(
        "my.document.draft",
        "_backup",
        RENAME_APPEND_SUFFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, "my_backup.document.draft") == 0);
        free(result);
    }
}

static void testGenerateNewFilenameHiddenFile(void)
{
    char *result = generateNewFilename(
        ".gitignore",
        "_backup",
        RENAME_APPEND_SUFFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, ".gitignore_backup") == 0);
        free(result);
    }
}

static void testGenerateNewFilenameWithoutExtension(void)
{
    char *result = generateNewFilename(
        "README",
        "_backup",
        RENAME_APPEND_SUFFIX
    );

    CHECK(result != NULL);

    if (result)
    {
        CHECK(strcmp(result, "README_backup") == 0);
        free(result);
    }
}

static void testFreeRenameFilesResult(void)
{
    RenameFilesResult result = {0};

    // Allocate the result array.
    result.fileResults = calloc(1, sizeof *result.fileResults);

    CHECK(result.fileResults != NULL);

    if (!result.fileResults)
    {
        return;
    }

    // Allocate a new filename.
    result.fileResults[0].newFilename = malloc(sizeof "report_backup.txt");

    CHECK(result.fileResults[0].newFilename != NULL);

    if (!result.fileResults[0].newFilename)
    {
        free(result.fileResults);
        return;
    }

    strcpy(result.fileResults[0].newFilename, "report_backup.txt");

    result.count = 1;
    result.renamedCount = 1;

    // Free the result.
    freeRenameFilesResult(&result);

    // Verify that the structure was reset.
    CHECK(result.fileResults == NULL);
    CHECK(result.count == 0);
    CHECK(result.renamedCount == 0);
    CHECK(result.skippedCount == 0);
    CHECK(result.failedCount == 0);

    // Call it again to verify safe repeated cleanup.
    freeRenameFilesResult(&result);

    CHECK(result.fileResults == NULL);
    CHECK(result.count == 0);
}

int main(void)
{
    printf("TESTING FUAP RENAMER MODULE: \n");

    testValidateFileInclude();
    testValidateFileExclude();
    testValidateFileNoFilter();
    testValidateFileLongestExtension();
    testValidateFileInvalidMode();
    testValidateFileNullExtensionArray();
    testValidateFileZeroExtensionCount();
    testValidateFileNullExtensionEntry();
    testValidateFileNullFilename();
    testValidateFileEmptyExtension();

    testFilterFilesInclude();
    testFilterFilesExclude();
    testFilterFilesNoFilter();
    testFilterFilesEmptyInput();
    testFilterFilesNullFilenameArrayPositiveCount();
    testFilterFilesNullFilenameEntry();
    testFilterFilesIncludeNoExtensions();
    testFilterFilesExcludeNoExtensions();
    testFilterFilesIncludeNullExtensionArray();
    testFilterFilesIncludeNullExtensionEntry();
    testFilterFilesNoFilterEmptyInput();
    testFilterFilesNoMatches();
    testFilterFilesAllMatch();
    testFilterFilesExcludeAllMatch();
    testFilterFilesExcludeNoMatches();
    testFilterFilesInvalidFilterMode();
    testFilterFilesNoFilterIgnoresExtensions();
    testFilterFilesIncludeNoFileExtension();
    testFilterFilesExcludeNoFileExtension();
    testFilterFilesCompoundExtensions();
    testFilterFilesCaseInsensitive();
    testFilterFilesDuplicateExtensions();
    testFilterFilesFilenameIsExtension();
    testFilterFilesTrailingDot();
    testFilterFilesMultipleDots();
    testFilterFilesFilenameShorterThanExtension();
    testFilterFilesSingleExtension();
    testFilterFilesNoFilterSingleFilename();
    testFilterFilesExcludeSingleFilename();
    testFilterFilesIncludeSingleFilename();
    testFilterFilesAllocationOverflow();
    testFilterFilesEmptyExtensionString();
    testFilterFilesNullExtensionEntry();
    testFilterFilesZeroExtensionCount();
    testFilterFilesNullExtensionArray();
    testFilterFilesInvalidMode();

    testRenameFilesPrependPrefix();
    testRenameFilesAppendSuffix();
    testRenameFilesAppendSuffixCompoundExtension();
    testRenameFilesAppendSuffixMultipleDots();
    testRenameFilesAppendSuffixHiddenFile();
    testRenameFilesAppendSuffixNoExtension();
    #ifndef _WIN32
        testRenameFilesAppendSuffixTrailingDot();
        testRenameFilesDestinationIsSymbolicLink();
        testRenameFilesOverwriteReadOnlyDestination();
        testRenameFilesOverwriteBrokenSymbolicLink();
    #endif
    testRenameFilesSourceNotFound();
    testRenameFilesDestinationExistsNoOverwrite();
    testRenameFilesDestinationIsDirectory();
    testRenameFilesSourceIsDirectory();
    testRenameFilesOverwriteExistingFile();
    testRenameFilesMixedResults();
    testRenameFilesNullFilenameEntry();
    testRenameFilesEmptyFilenameEntry();
    testRenameFilesEmptyWorkingDirectory();
    testRenameFilesEmptyText();
    testRenameFilesInvalidOperation();

    testGenerateNewFilenamePrefix();
    testGenerateNewFilenameSuffix();
    testGenerateNewFilenameTrailingDot();
    testGenerateNewFilenameCompoundExtension();
    testGenerateNewFilenameInvalidInputs();
    testGenerateNewFilenameMultipleDots();
    testGenerateNewFilenameHiddenFile();
    testGenerateNewFilenameWithoutExtension();

    testFreeRenameFilesResult();

    printf("\nResults: %d passed, %d failed\n", testsPassed, testsFailed);

    printf("Tests passed: %d\n", testsPassed);
    printf("Tests failed: %d\n", testsFailed);

    return testsFailed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    
}


/*
 * Small Win32/UWP directory enumeration adapter. The OpenBOR engine only
 * needs d_name, so this deliberately exposes a narrow dirent surface.
 */

#include "dirent.h"

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

struct uwp_DIR
{
    HANDLE handle;
    WIN32_FIND_DATAW data;
    struct dirent entry;
    int first;
};

static int utf8_from_wide(char *dst, size_t dst_size, const wchar_t *src)
{
    int result = WideCharToMultiByte(CP_UTF8, 0, src, -1, dst, (int)dst_size, NULL, NULL);
    return result > 0;
}

DIR *opendir(const char *path)
{
    if(!path) return NULL;

    int wide_len = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    if(wide_len <= 0) return NULL;

    wchar_t *pattern = (wchar_t *)calloc((size_t)wide_len + 2, sizeof(wchar_t));
    if(!pattern) return NULL;
    MultiByteToWideChar(CP_UTF8, 0, path, -1, pattern, wide_len);

    size_t length = wcslen(pattern);
    if(length > 0 && pattern[length - 1] != L'/' && pattern[length - 1] != L'\\')
        pattern[length++] = L'\\';
    pattern[length++] = L'*';
    pattern[length] = L'\0';

    DIR *directory = (DIR *)calloc(1, sizeof(DIR));
    if(directory)
    {
        directory->handle = FindFirstFileExW(pattern, FindExInfoBasic,
                                              &directory->data,
                                              FindExSearchNameMatch, NULL, 0);
        directory->first = directory->handle != INVALID_HANDLE_VALUE;
        if(!directory->first)
        {
            free(directory);
            directory = NULL;
        }
    }
    free(pattern);
    return directory;
}

struct dirent *readdir(DIR *directory)
{
    if(!directory || directory->handle == INVALID_HANDLE_VALUE) return NULL;

    if(!directory->first && !FindNextFileW(directory->handle, &directory->data))
        return NULL;
    directory->first = 0;

    if(!utf8_from_wide(directory->entry.d_name, sizeof(directory->entry.d_name),
                       directory->data.cFileName))
        return NULL;
    return &directory->entry;
}

int closedir(DIR *directory)
{
    if(!directory) return -1;
    if(directory->handle != INVALID_HANDLE_VALUE)
        FindClose(directory->handle);
    free(directory);
    return 0;
}

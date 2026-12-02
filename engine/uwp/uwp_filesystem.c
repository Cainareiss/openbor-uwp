/*
 * OpenBOR - https://www.chronocrash.com
 * -----------------------------------------------------------------------
 * UWP filesystem bootstrap for the SDL2/WinRT port.
 */

#include "uwp_filesystem.h"

#include <SDL.h>
#include <SDL_filesystem.h>
#include <stdio.h>
#include <string.h>

static int join_path(char *dst, size_t dst_size, const char *base, const char *leaf)
{
    size_t length = strlen(base);
    const char *sep = length && (base[length-1] == '/' || base[length-1] == '\\') ? "" : "/";
    int written = snprintf(dst, dst_size, "%s%s%s", base, sep, leaf);
    return written >= 0 && (size_t)written < dst_size;
}

int uwp_init_paths(char *root, size_t root_size,
                   char *paks, size_t paks_size,
                   char *saves, size_t saves_size,
                   char *logs, size_t logs_size,
                   char *screenshots, size_t screenshots_size)
{
    char *pref = SDL_GetPrefPath("ChronoCrash", "OpenBOR");
    if(!pref)
    {
        fprintf(stderr, "OpenBOR UWP: SDL_GetPrefPath failed: %s\n", SDL_GetError());
        return 0;
    }

    int length = snprintf(root, root_size, "%s", pref);
    int ok = length >= 0 && (size_t)length < root_size;
    ok = ok && join_path(paks, paks_size, root, "Paks");
    ok = ok && join_path(saves, saves_size, root, "Saves");
    ok = ok && join_path(logs, logs_size, root, "Logs");
    ok = ok && join_path(screenshots, screenshots_size, root, "ScreenShots");
    SDL_free(pref);
    return ok;
}

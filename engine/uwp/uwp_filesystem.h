/*
 * OpenBOR UWP platform layer.
 *
 * UWP does not expose a process-wide working directory. The platform layer
 * therefore gives the existing engine absolute paths rooted at LocalState.
 */
#ifndef OPENBOR_UWP_FILESYSTEM_H
#define OPENBOR_UWP_FILESYSTEM_H

#include <stddef.h>

int uwp_init_paths(char *root, size_t root_size,
                   char *paks, size_t paks_size,
                   char *saves, size_t saves_size,
                   char *logs, size_t logs_size,
                   char *screenshots, size_t screenshots_size);

#endif

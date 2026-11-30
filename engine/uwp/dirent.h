/* Minimal dirent compatibility for OpenBOR's UWP PAK browser. */
#ifndef OPENBOR_UWP_DIRENT_H
#define OPENBOR_UWP_DIRENT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct uwp_DIR DIR;

struct dirent
{
    char d_name[260];
};

DIR *opendir(const char *path);
struct dirent *readdir(DIR *directory);
int closedir(DIR *directory);

#ifdef __cplusplus
}
#endif

#endif

/* C/POSIX compatibility used by the legacy OpenBOR packfile cache on UWP. */
#ifndef OPENBOR_UWP_COMPAT_H
#define OPENBOR_UWP_COMPAT_H

#include <direct.h>
#include <fcntl.h>
#include <io.h>

#define read  _read
#define close _close
#define open  _open
#define lseek _lseek
#define write _write
#define mkdir _mkdir
#define chdir _chdir

#ifndef O_BINARY
#define O_BINARY _O_BINARY
#endif

#endif

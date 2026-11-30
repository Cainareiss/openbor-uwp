#ifndef OPENBOR_UWP_MEMORY_H
#define OPENBOR_UWP_MEMORY_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
uint64_t uwp_memory_limit(void);
uint64_t uwp_memory_usage(void);
#ifdef __cplusplus
}
#endif
#endif

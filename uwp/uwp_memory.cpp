#include <winrt/Windows.System.h>
#include "uwp_memory.h"

extern "C" uint64_t uwp_memory_limit(void)
{
    try { return winrt::Windows::System::MemoryManager::AppMemoryUsageLimit(); }
    catch (...) { return 0; }
}
extern "C" uint64_t uwp_memory_usage(void)
{
    try { return winrt::Windows::System::MemoryManager::AppMemoryUsage(); }
    catch (...) { return 0; }
}

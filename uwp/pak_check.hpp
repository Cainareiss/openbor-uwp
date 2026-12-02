#pragma once

#include <cstdio>
#include <cstdint>

struct CoverSlice { std::uint32_t offset = 0, size = 0; };

// The caller owns the binary stream. An empty message means the engine can
// index this archive. Game scripts and assets are interpreted later by OpenBOR.
const char* check_openbor_pak(std::FILE* stream, CoverSlice* cover = nullptr);

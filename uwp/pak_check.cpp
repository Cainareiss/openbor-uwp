#include "pak_check.hpp"
#include <array>
#include <cstdint>
#include <cstring>

static std::uint32_t little32(const unsigned char* p)
{
    return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
           (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
}

const char* check_openbor_pak(std::FILE* file, CoverSlice* cover)
{
    if (!file) return "No se pudo abrir el archivo. Comprueba que siga en la carpeta.";
    if (std::fseek(file, 0, SEEK_END)) return "No se pudo obtener el tamaño del PAK.";
    const long length = std::ftell(file);
    if (length < 0 || length > 0x7ffff000L)
        return "Este PAK supera el límite de 2 GiB del lector de OpenBOR.";
    unsigned char header[12];
    if (length < 26 || std::fseek(file, 0, SEEK_SET) || std::fread(header, 1, 8, file) != 8)
        return "Archivo incompleto. Vuelve a copiar el .pak.";
    if (little32(header + 4) != 0)
        return "Formato incompatible. Extrae el .pak del ZIP o del 7z.";
    if (std::fseek(file, -4, SEEK_END) || std::fread(header, 1, 4, file) != 4)
        return "No se pudo leer el índice del PAK.";
    const auto end = static_cast<std::uint32_t>(length - 4);
    const auto index = little32(header);
    const char* invalid = "El índice del PAK es incorrecto o está incompleto.";
    if (index < 8 || index >= end || std::fseek(file, index, SEEK_SET)) return invalid;
    bool models = false;
    for (auto pos = index; pos < end;) {
        if (end - pos < 14 || std::fread(header, 1, 12, file) != 12) return invalid;
        const auto record = little32(header), offset = little32(header + 4), size = little32(header + 8);
        std::array<char, 256> name{};
        if (record < 14 || record > end - pos || record - 12 > name.size() ||
            offset < 8 || offset > index || size > index - offset) return invalid;
        const auto bytes = record - 12;
        if (std::fread(name.data(), 1, bytes, file) != bytes || !name[0] ||
            !std::memchr(name.data(), 0, bytes)) return invalid;
        for (char& c : name) {
            if (c == '\\') c = '/';
            else if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        }
        if (std::strcmp(name.data(), "data/models.txt") == 0 && size) models = true;
        if (cover && size && size <= 8 * 1024 * 1024 &&
            (!std::strcmp(name.data(), "data/bgs/title.png") ||
             !std::strcmp(name.data(), "data/bgs/title.gif") ||
             !std::strcmp(name.data(), "data/bgs/title.bmp"))) *cover = {offset, size};
        pos += record;
    }
    return models ? "" : "Este PAK no contiene la lista de modelos de OpenBOR (data/models.txt).";
}

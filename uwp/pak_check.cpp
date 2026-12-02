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
    if (!file) return "Não foi possível abrir o arquivo. Confira se ele ainda está na pasta.";
    if (std::fseek(file, 0, SEEK_END)) return "Não foi possível medir o PAK.";
    const long length = std::ftell(file);
    if (length < 0 || length > 0x7ffff000L)
        return "Este PAK ultrapassa o limite de 2 GiB do leitor do OpenBOR.";
    unsigned char header[12];
    if (length < 26 || std::fseek(file, 0, SEEK_SET) || std::fread(header, 1, 8, file) != 8)
        return "Arquivo incompleto. Copie o .pak novamente.";
    if (little32(header + 4) != 0)
        return "Formato incompatível. Extraia o .pak de dentro do ZIP ou 7z.";
    if (std::fseek(file, -4, SEEK_END) || std::fread(header, 1, 4, file) != 4)
        return "Não foi possível ler o índice do PAK.";
    const auto end = static_cast<std::uint32_t>(length - 4);
    const auto index = little32(header);
    const char* invalid = "Índice do PAK inválido ou incompleto.";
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
    return models ? "" : "Este PAK não contém a lista de modelos do OpenBOR (data/models.txt).";
}

#include "library.hpp"
#include "pak_check.hpp"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Storage.h>
#include <algorithm>
#include <wincodec.h>
#include <cstdio>
#include <fcntl.h>
#include <io.h>
#include <memory>

using namespace winrt;
using namespace Windows::Storage;
struct BrokerFile { StorageFile file; };
namespace {
std::wstring selectedPath;
struct Apartment {
    Apartment() { init_apartment(apartment_type::multi_threaded); }
    ~Apartment() { uninit_apartment(); }
};
StorageFolder local_paks()
{
    return ApplicationData::Current().LocalFolder()
        .CreateFolderAsync(L"Paks", CreationCollisionOption::OpenIfExists).get();
}
StorageFolder child(StorageFolder const& folder, const wchar_t* name)
{
    auto item = folder.TryGetItemAsync(name).get();
    return item ? item.try_as<StorageFolder>() : nullptr;
}
void append(std::vector<Game>& games, const StorageFolder& folder)
{
    if (!folder) return;
    for (auto const& f : folder.GetFilesAsync().get()) {
        if (_wcsicmp(f.FileType().c_str(), L".pak") != 0) continue;
        games.push_back({to_string(f.Name()), std::wstring(f.Path()), std::make_shared<BrokerFile>(BrokerFile{f})});
    }
}
std::string validate(const std::wstring& path)
{
    std::unique_ptr<FILE, decltype(&std::fclose)> file(_wfopen(path.c_str(), L"rb"), &std::fclose);
    return check_openbor_pak(file.get());
}
}

LibraryResult scan_games(bool usb, const std::string& legacy)
{
    LibraryResult result;
    try {
        Apartment apartment;
        if (usb) {
            for (auto const& drive : KnownFolders::RemovableDevices().GetFoldersAsync().get()) {
                try {
                    append(result.games, drive);
                    append(result.games, child(drive, L"Paks"));
                    if (auto root = child(drive, L"OpenBOR"))
                        append(result.games, child(root, L"Paks"));
                } catch (const hresult_error&) {
                    result.message = "No se pudo leer una carpeta del USB.";
                }
            }
        } else {
            auto canonical = local_paks();
            append(result.games, canonical);
            auto old = to_hstring(legacy);
            std::wstring oldpath(old);
            std::replace(oldpath.begin(), oldpath.end(), L'/', L'\\');
            if (_wcsicmp(canonical.Path().c_str(), oldpath.c_str()) != 0) {
                try {
                    append(result.games, StorageFolder::GetFolderFromPathAsync(oldpath).get());
                } catch (const hresult_error& e) {
                    if (e.code() != HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND) &&
                        e.code() != HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND))
                        result.message = "No se pudo leer la carpeta de la versión anterior.";
                }
            }
        }
        std::sort(result.games.begin(), result.games.end(), [](auto const& a, auto const& b) {
            int order = _stricmp(a.name.c_str(), b.name.c_str());
            return order == 0 ? _wcsicmp(a.path.c_str(), b.path.c_str()) < 0 : order < 0;
        });
        result.games.erase(std::unique(result.games.begin(), result.games.end(), [](auto const& a, auto const& b) {
            return _wcsicmp(a.path.c_str(), b.path.c_str()) == 0;
        }), result.games.end());
    } catch (const std::exception&) {
        result.error = true;
        result.message = usb ? "No se puede acceder al USB. Revisa la unidad o usa Device Portal."
                             : "No se pudo leer LocalState/Paks.";
    }
    return result;
}

LibraryResult prepare_game(const Game& game, bool usb)
{
    LibraryResult result;
    try {
        Apartment apartment;
        if (!usb) {
            result.message = validate(game.path);
            result.ready = result.message.empty();
            result.selected = game.path;
        } else {
            auto source = game.source->file;
            auto dest = local_paks();
            if (dest.TryGetItemAsync(source.Name()).get()) {
                result.message = "Ya hay un PAK con ese nombre en la biblioteca.";
            } else {
                auto temporary = source.CopyAsync(dest, L"OpenBOR-import.tmp", NameCollisionOption::GenerateUniqueName).get();
                try {
                    result.message = validate(std::wstring(temporary.Path()));
                    if (result.message.empty()) {
                        temporary.RenameAsync(source.Name(), NameCollisionOption::FailIfExists).get();
                        result.selected = std::wstring(temporary.Path());
                        return result;
                    }
                } catch (...) {
                    temporary.DeleteAsync(StorageDeleteOption::PermanentDelete).get();
                    throw;
                }
                temporary.DeleteAsync(StorageDeleteOption::PermanentDelete).get();
            }
        }
    } catch (const std::exception&) {
        result.message = usb ? "Error al importar. Revisa la conexión USB y el espacio libre."
                             : "No se pudo abrir el juego. Actualiza la biblioteca.";
    }
    result.error = !result.message.empty();
    return result;
}

// The engine uses the basename for per-game saves. Its CRT file descriptor
// always opens the full Unicode path selected by the storage broker.
void select_local_game(const std::wstring& path) { selectedPath = path; }
extern "C" int uwp_open_selected_pak(void)
{
    return _wopen(selectedPath.c_str(), _O_RDONLY | _O_BINARY);
}

Cover load_cover(const std::wstring& path)
{
    try {
        Apartment apartment;
        std::unique_ptr<FILE, decltype(&std::fclose)> file(_wfopen(path.c_str(), L"rb"), &std::fclose);
        CoverSlice slice;
        if (*check_openbor_pak(file.get(), &slice) || !slice.size) return {};
        std::vector<BYTE> data(slice.size);
        if (std::fseek(file.get(), slice.offset, SEEK_SET) ||
            std::fread(data.data(), 1, data.size(), file.get()) != data.size()) return {};
        com_ptr<IWICImagingFactory> factory;
        check_hresult(CoCreateInstance(CLSID_WICImagingFactory2, nullptr, CLSCTX_INPROC_SERVER,
                                       IID_PPV_ARGS(factory.put())));
        com_ptr<IWICStream> stream;
        check_hresult(factory->CreateStream(stream.put()));
        check_hresult(stream->InitializeFromMemory(data.data(), slice.size));
        com_ptr<IWICBitmapDecoder> decoder;
        check_hresult(factory->CreateDecoderFromStream(stream.get(), nullptr, WICDecodeMetadataCacheOnDemand, decoder.put()));
        com_ptr<IWICBitmapFrameDecode> frame;
        check_hresult(decoder->GetFrame(0, frame.put()));
        UINT w, h;
        check_hresult(frame->GetSize(&w, &h));
        if (!w || !h || w > 4096 || h > 4096) return {};
        double scale = std::min({1.0, 680.0/w, 400.0/h});
        Cover out;
        out.width = std::max(1u, static_cast<unsigned>(w*scale));
        out.height = std::max(1u, static_cast<unsigned>(h*scale));
        com_ptr<IWICBitmapScaler> scaler;
        check_hresult(factory->CreateBitmapScaler(scaler.put()));
        check_hresult(scaler->Initialize(frame.get(), out.width, out.height, WICBitmapInterpolationModeFant));
        com_ptr<IWICFormatConverter> rgba;
        check_hresult(factory->CreateFormatConverter(rgba.put()));
        check_hresult(rgba->Initialize(scaler.get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone,
                                      nullptr, 0, WICBitmapPaletteTypeCustom));
        out.pixels.resize(out.width*out.height*4);
        check_hresult(rgba->CopyPixels(nullptr, out.width*4, static_cast<UINT>(out.pixels.size()), out.pixels.data()));
        return out;
    } catch (const std::exception&) { return {}; }
}

#pragma once

#include <memory>
#include <string>
#include <vector>

struct BrokerFile;
struct Game {
    std::string name;
    std::wstring path;
    std::shared_ptr<BrokerFile> source;
};

struct LibraryResult {
    std::vector<Game> games;
    std::string message;
    std::wstring selected;
    bool ready = false;
    bool error = false;
};

LibraryResult scan_games(bool usb, const std::string& legacy);
LibraryResult prepare_game(const Game& game, bool usb);
void select_local_game(const std::wstring& path);

struct Cover {
    unsigned width = 0, height = 0;
    std::vector<unsigned char> pixels;
};
Cover load_cover(const std::wstring& path);

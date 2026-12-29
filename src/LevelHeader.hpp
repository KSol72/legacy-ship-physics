#pragma once

#include <string_view>

// A level starts with its settings, written as "key,value,key,value,...;", and the objects follow.
// Returns whether the given setting is turned on. Settings missing from older levels count as off,
// which is also how the game reads them.
inline bool isHeaderFlagOn(std::string_view levelData, std::string_view wantedKey) {
    auto header = levelData.substr(0, levelData.find(';'));

    while (!header.empty()) {
        auto const keyEnd = header.find(',');
        if (keyEnd == std::string_view::npos) return false;

        auto const key = header.substr(0, keyEnd);
        header.remove_prefix(keyEnd + 1);

        auto const valueEnd = header.find(',');
        if (key == wantedKey) return header.substr(0, valueEnd) == "1";
        if (valueEnd == std::string_view::npos) return false;

        header.remove_prefix(valueEnd + 1);
    }
    return false;
}

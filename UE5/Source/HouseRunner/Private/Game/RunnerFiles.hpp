#pragma once

#include <cstdio>
#include <filesystem>
#include <string>

// HouseRunner data is staged loose (NonUFS). Never change the editor or
// game process working directory to resolve game content.
namespace HRFiles {
    void setRoot(const std::string& directoryUTF8);
    std::filesystem::path fromUTF8(const std::string& value);
    std::filesystem::path path(const std::string& relative);
    std::FILE* open(const std::string& relative);
}

#include "RunnerFiles.hpp"

#include <stdexcept>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace HRFiles {
namespace {
    // Set on the game thread before loading the apartment. Audio runs
    // from decoded buffers and never reads this path.
    std::filesystem::path directory;
}

std::filesystem::path fromUTF8(const std::string& value) {
#ifdef _WIN32
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.c_str(), -1, nullptr, 0);
    if (length <= 0) throw std::runtime_error("Invalid UTF-8 game path");
    std::wstring result(size_t(length), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.c_str(), -1, result.data(), length);
    result.pop_back();
    return std::filesystem::path(result);
#else
    return std::filesystem::path(value);
#endif
}

void setRoot(const std::string& value) {
    auto next = fromUTF8(value);
    if (!next.is_absolute()) throw std::runtime_error("RunnerData directory must be absolute");
    directory = next.lexically_normal();
}

std::filesystem::path path(const std::string& relative) {
    if (directory.empty()) throw std::runtime_error("Set RunnerData directory before loading");
    return directory / fromUTF8(relative);
}

std::FILE* open(const std::string& relative) {
#ifdef _WIN32
    return _wfopen(path(relative).c_str(), L"rb");
#else
    return std::fopen(path(relative).c_str(), "rb");
#endif
}
}

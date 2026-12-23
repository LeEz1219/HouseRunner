#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>

// Configure the *next* Linux GL context, before initializing SDL video.
// Keep the desktop's original environment across menu-triggered restarts.
class GpuChoice {
public:
    explicit GpuChoice(const std::string& filesystemRoot = {});
    static const char* label(int id);
    static const char* token(int id);
    static int parse(std::string value);
    void select(int id);
    void restore();
    bool requestedNvidia() const { return requested == 1; }
    bool matches(const std::string& vendor, const std::string& renderer) const;
private:
    int requested = 3;
    std::string root;
    std::vector<std::pair<const char*,std::optional<std::string>>> original;
};

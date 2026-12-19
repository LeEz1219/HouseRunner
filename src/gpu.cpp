#include "gpu.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#ifdef __linux__
#include <dirent.h>
#include <unistd.h>
#endif

namespace {
using std::string;
constexpr const char* labels[] = {"Auto", "NVIDIA", "Intel", "System default"};
constexpr const char* tokens[] = {"auto", "nvidia", "intel", "system"};
constexpr const char* overrides[] = {
    "DRI_PRIME", "GALLIUM_DRIVER", "MESA_LOADER_DRIVER_OVERRIDE",
    "__EGL_VENDOR_LIBRARY_FILENAMES", "__EGL_VENDOR_LIBRARY_DIRS"
};

string lower(string value) {
    for (char& c : value) c = char(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
#ifdef __linux__
string env(const char* name) {
    const char* value = std::getenv(name);
    return value ? value : "";
}
void set(const char* key, const char* value) {
    if ((value ? setenv(key, value, 1) : unsetenv(key)) != 0)
        throw std::runtime_error(string("Could not set GPU environment variable ") + key);
}
bool userOverride() {
    auto software = lower(env("LIBGL_ALWAYS_SOFTWARE"));
    if (!software.empty() && software != "0" && software != "no" &&
        software != "off" && software != "false") return true;
    for (auto key : overrides) if (!env(key).empty()) return true;
    const auto prime = env("__NV_PRIME_RENDER_OFFLOAD");
    const auto glx = env("__GLX_VENDOR_LIBRARY_NAME");
    return (!prime.empty() && prime != "1") || (!glx.empty() && glx != "nvidia");
}
template<class Visitor> bool anyFile(const string& path, Visitor visit) {
    DIR* dir = opendir(path.c_str());
    if (!dir) return false;
    bool found = false;
    while (auto* entry = readdir(dir)) {
        if (entry->d_name[0] != '.' && visit(string(entry->d_name))) {
            found = true;
            break;
        }
    }
    closedir(dir);
    return found;
}
bool hasNvidiaDriver(const string& root) {
    // A PCI vendor ID alone can also belong to an unbound or disabled device.
    const string driver = root + "/sys/bus/pci/drivers/nvidia/";
    return anyFile(root + "/proc/driver/nvidia/gpus", [](const string&){return true;}) ||
           anyFile(driver, [&](const string& name){
               return access((driver + name + "/vendor").c_str(), F_OK) == 0;
           }) ||
           anyFile(root + "/dev", [](const string& name){
               return name.size() > 6 && name.compare(0, 6, "nvidia") == 0 &&
                   name.find_first_not_of("0123456789", 6) == string::npos;
           });
}
string field(const string& path) {
    FILE* f = std::fopen(path.c_str(), "r");
    if (!f) return {};
    char buf[32]{};
    const bool ok = std::fgets(buf, sizeof buf, f) != nullptr;
    std::fclose(f);
    if (!ok) return {};
    string s(buf);
    return s.substr(0, s.find_first_of("\r\n"));
}
string intelSlot(const string& root) {
    // Mesa accepts a PCI address, independent of the card numbering and of
    // which adapter drives the monitor. Prefer the CPU's usual graphics slot.
    const string bus = root + "/sys/bus/pci/devices/";
    string best;
    int rank = -1;
    anyFile(bus, [&](const string& id){
        if (id.size()!=12 || id[4]!=':' || id[7]!=':' || id[10]!='.') return false;
        for (int i : {0,1,2,3,5,6,8,9,11})
            if (!std::isxdigit(static_cast<unsigned char>(id[i]))) return false;
        const string prefix = bus + id + "/";
        if (field(prefix + "vendor") != "0x8086" ||
            field(prefix + "class").compare(0,4,"0x03") != 0) return false;
        const int score = id.substr(5) == "00:02.0" ? 2 : field(prefix + "boot_vga") == "1" ? 1 : 0;
        if (score > rank || (score == rank && id < best)) { best = id; rank = score; }
        return false;
    });
    if (best.empty()) return {};
    best[4] = best[7] = best[10] = '_';
    return "pci-" + best;
}
#endif
}

GpuChoice::GpuChoice(const std::string& filesystemRoot) : root(filesystemRoot) {
    auto remember = [&](const char* key) {
        const char* value = std::getenv(key);
        original.emplace_back(key, value ? std::optional<string>(value) : std::nullopt);
    };
    for (auto key : overrides) remember(key);
    for (auto key : {"LIBGL_ALWAYS_SOFTWARE", "SDL_VIDEODRIVER", "__GLX_VENDOR_LIBRARY_NAME",
                     "__NV_PRIME_RENDER_OFFLOAD", "__NV_PRIME_RENDER_OFFLOAD_PROVIDER"}) remember(key);
}
const char* GpuChoice::label(int id) { return id >= 0 && id < 4 ? labels[id] : "Unknown"; }
const char* GpuChoice::token(int id) { return id >= 0 && id < 4 ? tokens[id] : ""; }
int GpuChoice::parse(std::string value) {
    const auto s = lower(value);
    for (int i = 0; i < 4; ++i) if (s == tokens[i]) return i;
    return -1;
}
void GpuChoice::restore() {
#ifdef __linux__
    for (const auto& entry : original) {
        const char* current = std::getenv(entry.first);
        if (entry.second) {
            if (!current || *entry.second != current) set(entry.first, entry.second->c_str());
        } else if (current) set(entry.first, nullptr);
    }
#endif
    requested = 3;
}
void GpuChoice::select(int id) {
    if (id < 0 || id >= 4) throw std::invalid_argument("Invalid GPU preference");
    restore();
#ifdef __linux__
    if (id == 3) return;
    if (id == 0) {
        if (userOverride() || !hasNvidiaDriver(root)) return;
        id = 1;
    } else {
        // A manual choice is stronger than inherited software/driver hints.
        for (auto key : overrides) set(key, nullptr);
        set("LIBGL_ALWAYS_SOFTWARE", nullptr);
    }
    requested = id;
    if (id == 1) {
        set("__NV_PRIME_RENDER_OFFLOAD", "1");
        set("__GLX_VENDOR_LIBRARY_NAME", "nvidia");
        if (!env("WAYLAND_DISPLAY").empty() && !env("DISPLAY").empty() &&
            env("SDL_VIDEODRIVER").empty()) set("SDL_VIDEODRIVER", "x11");
    } else {
        set("__NV_PRIME_RENDER_OFFLOAD", nullptr);
        set("__NV_PRIME_RENDER_OFFLOAD_PROVIDER", nullptr);
        set("__GLX_VENDOR_LIBRARY_NAME", "mesa");
        const auto slot = intelSlot(root);
        if (!slot.empty()) set("DRI_PRIME", slot.c_str());
    }
#endif
}
bool GpuChoice::matches(const std::string& vendor, const std::string& renderer) const {
    if (requested == 3) return true;
    const auto desc = lower(renderer);
    if (desc.empty()) return false;
    for (auto cpu : {"llvmpipe","softpipe","swrast","software rasterizer","swiftshader"})
        if (desc.find(cpu) != string::npos) return false;
    // Trust a concrete renderer name ahead of a generic or hybrid vendor string.
    const auto target = token(requested);
    if (desc.find(target) != string::npos) return true;
    if (desc.find("intel") != string::npos || desc.find("nvidia") != string::npos) return false;
    return lower(vendor).find(target) != string::npos;
}

#include "../src/gpu.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#include <string>

namespace {
using std::string;
namespace fs = std::filesystem;
void require(bool ok, const string& why) {
    if (!ok) throw std::runtime_error(why);
}
void expect(const char* key, const char* value) {
    const auto* actual = std::getenv(key);
    require(value ? actual && string(actual) == value : !actual, string("Unexpected ") + key);
}
void file(const string& path, const char* value) {
    fs::create_directories(fs::path(path).parent_path());
    FILE* f = std::fopen(path.c_str(),"w");
    require(f && std::fprintf(f,"%s\n",value) >= 0 && !std::fclose(f),"Cannot create fixture");
}
void tests(const string& root) {
    // This process works with an isolated environment and fake device tree.
    clearenv();
    for (int id = 0; id < 4; ++id) {
        require(GpuChoice::parse(GpuChoice::token(id)) == id,"Token round trip");
        require(*GpuChoice::label(id),"Missing GPU label");
    }
    require(GpuChoice::parse("bad") == -1 && GpuChoice::parse("") == -1,"Invalid token accepted");
    const string intel = "Mesa Intel(R) Iris(R) Xe Graphics (RPL-P)";
    const string nv = "NVIDIA GeForce RTX 3050 Laptop GPU/PCIe/SSE2";
    const string sw = "llvmpipe (LLVM 19.1.7, 256 bits)";
    GpuChoice gpu(root);
    gpu.select(0);
    require(!gpu.requestedNvidia() && gpu.matches("Mesa",sw),"Auto without driver");
    gpu.select(1);
    require(gpu.requestedNvidia(),"Manual selection with hidden /sys");
    expect("__NV_PRIME_RENDER_OFFLOAD","1");
    expect("__GLX_VENDOR_LIBRARY_NAME","nvidia");
    require(gpu.matches("NVIDIA Corporation",nv) && gpu.matches("Mesa",nv),"Genuine NVIDIA rejected");
    require(!gpu.matches("NVIDIA Corporation",sw) && !gpu.matches("NVIDIA Corporation",intel),
            "Wrong NVIDIA renderer accepted");
    gpu.select(2);
    expect("__NV_PRIME_RENDER_OFFLOAD",nullptr);
    expect("__GLX_VENDOR_LIBRARY_NAME","mesa");
    expect("DRI_PRIME",nullptr);
    require(gpu.matches("Mesa",intel) && !gpu.matches("NVIDIA",nv) && !gpu.matches("Intel",sw),
            "Intel verification");
    gpu.restore();
    expect("__GLX_VENDOR_LIBRARY_NAME",nullptr);

    const auto bus = root + "/sys/bus/pci/devices/";
    file(bus + "0000:01:00.0/vendor","0x10de");
    file(bus + "0000:01:00.0/class","0x030000");
    file(bus + "0000:00:02.0/vendor","0x8086");
    file(bus + "0000:00:02.0/class","0x0c0330");
    file(bus + "0000:03:00.0/vendor","0x8086");
    file(bus + "0000:03:00.0/class","0x030200");
    file(bus + "0000:03:00.0/boot_vga","1");
    gpu.select(2);
    expect("DRI_PRIME","pci-0000_03_00_0");
    file(bus + "0000:00:02.0/class","0x030000");
    gpu.select(2);
    expect("DRI_PRIME","pci-0000_00_02_0");
    gpu.select(0);
    require(!gpu.requestedNvidia(),"Unbound NVIDIA device detected as active");
    for (const auto* indicator : {"/dev/nvidia0", "/proc/driver/nvidia/gpus/0000:01:00.0",
                                 "/sys/bus/pci/drivers/nvidia/0000:01:00.0/vendor"}) {
        file(root + indicator,"0x10de");
        gpu.select(0);
        require(gpu.requestedNvidia() && !gpu.matches("Mesa",intel),"Unverified auto offload");
        fs::remove(root + indicator);
    }
    file(root + "/dev/nvidia0","");
    gpu.restore();
    setenv("WAYLAND_DISPLAY","wayland-0",1);
    setenv("DISPLAY",":0",1);
    gpu.select(0);
    expect("SDL_VIDEODRIVER","x11");
    gpu.restore();
    expect("SDL_VIDEODRIVER",nullptr);
    setenv("SDL_VIDEODRIVER","wayland",1);
    setenv("LIBGL_ALWAYS_SOFTWARE","0",1);
    GpuChoice wayland(root);
    wayland.select(0);
    expect("SDL_VIDEODRIVER","wayland");
    require(wayland.requestedNvidia(),"False software override");
    wayland.restore();

    for (auto key : {"LIBGL_ALWAYS_SOFTWARE","DRI_PRIME","GALLIUM_DRIVER","MESA_LOADER_DRIVER_OVERRIDE",
                     "__EGL_VENDOR_LIBRARY_FILENAMES","__EGL_VENDOR_LIBRARY_DIRS","__GLX_VENDOR_LIBRARY_NAME"}) {
        setenv(key,"override",1);
        GpuChoice custom(root);
        custom.select(0);
        require(!custom.requestedNvidia(),string("Ignored ") + key);
        custom.select(1);
        require(custom.requestedNvidia(),"Explicit selection failed");
        custom.select(3);
        expect(key,"override");
        unsetenv(key);
    }
    setenv("__NV_PRIME_RENDER_OFFLOAD_PROVIDER","NVIDIA-G0",1);
    setenv("__NV_PRIME_RENDER_OFFLOAD","0",1);
    setenv("DRI_PRIME","",1);
    GpuChoice inherited(root);
    inherited.select(0);
    require(!inherited.requestedNvidia(),"Ignored explicit offload disable");
    inherited.select(2);
    expect("__NV_PRIME_RENDER_OFFLOAD_PROVIDER",nullptr);
    expect("DRI_PRIME","pci-0000_00_02_0");
    inherited.restore();
    expect("__NV_PRIME_RENDER_OFFLOAD_PROVIDER","NVIDIA-G0");
    expect("__NV_PRIME_RENDER_OFFLOAD","0");
    expect("DRI_PRIME","");
    expect("SDL_VIDEODRIVER","wayland");
}
}

int main() {
    char path[] = "/tmp/houserunner-gpu-XXXXXX";
    if (!mkdtemp(path)) return 1;
    int status = 0;
    try {
        tests(path);
        std::puts("PASS: GPU modes, hybrid PRIME, Intel PCI selection, software overrides, validation and environment restoration");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"GPU test failed: %s\n",e.what());
        status = 1;
    }
    fs::remove_all(path);
    return status;
}

// Exercise the actual 0.9.0 gameplay module without an Unreal installation.
// No viewport, RHI, audio device or native pawn is created by this binary.
#include "Game/RunnerFiles.hpp"
#include <iostream>
#include <stdexcept>

void VerifyRunnerProfile();

#ifndef HR_PROFILE_ONLY
#include "RunnerSession.h"
#include "RunnerWorld.h"
#include "RunnerQuality.h"
#include "Game/steady.hpp"
#include <array>
#include <string>

// The simulation uses its normal no-pawn collision path, as in -RunnerChecks.
thread_local Runner::ICollision* Runner::Collision = nullptr;
bool Runner::ReducedMemory(int) { return false; }
int Runner::ScenePercent(int tier) { return RenderPercent[tier]; }

// FCrc::MemCrc32 is supplied by Core in the engine. Match its incremental
// CRC32 here so a damaged record cannot silently fall back to survey data.
uint32_t ContactCRC(const void* data, int size, uint32_t prior)
{
    static constexpr auto table=[] {
        std::array<uint32_t,256> entries{};
        for (uint32_t i=0; i<entries.size(); ++i) {
            uint32_t value=i;
            for (int b=0; b<8; ++b) value=(value>>1)^((value&1)?0xedb88320u:0u);
            entries[i]=value;
        }
        return entries;
    }();
    auto bytes=static_cast<const uint8_t*>(data);
    uint32_t crc=~prior;
    for (int i=0; i<size; ++i) crc=table[(crc^bytes[i])&255]^(crc>>8);
    return ~crc;
}

// The replays depend on every bit of these results. Compare them with one
// recorded checksum, so a host that differs is reported here by name.
void VerifySteadyMath()
{
    uint32_t crc=0;
    const auto add=[&crc](float value) { crc=ContactCRC(&value,sizeof(value),crc); };
    for (int i=-200000; i<=200000; ++i) {
        const float x=float(i)*.0137f, y=float((i*7919)%20011)*.0031f;
        add(steady::sin(x));
        add(steady::cos(x));
        add(steady::exp(x*.03f));
        add(steady::atan2(y,x));
        add(steady::hypot(x,y));
    }
    if (crc!=0xab716805u) throw std::runtime_error("Simulation math differs on this host, CRC "+std::to_string(crc));
}
#endif

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
    try {
#ifdef HR_PROFILE_ONLY
        (void)argc;
        (void)argv;
        VerifyRunnerProfile();
        std::cout << "PASS standalone profile checks\n";
#else
        const bool day=argc==3 && std::filesystem::path(argv[2])=="--day";
        if (argc!=2 && !day) throw std::runtime_error("Expected absolute RunnerData directory, then an optional --day");
        VerifySteadyMath();
        const auto root=std::filesystem::path(argv[1]).u8string();
        Runner::Session session(std::string(reinterpret_cast<const char*>(root.data()),root.size()),
                                "", "Standalone checks", true);
        std::string replay;
        const auto failure=session.checks(day,&replay);
        if (!failure.empty()) throw std::runtime_error(failure);
        // The same line on every toolchain means the simulation is portable.
        if (day) std::cout << "REPLAY " << replay << '\n';
        std::cout << "PASS standalone 0.9.0 RunnerChecks (no Unreal engine or GPU)\n";
#endif
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL standalone: " << error.what() << '\n';
        return 1;
    }
}

#pragma once

#ifndef HR_PORTABLE_CHECKS
#include "HAL/Platform.h"
#endif
#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct Game;
namespace Runner
{
// The only data crossing the gameplay / engine boundary. The bridge has
// already reflected Y and converted source metres to the new UE scale.
using C3 = std::array<float,3>;
struct CharacterPart {
    C3 Center{},X{},Y{},Z{},Pigment{};
    float Coat = 0;
};
struct CharacterPose {
    int Index = -1;
    int OrnamentStart = -1;
    int Clip = 0;
    float Phase = 0, Yaw = 0, Tilt = 0, Scale = 1;
    C3 Origin{};
    std::vector<CharacterPart> Parts;
};
struct CharacterFrame {
    CharacterPose Hero, Studio;
    std::vector<CharacterPose> Wildlife;
    C3 Eye{}, StudioEye{}, StudioForward{}, StudioUp{};
    float Focal = 1, ScarePhase = 0;
    bool ScareVisible = false;
};
void CaptureCharacterFrame(CharacterFrame& Frame, const Game& Source);

constexpr int FirstAnimal=33, FirstScare=73, CharacterCount=103;
struct SourcePoint {
    C3 Position{},Normal{},Color{};
    int Joint=0;
    float Emission=0;
};
struct CharacterSource {
    int Id=0, FramesPerClip=0;
    std::vector<SourcePoint> Points;
    std::vector<uint32_t> Indices;
    std::vector<CharacterPart> Bind, Keys;
};
HOUSERUNNER_API std::string CharacterName(int Index);
#if WITH_EDITOR
HOUSERUNNER_API std::vector<CharacterSource> ReadCharacterSources(const std::string& DataRoot);
#endif
}


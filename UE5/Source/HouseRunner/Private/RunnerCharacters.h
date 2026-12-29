#pragma once

#include "RunnerCharacterFrame.h"
#include <memory>

class UWorld;
class UTextureRenderTarget2D;
namespace Runner
{
class FCharacterPresenter {
public:
    FCharacterPresenter();
    ~FCharacterPresenter();
    void Update(UWorld* World, const CharacterFrame& Frame, bool bPerformance=false);
    void Release();
    UTextureRenderTarget2D* Portrait() const;
private:
    struct FImpl;
    std::unique_ptr<FImpl> Impl;
};
}

#pragma once
#include "CoreMinimal.h"
#include "RunnerFrame.h"

class FTextureRenderTargetResource;
class FHouseRunnerGPU;
TSharedPtr<FHouseRunnerGPU,ESPMode::ThreadSafe> NewRunnerGPU();
void DrawRunnerFrame(TSharedPtr<FHouseRunnerGPU,ESPMode::ThreadSafe> GPU,
                     FTextureRenderTargetResource* Output, FTextureRenderTargetResource* Studio, std::shared_ptr<Runner::Frame> Frame);

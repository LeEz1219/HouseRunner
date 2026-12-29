#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "ShaderCore.h"

class FHouseRunnerModule final : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        AddShaderSourceDirectoryMapping(TEXT("/HouseRunner"), FPaths::ProjectDir() / TEXT("Shaders"));
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FHouseRunnerModule, HouseRunner, "HouseRunner");

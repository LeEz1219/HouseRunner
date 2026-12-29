#pragma once
#include "RunnerFractureData.h"

class UProceduralMeshComponent;
class UStaticMeshComponent;

namespace RunnerFracture
{
#if WITH_DEV_AUTOMATION_TESTS
bool ValidateCapGeometry(double& AreaLeft,double& AreaRight);
#endif

struct FBody
{
    UProceduralMeshComponent* Mesh = nullptr;
    int32 Exterior = 0, Cuts = 0;
    int32 Finish = 0;
    float ImpulseScale = 1.f;
    double SourceArea = 0., ExteriorArea = 0.;
};

class FBank
{
public:
    bool Break(UStaticMeshComponent& Component, AActor& Owner, int32 Id, int32 Count,
               FVector WorldImpact, TArray<FBody>& Bodies);
private:
    bool Read(int32 Id, UStaticMesh* Mesh, FSurface& Surface);
    TUniquePtr<FArchive> Reader;
    TArray<FRecord> Index;
    bool bTried = false;
};
}

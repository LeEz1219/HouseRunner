#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"
#include "RunnerPawn.generated.h"

class USphereComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMesh;
class UMaterialInterface;
struct FRunnerPhysics;
namespace Runner { struct WorldFrame; }

/** Driven in 120 Hz gameplay substeps by the controlling player's session. */
UCLASS(ClassGroup=Movement)
class URunnerMovementComponent final : public UPawnMovementComponent
{
    GENERATED_BODY()
public:
    URunnerMovementComponent();
    FVector AdvanceSphere(const FVector& From, const FVector& Goal, float Radius, bool& bBlocked);
    virtual FVector GetPenetrationAdjustment(const FHitResult& Hit) const override;
};

/** The live player body, collision scene, impact effects and chase camera. */
UCLASS()
class ARunnerPawn final : public APawn
{
    GENERATED_BODY()
public:
    ARunnerPawn();
    virtual UPawnMovementComponent* GetMovementComponent() const override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void Sync(const Runner::WorldFrame& Frame, float DeltaSeconds);
    int32 LiveFragments() const;

    // Live scene diagnostics for automated play tests.
    int32 RegisteredPieces = 0;
    int32 NativeRayCount = 0;
    int32 NativeHitCount = 0;
    int32 NativeMoveCount = 0;
    int32 NativeBlockCount = 0;
    int32 NativeStartOverlapCount = 0;
    int32 SpawnedFragments = 0;
    int32 CutFragments = 0;
    int32 FractureFallbacks = 0;
    int32 RemovedPieces = 0;
    int32 ResetCount = 0;

private:
    friend struct FRunnerPhysics;
    UPROPERTY(VisibleAnywhere, Category="HouseRunner") TObjectPtr<USphereComponent> Body;
    UPROPERTY(VisibleAnywhere, Category="HouseRunner") TObjectPtr<URunnerMovementComponent> Movement;
    UPROPERTY(VisibleAnywhere, Category="HouseRunner") TObjectPtr<UInstancedStaticMeshComponent> Streaks;
    UPROPERTY(VisibleAnywhere, Category="HouseRunner") TObjectPtr<UInstancedStaticMeshComponent> Chips;
    UPROPERTY(VisibleAnywhere, Category="HouseRunner") TObjectPtr<UPointLightComponent> Flash;
    UPROPERTY(Transient) TObjectPtr<UStaticMesh> Cube;
    UPROPERTY(Transient) TArray<TObjectPtr<UStaticMesh>> Shards;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> DebrisMaterial;
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> EffectMaterial;
    TSharedPtr<FRunnerPhysics> Scene;
    FVector ViewPosition = FVector::ZeroVector;
    FRotator ViewRotation = FRotator::ZeroRotator;
    float Focal = 1.73205f;
    bool bViewReady = false;
};

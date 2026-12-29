#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RunnerRigData.generated.h"

class UStaticMesh;

// An affine pose preserves the scale and shear used in the apparition
// performances. Wildlife poses are interpolated as rigid dual quaternions.
USTRUCT()
struct HOUSERUNNER_API FRunnerJoint
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, Category="Rig") FName Label;
    UPROPERTY(EditAnywhere, Category="Rig") FVector Center = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, Category="Rig") FVector X = FVector::ForwardVector;
    UPROPERTY(EditAnywhere, Category="Rig") FVector Y = FVector::RightVector;
    UPROPERTY(EditAnywhere, Category="Rig") FVector Z = FVector::UpVector;
    UPROPERTY(EditAnywhere, Category="Rig") FLinearColor Pigment = FLinearColor::White;
    UPROPERTY(EditAnywhere, Category="Rig") float Coat = 0;
    // Hero procedural slot. 1024 and up are the keyed class ornaments.
    UPROPERTY(EditAnywhere, Category="Rig") int32 MotionSlot = -1;
};

UCLASS(BlueprintType)
class HOUSERUNNER_API URunnerRigData final : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, Category="Character") TObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere, Category="Character") TObjectPtr<UStaticMesh> Accessories;
    UPROPERTY(EditAnywhere, Category="Character") FString DisplayName;
    // The integer part of the second UV set's U coordinate selects a
    // joint in this array. Hero joint transforms are evaluated at play time.
    UPROPERTY(EditAnywhere, Category="Rig", meta=(TitleProperty="Label")) TArray<FRunnerJoint> BindPose;
    // Per-part offsets applied to every live pose. Translation uses local
    // joint axes in centimetres, rotation uses degrees, scale multiplies size.
    UPROPERTY(EditAnywhere, Category="Rig") TArray<FTransform> JointOffsets;
    UPROPERTY(EditAnywhere, Category="Animation") TArray<FName> Clips;
    UPROPERTY(EditAnywhere, Category="Animation") int32 FramesPerClip = 0;
    UPROPERTY(EditAnywhere, Category="Animation") TArray<FRunnerJoint> Samples;
};

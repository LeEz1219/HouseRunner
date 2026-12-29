#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Engine/GameViewportClient.h"
#include "Components/SynthComponent.h"
#include "RunnerSession.h"
#include "HouseRunnerGame.generated.h"

class FHouseRunnerGPU;
struct FApartmentRuntime;
class UTextureRenderTarget2D;

UCLASS()
class AHouseRunnerGameMode final : public AGameModeBase
{
    GENERATED_BODY()
public:
    AHouseRunnerGameMode();
};

UCLASS()
class UHouseRunnerAudio final : public USynthComponent
{
    GENERATED_BODY()
public:
    std::shared_ptr<Runner::Session> Session;
    virtual bool Init(int32& Rate) override;
    virtual ISoundGeneratorPtr CreateSoundGenerator(const FSoundGeneratorInitParams& Params) override;
};

UCLASS()
class AHouseRunnerController final : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float DeltaSeconds) override;
    virtual bool InputKey(const FInputKeyEventArgs& Params) override;
    std::shared_ptr<Runner::Session> Session;
    TSharedPtr<FApartmentRuntime> Apartment;
    TSharedPtr<struct FRunnerGraphicsTest> GraphicsTest;
    bool bTyping=false;
    bool bTour=false;
private:
    void ApplyDisplay();
    void TickTour();
    UPROPERTY(Transient) TObjectPtr<UHouseRunnerAudio> Sound;
    FIntPoint LastMouse=FIntPoint(-1,-1);
    FVector2D Remainder=FVector2D::ZeroVector;
    bool bModeSet=false;
    int32 TourFrame=0;
};

UCLASS()
class UHouseRunnerViewport final : public UGameViewportClient
{
    GENERATED_BODY()
public:
    virtual bool InputChar(FViewport* InViewport,int32 ControllerId,TCHAR Character) override;
    virtual void LostFocus(FViewport* InViewport) override;
};

UCLASS()
class AHouseRunnerHUD final : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> Surface;
    TSharedPtr<FHouseRunnerGPU, ESPMode::ThreadSafe> Graphics;
};

#include "CoreMinimal.h"
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "HouseRunnerGame.h"
#include "Editor.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHouseRunnerPlayTest,"HouseRunner.Editor.Play",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FRunnerCheckPage,FAutomationTestBase*,Test,FKey,Key,FString,Expected);
bool FRunnerCheckPage::Update()
{
    auto* PC=GEditor->PlayWorld?GEditor->PlayWorld->GetFirstPlayerController<AHouseRunnerController>():nullptr;
    if(!PC||!PC->Session)
    {
        Test->AddError(TEXT("PIE controller or session missing"));
        return true;
    }
    if(Key.IsValid())
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1));
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Released,0));
    }
    const FString Actual=UTF8_TO_TCHAR(PC->Session->screenName());
    Test->TestEqual(FString::Printf(TEXT("HouseRunner page after %s"),*Key.ToString()),Actual,Expected);
    Test->AddInfo(FString::Printf(TEXT("PIE controller key %s, page %s"),*Key.ToString(),*Actual));
    return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FRunnerCapturePage,FString,Name);
bool FRunnerCapturePage::Update()
{
    FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
        FPaths::ScreenShotDir() / (TEXT("PIE-")+Name+TEXT(".png"))),false,false);
    return true;
}

bool FHouseRunnerPlayTest::RunTest(const FString& Parameters)
{
    if(GEditor->PlayWorld)
    {
        AddError(TEXT("An existing play session is open."));
        return false;
    }
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.f));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCheckPage(this,FKey(),TEXT("Title")));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCapturePage(TEXT("Title")));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.6f));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCheckPage(this,EKeys::Enter,TEXT("Play")));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.7f));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCapturePage(TEXT("Play")));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.5f));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCheckPage(this,EKeys::M,TEXT("Map")));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.4f));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCheckPage(this,EKeys::Eight,TEXT("Play")));
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.3f));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerCheckPage(this,EKeys::P,TEXT("Pause")));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.7f));
    return true;
}
#endif

#include "RunnerAuthorCommandlet.h"
#include "Modules/ModuleManager.h"
#include "AssetCompilingManager.h"
#include "StaticMeshCompiler.h"

IMPLEMENT_MODULE(FDefaultModuleImpl,HouseRunnerAuthor)

void BuildRunnerMaterials(bool bRefresh);
void BuildRunnerFragments();
void AuditRunnerContent();
void RepairRunnerTangents();
void PreserveRunnerFloorFallbacks();
void ExportRunnerFractureData();
void BuildRunnerSurfaces(const FString& Params);
void BuildRunnerPrints();
void BuildRunnerCharacters();
void BuildRunnerCouchMaterials(bool Update);
void SurveyRunnerCouch(bool Place);
void BuildRunnerRoom(const FString& Params);

URunnerAuthorCommandlet::URunnerAuthorCommandlet()
{
    IsClient=false; IsServer=false; IsEditor=true; LogToConsole=true;
}
int32 URunnerAuthorCommandlet::Main(const FString& Params)
{
    try
    {
        if(FParse::Param(*Params,TEXT("CouchFinishes"))) BuildRunnerCouchMaterials(true);
        if(FParse::Param(*Params,TEXT("SurveyCouch"))||FParse::Param(*Params,TEXT("PlaceCouchSets"))) SurveyRunnerCouch(FParse::Param(*Params,TEXT("PlaceCouchSets")));
        if(FParse::Param(*Params,TEXT("RepairTangents"))) RepairRunnerTangents();
        if(FParse::Param(*Params,TEXT("FloorFallbacks"))) PreserveRunnerFloorFallbacks();
        if(FParse::Param(*Params,TEXT("Materials"))) BuildRunnerMaterials(FParse::Param(*Params,TEXT("RefineFinishes")));
        if(FParse::Param(*Params,TEXT("Characters"))) BuildRunnerCharacters();
        if(FParse::Param(*Params,TEXT("Fragments"))) BuildRunnerFragments();
        if(FParse::Param(*Params,TEXT("Room"))) BuildRunnerRoom(Params);
        if(FParse::Param(*Params,TEXT("ReferencePrints"))) BuildRunnerPrints();
        if(FParse::Param(*Params,TEXT("SurfaceDetails"))) BuildRunnerSurfaces(Params);
        FAssetCompilingManager::Get().FinishAllCompilation();
        if(FParse::Param(*Params,TEXT("FractureData")))ExportRunnerFractureData();
        if(FParse::Param(*Params,TEXT("Audit")))AuditRunnerContent();
        UE_LOG(LogTemp,Display,TEXT("HouseRunner native authoring finished."));
        return 0;
    }
    catch (const std::exception& E)
    {
        UE_LOG(LogTemp,Error,TEXT("Asset generation stopped: %s"),UTF8_TO_TCHAR(E.what()));
        return 1;
    }
}

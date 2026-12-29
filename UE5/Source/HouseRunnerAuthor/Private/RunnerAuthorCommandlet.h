#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "RunnerAuthorCommandlet.generated.h"

UCLASS()
class URunnerAuthorCommandlet final : public UCommandlet
{
    GENERATED_BODY()
public:
    URunnerAuthorCommandlet();
    virtual int32 Main(const FString& Params) override;
};

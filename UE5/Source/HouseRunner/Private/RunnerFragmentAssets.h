#pragma once

#include "CoreMinimal.h"

namespace RunnerFragments
{
constexpr int32 Count = 16;
inline FString Name(int32 Index) { return FString::Printf(TEXT("SM_Shard_%02d"), Index + 1); }
inline FString Package(int32 Index) { return TEXT("/Game/HouseRunner/Fragments/") + Name(Index); }
inline FString Object(int32 Index) { return Package(Index) + TEXT(".") + Name(Index); }
}

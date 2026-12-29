// Editor-only asset authoring. The game consumes regular UE textures, parent
// materials and material instances, without generating maps at runtime.
#include "CoreMinimal.h"
#include <stdexcept>
#include "AssetRegistry/AssetRegistryModule.h"
#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "MaterialEditingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionDistance.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionOneMinus.h"
#include "Materials/MaterialExpressionPanner.h"
#include "Materials/MaterialExpressionPerInstanceCustomData.h"
#include "Materials/MaterialExpressionPower.h"
#include "Materials/MaterialExpressionReflectionVectorWS.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionSmoothStep.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Materials/MaterialExpressionVertexInterpolator.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace RunnerMaterials
{
const FString Root = TEXT("/Game/HouseRunner/Materials/");
// Explicit opt-in only. Ordinary -Materials always preserves existing assets.
static bool Refresh = false;

template <typename T> T *Existing(const FString &Path)
{
    const FString PackageName = Root + Path;
    if (!FPackageName::DoesPackageExist(PackageName))
        return nullptr;
    const FString ObjectPath = PackageName + TEXT(".") + FPackageName::GetShortName(PackageName);
    T *Asset = LoadObject<T>(nullptr, *ObjectPath);
    if (!Asset)
        throw std::runtime_error(
            TCHAR_TO_UTF8(*FString::Printf(TEXT("Refusing to replace unreadable asset %s"), *ObjectPath)));
    return Asset;
}

template <typename T> T *Create(const FString &Path)
{
    UPackage *Owner = CreatePackage(*(Root + Path));
    return NewObject<T>(Owner, FName(*FPackageName::GetShortName(Path)),
                        RF_Standalone | RF_Public | RF_Transactional);
}

void Save(UObject *Asset)
{
    UPackage *Owner = Asset->GetOutermost();
    if (!Owner->IsFullyLoaded()) Owner->FullyLoad();
    if (!FPackageName::DoesPackageExist(Owner->GetName())) FAssetRegistryModule::AssetCreated(Asset);
    Asset->MarkPackageDirty();
    const FString File =
        FPackageName::LongPackageNameToFilename(Owner->GetName(), FPackageName::GetAssetPackageExtension());
    FSavePackageArgs Args;
    Args.TopLevelFlags = RF_Public | RF_Standalone;
    Args.SaveFlags = SAVE_NoError;
    if (!UPackage::SavePackage(Owner, Asset, *File, Args))
        throw std::runtime_error(TCHAR_TO_UTF8(*FString::Printf(TEXT("Could not save %s"), *File)));
}

TArray<FColor> ReadRGBA(const TCHAR *File, int32 Width, int32 Height)
{
    TArray<uint8> Bytes;
    const FString Filename = FPaths::ProjectContentDir() / TEXT("RunnerData/assets") / File;
    if (!FFileHelper::LoadFileToArray(Bytes, *Filename) || Bytes.Num() != 8 + Width * Height * 4 ||
        FMemory::Memcmp(Bytes.GetData(), &Width, 4) || FMemory::Memcmp(Bytes.GetData() + 4, &Height, 4))
        throw std::runtime_error(
            TCHAR_TO_UTF8(*FString::Printf(TEXT("Missing or invalid authored atlas %s"), *Filename)));
    TArray<FColor> Pixels;
    Pixels.SetNumUninitialized(Width * Height);
    ParallelFor(Height,
                [&](int32 Y)
                {
                    for (int32 X = 0; X < Width; ++X)
                    {
                        const int32 I = Y * Width + X;
                        const uint8 *P = Bytes.GetData() + 8 + 4 * I;
                        Pixels[I] = FColor(P[0], P[1], P[2], P[3]);
                    }
                });
    return Pixels;
}

UTexture2D *Texture(const FString &Path, int32 Size, const TArray<FColor> &Pixels,
                    TextureCompressionSettings Compression, bool bClamp = false)
{
    UTexture2D *Result = Existing<UTexture2D>(Path);
    if(Result && !Refresh) return Result;
    if(Result) Result->PreEditChange(nullptr);
    else Result=Create<UTexture2D>(Path);
    Result->Source.Init(Size, Size, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8 *>(Pixels.GetData()));
    Result->CompressionSettings = Compression;
    Result->VirtualTextureStreaming = false;
    Result->SRGB = Compression == TC_BC7 || Compression == TC_Default;
    Result->LODGroup = Compression == TC_Normalmap ? TEXTUREGROUP_WorldNormalMap : TEXTUREGROUP_World;
    // The projection UVs are multiplied by instance parameters. Conservative
    // streaming estimates otherwise leave a nearby surface at a distant mip.
    Result->NeverStream = true;
    Result->MipGenSettings = Result->SRGB ? (bClamp ? TMGS_Sharpen5 : TMGS_Sharpen3) : TMGS_SimpleAverage;
    Result->AddressX = Result->AddressY = bClamp ? TA_Clamp : TA_Wrap;
    Result->PostEditChange();
    Save(Result);
    return Result;
}

// The maps are periodic even at the endpoints of a mip chain. The seed stays
// stationary between channels, so roughness and height follow each fibre.
float Hash(int32 X, int32 Y)
{
    uint32 H = uint32(X) * 0x8DA6B343u + uint32(Y) * 0xD8163841u + 9167u;
    H = (H ^ (H >> 16)) * 0x7FEB352Du;
    H = (H ^ (H >> 15)) * 0x846CA68Bu;
    return float((H ^ (H >> 16)) & 65535u) / 65535.f;
}
float Smooth(float T)
{
    T = FMath::Clamp(T, 0.f, 1.f);
    return T * T * (3.f - 2.f * T);
}
float Noise(float U, float V, int32 PeriodX, int32 PeriodY)
{
    const float X = U * PeriodX, Y = V * PeriodY;
    const int32 I = FMath::FloorToInt(X), J = FMath::FloorToInt(Y);
    const float A = Smooth(X - I), B = Smooth(Y - J);
    const int32 L = (I + PeriodX * 4) % PeriodX, R = (L + 1) % PeriodX;
    const int32 T = (J + PeriodY * 4) % PeriodY, D = (T + 1) % PeriodY;
    return FMath::Lerp(FMath::Lerp(Hash(L, T), Hash(R, T), A), FMath::Lerp(Hash(L, D), Hash(R, D), A), B) - .5f;
}
float Seam(float Position, float Width)
{
    float D = FMath::Abs(Position - FMath::RoundToFloat(Position)) / Width;
    return 1.f - Smooth(D);
}
uint8 Quantize(float V) { return uint8(FMath::Clamp(FMath::RoundToInt(255.f * V), 0, 255)); }

enum class EFinish : uint8
{
    Plaster,
    Vinyl,
    Clay,
    Oak,
    Weave,
    Steel,
    Glass,
    Opal,
    Vein,
    Felt,
    Lacquer,
    Paper,
    Scute,
    Slab
};

struct FMaps
{
    UTexture2D *Color;
    UTexture2D *Normal;
    UTexture2D *ORM;
};

FMaps Bake(const TCHAR *Name, EFinish Type, int32 Size, const TArray<FColor> &Grain)
{
    const FString Stem = FString(TEXT("Textures/T_")) + Name;
    const FString D = Stem + TEXT("_BaseColor"), N = Stem + TEXT("_Normal"), M = Stem + TEXT("_ORM");
    FMaps Result{Existing<UTexture2D>(D), Existing<UTexture2D>(N), Existing<UTexture2D>(M)};
    const bool Update = Refresh && Type!=EFinish::Oak && Type!=EFinish::Paper &&
                        Type!=EFinish::Opal && Type!=EFinish::Weave;
    if (!Update && Result.Color && Result.Normal && Result.ORM)
        return Result;
    UE_LOG(LogTemp, Display, TEXT("Baking %s surface at %d x %d"), Name, Size, Size);
    TArray<FColor> Color, Normal, Masks;
    TArray<float> Height;
    Color.SetNumUninitialized(Size * Size);
    Normal.SetNumUninitialized(Size * Size);
    Masks.SetNumUninitialized(Size * Size);
    Height.SetNumUninitialized(Size * Size);
    ParallelFor(
        Size,
        [&](int32 Y)
        {
            const float V = (float(Y) + .5f) / Size;
            for (int32 X = 0; X < Size; ++X)
            {
                const float U = (float(X) + .5f) / Size;
                const int32 I = Y * Size + X;
                const FColor &G = Grain[(Y * 1024 / Size) * 1024 + X * 1024 / Size];
                const float Grit = .36f * (G.R / 255.f - .5f) + .64f * (Hash(X, Y) - .5f);
                const float Pool = Noise(U, V, 7, 9), Speck = Noise(U, V, 117, 113);
                float Tone = .9f, R = .5f, H = 0, Metal = 0;
                FVector3f Tint(1, 1, 1);
                constexpr float Tau = 6.28318530718f;
                switch (Type)
                {
                case EFinish::Oak:
                {
                    // A shallow bend breaks the straight grain without
                    // producing concentric ripples around every pin knot.
                    float Bend = 0, Heart = 0;
                    auto Knot = [&](float A, float B, float Width, float Length)
                    {
                        const float DX = U - A - FMath::RoundToFloat(U - A);
                        const float DY = V - B - FMath::RoundToFloat(V - B);
                        const float X1 = DX / Width, Y1 = DY / Length;
                        const float D2 = X1 * X1 + Y1 * Y1;
                        const float Falloff = Smooth(1.f - D2 / 9.f);
                        Bend -= .36f * DX * Falloff;
                        Heart += Smooth(1.f - D2 + .32f * Speck);
                    };
                    Knot(.274f, .326f, .009f, .018f);
                    Knot(.719f, .714f, .006f, .012f);
                    const float T = U + Bend + .014f * Noise(U, V, 6, 6)
                                    + .004f * Noise(U, V, 19, 14) + .0008f * Noise(U, V, 61, 48);
                    const float Latewood = Noise(T, V, 93, 28);
                    const float Fibres = Noise(T, V, 388, 101);
                    const float Fine = Noise(T, V, 837, 269);
                    const float Band = Noise(T, V, 46, 11);
                    const float Pores = Noise(T, V, 972, 489);
                    const float Fleck = Smooth((Pores + .13f * Fibres - .286f) * 5.5f);
                    const float Figure = .154f * Latewood + .184f * Fibres + .134f * Fine
                                       + .085f * Band + .067f * Pool - .118f * Heart;
                    Tone = .921f + Figure - .093f * Fleck + .042f * Grit + .034f * Speck;
                    Tint = FVector3f(1, .986f + .16f * Figure, .965f + .27f * Figure);
                    // Satin clear finish smooths the pores, keeping reflected
                    // highlights continuous even at the low player camera.
                    H = .057f * Fibres + .03f * Fine - .034f * Fleck + .012f * Grit + .016f * Speck;
                    R = .346f + .038f * Fleck + .053f * Fibres + .042f * Pool + .032f * Latewood;
                    break;
                }
                case EFinish::Weave:
                {
                    // Fine jersey loops with a soft nap. Each row curves
                    // through the previous stitch instead of an open lattice.
                    const float A = U * 69.f + .16f * Noise(U, V, 16, 13) + .048f * Speck;
                    const float B = V * 81.f + .18f * Noise(U, V, 19, 12) + .09f * Pool;
                    const float XThread = FMath::Abs(A - FMath::RoundToFloat(A));
                    const float Arch = .246f + .141f * FMath::Sin(Tau * B);
                    const float Loop = Smooth(1.f - FMath::Abs(XThread - Arch) / .232f);
                    const float Nap = Noise(U, V, 392, 243);
                    const float Yarn = Noise(U, V, 74, 52);
                    H = .247f * Loop + .081f * Nap + .074f * Grit + .087f * Yarn;
                    Tone = .814f + .143f * Loop + .156f * Nap + .128f * Grit + .105f * Pool + .141f * Yarn;
                    R = .844f - .057f * Loop + .049f * Grit + .076f * Yarn;
                    break;
                }
                case EFinish::Steel:
                {
                    const float Brush = Noise(U, V, 8, 421) + .33f * Noise(U, V, 32, 173);
                    const float Scratch = Smooth((Noise(U, V, 6, 431) - .32f) * 7.f);
                    H = .145f * Brush - .2f * Scratch;
                    Tone = .93f + .18f * Brush - .16f * Scratch + .093f * Pool;
                    Tint = FVector3f(.96f, .98f, 1);
                    R = .214f + .162f * Brush + .166f * Scratch + .081f * Pool;
                    Metal = .94f - .1f * Scratch;
                    break;
                }
                case EFinish::Vinyl:
                case EFinish::Clay:
                case EFinish::Slab:
                {
                    const bool bVinyl = Type == EFinish::Vinyl, bSlab = Type == EFinish::Slab;
                    const float Grout = bSlab ? 0.f : FMath::Max(Seam(U * 2, .008f), Seam(V * 2, .008f));
                    const float Chalk = Noise(U + .12f * Pool, V + .065f * Pool, 33, 22);
                    const float Pit = Smooth((Speck + .3f * Grit - .28f) * 5.f);
                    const float Vein = Seam(5.f * V + 2.f * U + 1.3f * Pool + .24f * Chalk, .048f);
                    Tone = .923f + .204f * Pool + .18f * Chalk - .37f * Pit - .54f * Grout + .14f * Grit;
                    if (bVinyl || bSlab)
                    {
                        Tone -= .23f * Vein;
                        Tint = FVector3f(1, .99f - .03f * Vein, .97f - .07f * Vein);
                    }
                    H = .064f * Grit + .21f * Chalk - .286f * Pit - 1.15f * Grout + .119f * Speck;
                    R = (bVinyl ? .283f : bSlab ? .411f : .498f) + .13f * Speck + .35f * Grout + .12f * Pit + .11f * Chalk;
                    break;
                }
                case EFinish::Vein:
                {
                    const float Midrib = Seam(U - .5f, .021f);
                    const float Rib = Seam(V * 14.f + FMath::Abs(U - .5f) * 5.f + .14f * Pool, .09f);
                    const float Cells = Noise(U, V, 105, 133);
                    H = .22f * Midrib + .175f * Rib + .065f * Cells + .05f * Grit;
                    Tone = .842f + .235f * Midrib + .12f * Rib + .22f * Pool + .18f * Cells;
                    Tint = FVector3f(.911f + .15f * Rib, 1, .834f + .11f * Midrib);
                    R = .41f + .1f * Rib + .11f * Cells;
                    break;
                }
                case EFinish::Glass:
                {
                    // Uneven, sparsely scattered beads. Most of the panel stays clear.
                    const float CellX = U * 32, CellY = V * 32;
                    const int32 CX = int32(CellX), CY = int32(CellY);
                    const float S = Hash(CX, CY);
                    const float DX = CellX - CX - .3f - .4f * Hash(CX + 6, CY);
                    const float DY = (CellY - CY - .3f - .4f * Hash(CX, CY + 3)) * .86f;
                    const float Bead = S > .53f ? Smooth(1.f - (DX * DX + DY * DY) / (.004f + .041f * S * S)) : 0.f;
                    H = 1.75f * Bead + .012f * Speck + .047f * Pool;
                    Tone = .963f - .22f * Bead;
                    R = .083f + .027f * Speck + .16f * Bead + .041f * Pool;
                    break;
                }
                case EFinish::Scute:
                {
                    const float A = U * 14 + .07f * Speck, B = V * 16 + .115f * Pool;
                    const float Tile = .5f + .5f * FMath::Cos(Tau * (A + .25f * FMath::Cos(UE_PI * B)));
                    const float Ridge = Seam(B + .27f * Tile, .16f);
                    H = .72f * Tile - .42f * Ridge + .1f * Speck + .043f * Grit;
                    Tone = .92f - .28f * Ridge + .104f * Tile + .149f * Speck + .067f * Grit;
                    R = .396f + .18f * Ridge + .139f * Speck;
                    break;
                }
                case EFinish::Felt:
                    H = .41f * Speck + .216f * Grit;
                    Tone = .881f + .346f * Speck + .345f * Grit + .184f * Pool;
                    R = .87f + .091f * Grit;
                    break;
                case EFinish::Paper:
                    H = .04f * Grit + .046f * Speck;
                    Tone = .966f + .09f * Grit + .063f * Speck;
                    R = .638f + .084f * Speck + .067f * Grit;
                    break;
                case EFinish::Lacquer:
                case EFinish::Opal:
                    H = .013f * Grit + .021f * Speck;
                    Tone = .975f + .037f * Speck + .036f * Grit;
                    R = (Type == EFinish::Opal ? .33f : .165f) + .05f * Speck;
                    break;
                case EFinish::Plaster:
                {
                    const float Roller = Noise(U, V + Pool * .016f, 41, 47);
                    const float Pinhole = Smooth((Speck + .34f * Grit - .302f) * 6.f);
                    H = .194f * Speck + .098f * Grit + .289f * Roller - .244f * Pinhole;
                    Tone = .945f + .118f * Grit + .172f * Speck + .089f * Pool + .113f * Roller - .19f * Pinhole;
                    R = .526f + .103f * Grit + .156f * Speck + .245f * Pinhole + .21f * Roller;
                    break;
                }
                }
                // Correlated pigment, relief and polish. Frequencies wrap
                // independently so fine structure survives grazing views.
                const float GrainFine = Noise(U,V,701,673);
                if(Type==EFinish::Vinyl || Type==EFinish::Clay || Type==EFinish::Slab){
                    const float Lane=Seam(9*U+4*V+.06f*Noise(U,V,5,7),.008f);
                    const float Scuff=Lane*Smooth(4.f*Noise(U,V,11,12));
                    const float Salt=Smooth((GrainFine+.31f*Grit-.319f)*8.f);
                    const float Frit=Noise(U,V,264,286);
                    const float Joint=Type==EFinish::Slab?0.f:FMath::Max(Seam(U*2,.013f),Seam(V*2,.013f));
                    const float Edge=Joint*(.4f+Frit);
                    H+=.069f*Frit-.078f*Salt-.083f*Scuff-.195f*Edge;
                    R+=.08f*Frit-.09f*Scuff+.115f*Edge;
                    Tone+=.095f*Salt+.16f*Frit+.071f*Scuff-.115f*Edge;
                    if(Type==EFinish::Clay) Tint*=FVector3f(1,.983f+.17f*Pool,.94f+.18f*Pool);
                }else if(Type==EFinish::Felt){
                    const float Warp=.09f*Noise(U,V,9,8)+.01f*Speck;
                    const float Nap=Noise(U+.43f*Warp,V,616,121);
                    const float Tuft=Noise(U,V+.24f*Warp,98,567);
                    const float Matted=Smooth(.6f+Pool+Noise(U,V,24,26));
                    const float Felt=FMath::Lerp(Nap,Tuft,Matted);
                    H=.165f*Speck+.123f*Grit+.227f*Felt+.043f*GrainFine;
                    Tone=.894f+.22f*Felt+.23f*Speck+.161f*Grit+.132f*Pool;
                    R=.847f+.087f*Felt+.052f*Grit-.055f*(Matted-.5f);
                }else if(Type==EFinish::Vein){
                    const float Along=FMath::Abs(U-.5f);
                    const float Curl=.016f*Noise(U,V,7,9);
                    const float Side=Seam(52.f*(V+Curl)+Along*18.f,.087f);
                    const float Cuticle=Noise(U,V,268,349);
                    H+=.113f*Side+.041f*Cuticle;
                    Tone+=.063f*Side+.141f*Cuticle;
                    Tint*=FVector3f(.965f+.16f*Pool,1,.945f-.121f*Pool);
                    R+=.067f*Cuticle-.049f*Side;
                }else if(Type==EFinish::Scute){
                    const float Rows=V*16+.12f*Pool;
                    const float Shifts=U*14+.25f*FMath::Cos(UE_PI*Rows);
                    const float Flute=Noise(Shifts/14.f,V,278,44);
                    const float Lip=Seam(Rows+.21f*FMath::Cos(Tau*Shifts),.11f);
                    H+=.094f*Flute-.253f*Lip+.035f*GrainFine;
                    Tone+=.173f*Flute-.104f*Lip;
                    R+=.142f*Lip+.064f*Flute;
                }else if(Type==EFinish::Steel||Type==EFinish::Lacquer){
                    const float Hairline=Noise(U,V,18,797);
                    const float Cuts=Smooth((Hairline-.21f)*9.f)*Smooth((Pool+.12f)*3.f);
                    const float Bloom=Noise(U+.012f*Speck,V,11,13);
                    const float Wear=Type==EFinish::Steel?1.f:.46f;
                    H+=Wear*(.066f*Hairline-.137f*Cuts);
                    R+=Wear*(.103f*Cuts+.075f*Bloom);
                    Tone+=Wear*(.096f*Hairline-.074f*Cuts);
                }else if(Type==EFinish::Glass){
                    const float Fog=Smooth((Noise(U,V,153,142)+.32f*GrainFine-.32f)*6.f);
                    H+=.36f*Fog;R+=.069f*Fog;
                }else if(Type==EFinish::Plaster){
                    const float Tooth=Noise(U,V,328,334)+.22f*GrainFine;
                    H+=.092f*Tooth;Tone+=.038f*Tooth;R+=.11f*Tooth;
                }
                Height[I] = H;
                const FVector3f L = Tint * FMath::Max(Tone, 0.f);
                Color[I] = FLinearColor(L.X, L.Y, L.Z).ToFColorSRGB();
                Masks[I] = FColor(255, Quantize(R), Quantize(Metal), 255);
            }
        });
    ParallelFor(Size,
                [&](int32 Y)
                {
                    const int32 Above = (Y + Size - 1) % Size, Below = (Y + 1) % Size;
                    for (int32 X = 0; X < Size; ++X)
                    {
                        const int32 I = Y * Size + X;
                        const float Left = Height[Y * Size + (X + Size - 1) % Size],
                                    Right = Height[Y * Size + (X + 1) % Size];
                        const float Top = Height[Above * Size + X], Bottom = Height[Below * Size + X];
                        float Relief=1.f;
                        if(Type==EFinish::Glass)Relief=2.25f;
                        if(Type==EFinish::Scute || Type==EFinish::Vein)Relief=1.82f;
                        if(Type==EFinish::Clay || Type==EFinish::Vinyl)Relief=1.44f;
                        const FVector3f V = FVector3f((Left-Right)*Relief,(Top-Bottom)*Relief,1.f).GetSafeNormal();
                        Normal[I] = FColor(Quantize(.5f * V.X + .5f), Quantize(.5f * V.Y + .5f),
                                           Quantize(.5f * V.Z + .5f), 255);
                        const float Hollow = FMath::Max(0.f, .25f * (Left + Right + Top + Bottom) - Height[I]);
                        Masks[I].R = Quantize(FMath::Max(.52f, 1.f - Hollow));
                    }
                });
    Result.Color = Texture(D, Size, Color, TC_BC7);
    Result.Normal = Texture(N, Size, Normal, TC_Normalmap);
    Result.ORM = Texture(M, Size, Masks, TC_Masks);
    return Result;
}

// All branches below create ordinary editor nodes. There are no Custom HLSL
// expressions or external shaders in these materials.
using Expr = UMaterialExpression;
struct FGraph
{
    UMaterial *Parent;
    template <class T> T *Node(int32 X, int32 Y)
    {
        return CastChecked<T>(UMaterialEditingLibrary::CreateMaterialExpression(Parent, T::StaticClass(), X, Y));
    }
    Expr *Scalar(const TCHAR *Key, float Value, int32 X, int32 Y, float Maximum = 2.f)
    {
        auto *P = Node<UMaterialExpressionScalarParameter>(X, Y);
        P->ParameterName = Key;
        P->ExpressionGUID = FGuid::NewGuid();
        P->DefaultValue = Value;
        P->SliderMax = Maximum;
        P->Group = TEXT("Surface");
        return P;
    }
    Expr *Color(const TCHAR *Key, FLinearColor Value, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionVectorParameter>(X, Y);
        P->ParameterName = Key;
        P->ExpressionGUID = FGuid::NewGuid();
        P->DefaultValue = Value;
        P->Group = TEXT("Pigment");
        return P;
    }
    Expr *UV(int32 Channel, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionTextureCoordinate>(X, Y);
        P->CoordinateIndex = Channel;
        return P;
    }
    Expr *Sample(const TCHAR *Key, UTexture2D *Map, Expr *Coordinates, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionTextureSampleParameter2D>(X, Y);
        P->ParameterName = Key;
        P->ExpressionGUID = FGuid::NewGuid();
        P->Group = TEXT("Texture maps");
        P->Texture = Map;
        P->SamplerType = Map->CompressionSettings == TC_Normalmap ? SAMPLERTYPE_Normal
                         : Map->CompressionSettings == TC_Masks   ? SAMPLERTYPE_Masks
                         : Map->SRGB ? SAMPLERTYPE_Color : SAMPLERTYPE_LinearColor;
        P->Coordinates.Connect(0, Coordinates);
        if (Map->AddressX == TA_Clamp)
        {
            // Sharper labels for the small cells in the print atlas.
            P->MipValueMode = TMVM_MipBias;
            P->ConstMipValue = -1;
        }
        return P;
    }
    Expr *Mask(Expr *Source, int Channel, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionComponentMask>(X, Y);
        P->Input.Connect(0, Source);
        P->R = Channel == 0;
        P->G = Channel == 1;
        P->B = Channel == 2;
        P->A = false;
        return P;
    }
    Expr *Product(Expr *A, Expr *B, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionMultiply>(X, Y);
        P->A.Connect(0, A);
        P->B.Connect(0, B);
        return P;
    }
    Expr *Ramp(Expr *Input, float Min, float Max, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionSmoothStep>(X, Y);
        P->Value.Connect(0, Input);
        P->ConstMin = Min;
        P->ConstMax = Max;
        return P;
    }
    Expr *Blend(Expr *A, Expr *B, Expr *Alpha, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionLinearInterpolate>(X, Y);
        P->A.Connect(0, A);
        P->B.Connect(0, B);
        P->Alpha.Connect(0, Alpha);
        return P;
    }
    Expr *Sum(Expr *A, Expr *B, int32 X, int32 Y)
    {
        auto *P = Node<UMaterialExpressionAdd>(X, Y);
        P->A.Connect(0, A);
        P->B.Connect(0, B);
        return P;
    }
    Expr *PigmentMask(Expr *Vertex, FColor RGB, const TCHAR *Name, int32 X, int32 Y)
    {
        // These two original pigments are reserved for special finishes.
        // Allow for a round trip through a linear 8-bit vertex buffer.
        auto *D = Node<UMaterialExpressionDistance>(X + 285, Y);
        D->A.Connect(0, Vertex);
        D->B.Connect(0, Color(Name, FLinearColor::FromSRGBColor(RGB), X, Y));
        auto *P = Node<UMaterialExpressionOneMinus>(X + 750, Y);
        P->Input.Connect(0, Ramp(D, .0045f, .012f, X + 500, Y));
        return P;
    }
    // ISM read in the vertex stage. Non-instanced meshes fall back to the
    // specified value, so BaseTint and EmissiveGain also work on their MIDs.
    Expr *Instance(int32 Index, int32 X, int32 Y)
    {
        const bool bRGB = Index == 0;
        const TCHAR *Name = bRGB ? TEXT("/Script/Engine.MaterialExpressionPerInstanceCustomData3Vector")
                                 : TEXT("/Script/Engine.MaterialExpressionPerInstanceCustomData");
        UClass *Type = FindObject<UClass>(nullptr, Name);
        if (!Type)
            throw std::runtime_error("The per-instance material expression is unavailable");
        Expr *E = UMaterialEditingLibrary::CreateMaterialExpression(Parent, Type, X, Y);
        if (bRGB)
        {
            auto *P = static_cast<UMaterialExpressionPerInstanceCustomData3Vector *>(E);
            P->DataIndex = 0;
            P->ConstDefaultValue = FLinearColor::White;
        }
        else
        {
            auto *P = static_cast<UMaterialExpressionPerInstanceCustomData *>(E);
            P->DataIndex = Index;
            P->ConstDefaultValue = Index == 3 ? .45f : 0.f;
        }
        auto *V = Node<UMaterialExpressionVertexInterpolator>(X + 260, Y);
        V->Input.Connect(0, E);
        return V;
    }
    void Output(EMaterialProperty Slot, Expr *Value)
    {
        FExpressionInput *Target = Parent->GetExpressionInputForProperty(Slot);
        if (!Target)
            throw std::runtime_error("Unsupported native material property");
        Target->Connect(0, Value);
    }
    void Finish()
    {
        Parent->UpdateCachedExpressionData();
        Parent->PostEditChange();
        Save(Parent);
    }
};

// A dry, optically smooth interface. Estimate absorption over the material
// depth in source millimetres, increasing the optical path at oblique angles.
// It has no dependency on the chilled vessels' droplet maps or distortion.
UMaterial *WorkingParent(const TCHAR *Name)
{
    if (auto* Parent=Existing<UMaterial>(Name))
    {
        Parent->PreEditChange(nullptr);
        UMaterialEditingLibrary::DeleteAllMaterialExpressions(Parent);
        return Parent;
    }
    return Create<UMaterial>(Name);
}

UMaterial *DryGlass()
{
    if (UMaterial *Found = Existing<UMaterial>(TEXT("M_Pane")); Found && !Refresh)
        return Found;
    UMaterial *Parent = WorkingParent(TEXT("M_Pane"));
    Parent->TwoSided = true;
    Parent->BlendMode = BLEND_Translucent;
    Parent->SetShadingModel(MSM_DefaultLit);
    Parent->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
    Parent->TranslucencyPass = MTP_BeforeDOF;
    Parent->bScreenSpaceReflections = true;
    Parent->bContactShadows = true;
    Parent->RefractionMethod = RM_None;
    FGraph G{Parent};
    auto *Vertex = G.Node<UMaterialExpressionVertexColor>(-1510, -1050);
    Expr *Tint = G.Color(TEXT("BaseTint"), FLinearColor(.86f, .982f, 1.f), -1510, -800);
    G.Output(MP_BaseColor, G.Product(Tint, Vertex, -680, -815));
    G.Output(MP_Specular, G.Scalar(TEXT("Specular"), .54f, -680, -570, 1));
    G.Output(MP_Roughness, G.Scalar(TEXT("Roughness"), .069f, -680, -365, 1));
    auto *Edge = G.Node<UMaterialExpressionFresnel>(-2050, 590);
    Edge->ExponentIn.Connect(0, G.Scalar(TEXT("FresnelPower"), 4.9f, -2410, 620, 7));
    Edge->BaseReflectFraction = .042f;
    auto *Path = G.Node<UMaterialExpressionLinearInterpolate>(-1790, 290);
    Path->ConstA = 1.f;
    Path->ConstB = 1.34f;
    Path->Alpha.Connect(0, Edge);
    Expr *Thickness = G.Scalar(TEXT("ThicknessMM"), 4.5f, -1820, 50, 30);
    // Painted glass uses 0..0.96 for 0..12 mm. Alpha 1 retains the
    // per-instance thickness on open shells, seams and unmeasured sheets.
    auto *Paint=G.Node<UMaterialExpressionMultiply>(-2620,-280);
    Paint->A.Connect(4,Vertex);Paint->ConstB=12.5f;
    Thickness=G.Blend(Paint,Thickness,G.Ramp(Paint,12.1f,12.45f,-2400,-270),-2020,-205);
    auto *Transmission = G.Node<UMaterialExpressionPower>(-1200, -30);
    Transmission->Base.Connect(0, G.Scalar(TEXT("TransmissionPerMM"), .981f, -1590, -180, 1));
    Transmission->Exponent.Connect(0, G.Product(Thickness, Path, -1480, 140));
    auto *Through = G.Node<UMaterialExpressionOneMinus>(-1250, 360);
    Through->Input.Connect(0, Edge);
    auto *Opacity = G.Node<UMaterialExpressionOneMinus>(-535, 185);
    Opacity->Input.Connect(0, G.Product(Through, Transmission, -870, 185));
    G.Output(MP_Opacity, Opacity);
    Expr *Rim = G.Color(TEXT("EdgeTint"), FLinearColor(.14f, .25f, .29f), -1400, 710);
    G.Output(MP_EmissiveColor, G.Product(Rim, Edge, -690, 685));
    G.Finish();
    return Parent;
}

void DryGlassInstance(const TCHAR *Name, UMaterial *Parent, bool bVessel)
{
    if (Existing<UMaterialInstanceConstant>(Name))
        return;
    auto *MI = Create<UMaterialInstanceConstant>(Name);
    MI->SetParentEditorOnly(Parent, false);
    auto Scalar = [&](const TCHAR *Key, float Value)
    { MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(FName(Key)), Value); };
    Scalar(TEXT("ThicknessMM"), bVessel ? 2.4f : 4.5f);
    Scalar(TEXT("TransmissionPerMM"), bVessel ? .935f : .981f);
    Scalar(TEXT("FresnelPower"), bVessel ? 3.05f : 4.9f);
    Scalar(TEXT("Roughness"), bVessel ? .126f : .069f);
    MI->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(TEXT("BaseTint"))),
        bVessel ? FLinearColor(.94f, 1.f, 1.058f) : FLinearColor(.83f, .973f, 1.01f));
    MI->PostEditChange();
    Save(MI);
}

enum class EParent
{
    Room,
    Print,
    Glass,
    Character,
    Debris,
    Energy
};

UMaterial *Master(const TCHAR *Name, EParent Kind, FMaps Maps, UTexture2D *Atlas, FMaps Alloy = {}, FMaps Fur = {}, bool ReplacePrint = false)
{
    if (UMaterial *Found = Existing<UMaterial>(Name); Found && !ReplacePrint && (!Refresh || Kind!=EParent::Room))
        return Found;
    UMaterial *Parent = WorkingParent(Name);
    const bool bGlass = Kind == EParent::Glass;
    const bool bPrint = Kind == EParent::Print;
    const bool bEnergy = Kind == EParent::Energy;
    const bool bCharacter = Kind == EParent::Character;
    const bool bInstanced = Kind == EParent::Debris || bEnergy;
    const bool bArchitecture = !bCharacter && !bInstanced;
    Parent->TwoSided = true;
    Parent->BlendMode = bEnergy ? BLEND_Additive : bGlass ? BLEND_Translucent : BLEND_Opaque;
    Parent->SetShadingModel(bEnergy ? MSM_Unlit : MSM_DefaultLit);
    if (bGlass)
    {
        Parent->TranslucencyLightingMode = TLM_SurfacePerPixelLighting;
        Parent->TranslucencyPass = MTP_BeforeDOF;
        Parent->bScreenSpaceReflections = true;
        Parent->bContactShadows = true;
        Parent->RefractionMethod = RM_PixelNormalOffset;
        Parent->RefractionDepthBias = .2f;
    }
    if (bInstanced)
        Parent->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
    if (!bGlass && !bEnergy)
        Parent->SetUsageByFlag(MATUSAGE_Nanite, true);

    FGraph G{Parent};
    const int32 InputX = bCharacter ? -4350 : -2320;
    Expr *Scale = G.Scalar(TEXT("Repeats"), 1, InputX, -340, 32);
    Expr *Coord = G.Product(G.UV(bArchitecture ? 1 : 0, InputX, -540), Scale, InputX + 260, -480);
    Expr *Vertex = bPrint ? nullptr : G.Node<UMaterialExpressionVertexColor>(-1780, -810);
    Expr *Tint = G.Color(TEXT("BaseTint"), FLinearColor::White, -1210, -870);
    Expr *Gain = G.Scalar(TEXT("EmissiveGain"), 0, -1100, 820, 16);
    if (bEnergy)
    {
        auto *Flow = G.Node<UMaterialExpressionPanner>(-1810, -450);
        Flow->SpeedX = .23f;
        Flow->SpeedY = -.47f;
        Flow->Coordinate.Connect(0, Coord);
        Coord = Flow;
    }
    const int32 MapX = bCharacter ? -3620 : -1540;
    Expr *ColorMap = G.Sample(TEXT("Albedo"), bPrint ? Atlas : Maps.Color,
                              bPrint ? G.UV(0, -2070, -820) : Coord, MapX, bCharacter ? -730 : -440);
    Expr *UV2 = bInstanced ? nullptr : G.UV(2, InputX, 255);
    Expr *DetailNormal = bEnergy ? nullptr : G.Sample(TEXT("SurfaceNormal"), Maps.Normal, Coord, MapX, 446);
    Expr *DetailORM = bEnergy ? nullptr : G.Sample(TEXT("OcclusionRoughnessMetallic"), Maps.ORM, Coord, MapX,
                                                 bCharacter ? 825 : -20);
    if (bCharacter)
    {
        // The live deformation preserves these finish masks even as the rig
        // changes pose. Alternate maps have the same UVs as the scute coat.
        Expr *Soft = G.Ramp(G.Mask(UV2, 0, -3420, -220), .58f, .76f, -3190, -220);
        Expr *Hard = G.Ramp(G.Mask(UV2, 1, -3420, 90), .14f, .62f, -3190, 90);
        auto Layer = [&](Expr *Base, const TCHAR *SoftKey, UTexture2D *SoftMap,
                         const TCHAR *HardKey, UTexture2D *HardMap, int32 Y)
        {
            Expr *A = G.Sample(SoftKey, SoftMap, Coord, -3200, Y);
            Expr *B = G.Sample(HardKey, HardMap, Coord, -2910, Y);
            Expr *Fibres = G.Blend(Base, A, Soft, -2610, Y);
            return G.Blend(Fibres, B, Hard, -2410, Y);
        };
        ColorMap = Layer(ColorMap, TEXT("FurColor"), Fur.Color, TEXT("AlloyColor"), Alloy.Color, -730);
        DetailNormal = Layer(DetailNormal, TEXT("FurNormal"), Fur.Normal, TEXT("AlloyNormal"), Alloy.Normal, 400);
        DetailORM = Layer(DetailORM, TEXT("FurORM"), Fur.ORM, TEXT("AlloyORM"), Alloy.ORM, 825);
    }
    // surface.frag samples the encoded print once, then uses separate
    // curves for reflected light and illuminated ink. Retain the normal
    // sRGB path for previously saved color textures until explicit rebake.
    Expr *LitInk = nullptr;
    if (bPrint && !Atlas->SRGB)
    {
        LitInk = G.Product(G.Product(ColorMap,ColorMap,-1240,-1190),Tint,-990,-1190);
        auto* PaperColor=G.Node<UMaterialExpressionPower>(-1120,-500);
        PaperColor->ConstExponent=2.18f;
        PaperColor->Base.Connect(0,ColorMap);
        ColorMap=PaperColor;
    }
    Expr *Color = bPrint ? ColorMap : G.Product(ColorMap, Vertex, -1190, -500);
    if (bInstanced)
        Color = G.Product(Color, G.Instance(0, -1730, -1130), -960, -550);
    Color = G.Product(Color, Tint, -710, -470);
    Expr *Coffee = nullptr;
    Expr *Cork = nullptr;
    if (Kind == EParent::Room)
    {
        Coffee = G.PigmentMask(Vertex, FColor(66, 32, 26), TEXT("CoffeeKey"), -3260, -1490);
        Cork = G.PigmentMask(Vertex, FColor(187, 138, 87), TEXT("CorkKey"), -3260, -1150);
        auto *Position = G.Node<UMaterialExpressionWorldPosition>(-3260, -2000);
        Expr *Vertical = G.Ramp(G.Mask(Position, 2, -3010, -2000), 496.f, 575.f, -2760, -2000);
        Expr *Amber = G.Color(TEXT("CoffeeBase"), FLinearColor(.188f, .038f, .008f), -2450, -2090);
        Expr *Roast = G.Color(TEXT("CoffeeTop"), FLinearColor(.052f, .009f, .0035f), -2450, -1780);
        Expr *Drink = G.Product(G.Blend(Amber, Roast, Vertical, -2100, -1980), ColorMap, -1840, -1760);
        Color = G.Blend(Color, Drink, Coffee, -440, -510);
        // White alpha is untouched. Low alpha marks worn convex edges
        // and handled areas on the selected opaque props.
        auto *Worn=G.Node<UMaterialExpressionOneMinus>(-1420,-2650);
        Worn->Input.Connect(4,Vertex);
        Expr* Patina=G.Product(Worn,G.Scalar(TEXT("EdgeWear"),.33f,-1400,-2470,1),-1100,-2530);
        Expr* Exposed=G.Product(G.Color(TEXT("WearTint"),FLinearColor(.56f,.432f,.281f),-965,-2660),ColorMap,-690,-2540);
        Color=G.Blend(Color,Exposed,Patina,-305,-670);
        // The TV is assembled from individual damageable strips. Evaluate a
        // single continuous emission profile over their shared world plane.
        auto *D=G.Node<UMaterialExpressionDistance>(-2990,-3370);
        D->A.Connect(0,G.Product(Position,G.Color(TEXT("PanelAxes"),FLinearColor(1.f/928.f,0,1.42f/530.f),-3610,-3420),-3320,-3360));
        D->B.Connect(0,G.Color(TEXT("PanelCenter"),FLinearColor(35.f/928.f,0,1024.f*1.42f/530.f),-3350,-3110));
        auto *Fall=G.Node<UMaterialExpressionOneMinus>(-2480,-3350);
        Fall->Input.Connect(0,G.Ramp(D,0.f,1.f,-2770,-3350));
        auto *Shimmer=G.Node<UMaterialExpressionPower>(-2240,-3390);
        Shimmer->Base.Connect(0,Fall);
        Shimmer->ConstExponent=1.6f;
        auto *Glow=G.Node<UMaterialExpressionLinearInterpolate>(-2030,-3380);
        Glow->ConstA=.052f;Glow->ConstB=.702f;Glow->Alpha.Connect(0,Shimmer);
        auto *Panel=G.Node<UMaterialExpressionLinearInterpolate>(-1840,-3300);
        Panel->ConstA=1.f;Panel->B.Connect(0,Glow);
        Panel->Alpha.Connect(0,G.Scalar(TEXT("PanelResponse"),0,-2200,-3080,1));
        Gain=G.Product(Gain,Panel,-1500,-3350);
    }

    if (bInstanced)
        Gain = G.Sum(Gain, G.Instance(4, -1690, 1040), -785, 850);
    if (bCharacter)
    {
        // Alpha=255 is a passive surface. Zero marks an 8x luminous joint.
        auto *Inverse = G.Node<UMaterialExpressionOneMinus>(-1680, 1040);
        Inverse->Input.Connect(4, Vertex);
        Expr *Pulse = G.Product(Inverse, G.Scalar(TEXT("JointGlow"), 8, -1700, 1190, 16), -1390, 1040);
        Gain = G.Sum(Gain, Pulse, -820, 920);
    }
    Expr *Emission =
        bArchitecture && !bPrint ? G.Color(TEXT("EmissionTint"), FLinearColor::White, -795, 630) : Color;
    Emission = G.Product(LitInk ? LitInk : Emission, Gain, -420, 650);
    if (!bGlass)
        G.Output(MP_EmissiveColor, Emission);

    if (bEnergy)
    {
        auto *Edge = G.Node<UMaterialExpressionFresnel>(-1180, 170);
        Edge->Exponent = 1.35f;
        auto *Falloff = G.Node<UMaterialExpressionOneMinus>(-920, 170);
        Falloff->Input.Connect(0, Edge);
        G.Output(MP_Opacity, G.Product(Falloff, G.Scalar(TEXT("Opacity"), .87f, -930, 350, 1), -580, 210));
        G.Finish();
        return Parent;
    }

    G.Output(MP_BaseColor, Color);
    Expr *ORM = DetailORM;
    Expr *Cavity = G.Mask(ORM, 0, -1260, -60);
    Expr *Rough = G.Mask(ORM, 1, -1260, 60);
    Expr *Metal = bArchitecture ? G.Mask(ORM, 2, -1260, 200) : nullptr;
    if (bArchitecture)
    {
        // UV2 carries the exporter's independent visibility field, not a
        // baked colour. Direct illumination and moving shadows are native.
        auto *Lerp = G.Node<UMaterialExpressionLinearInterpolate>(-940, -145);
        Lerp->ConstA = 1.f;
        Lerp->B.Connect(0, G.Mask(UV2, 0, -1940, 270));
        Lerp->Alpha.Connect(0, G.Scalar(TEXT("CavityStrength"), .55f, -1250, -250, 1));
        Cavity = G.Product(Cavity, Lerp, -685, -140);
    }
    else
    {
        Expr *RoughInput = bCharacter ? G.Mask(UV2, 0, -1940, 205) : G.Instance(3, -2220, 220);
        // Keep the joint's authored finish dominant while allowing fine
        // directional variation from the selected material's roughness map.
        if (bCharacter)
        {
            auto *Modulation = G.Node<UMaterialExpressionLinearInterpolate>(-1160, 1410);
            Modulation->ConstA = .5f;
            Modulation->B.Connect(0, Rough);
            Modulation->ConstAlpha = .32f;
            Rough = Modulation;
        }
        Rough = G.Product(Rough, RoughInput, -980, 45);
        Metal = bCharacter ? G.Mask(UV2, 1, -1940, 400) : G.Instance(5, -2220, 438);
    }
    auto *Roughness =
        G.Product(Rough, G.Scalar(TEXT("RoughnessScale"), bArchitecture ? 1.f : 2.f, -950, 182, 3), -645, 35);
    auto *Metallic = G.Sum(Metal, G.Scalar(TEXT("MetallicBias"), 0, -950, 385, 1), -645, 278);
    if (Kind == EParent::Room)
    {
        auto *Wet = G.Blend(Roughness, G.Scalar(TEXT("CoffeeRoughness"), .123f, -1750, -1510, 1),
                            Coffee, -1350, -1490);
        Roughness = G.Blend(Wet, G.Scalar(TEXT("CorkRoughness"), .85f, -1750, -1250, 1), Cork, -1020, -1235);
        auto *Polish=G.Node<UMaterialExpressionOneMinus>(-1210,-2900);
        Polish->Input.Connect(4,Vertex);
        Roughness=G.Blend(Roughness,G.Scalar(TEXT("HandledRoughness"),.34f,-900,-2930,1),Polish,-498,-2900);
        Expr *Flat = G.Color(TEXT("LiquidNormal"), FLinearColor(0.f, 0.f, 1.f), -2600, 880);
        DetailNormal = G.Blend(DetailNormal, Flat, Coffee, -1210, 550);
    }
    G.Output(MP_Roughness, Roughness);
    G.Output(MP_Metallic, Metallic);
    G.Output(MP_Specular, G.Scalar(TEXT("Specular"), bGlass ? .56f : .5f, -415, 428, 1));
    G.Output(MP_AmbientOcclusion, Cavity);
    G.Output(MP_Normal, DetailNormal);
    if (bGlass)
    {
        auto *Edge = G.Node<UMaterialExpressionFresnel>(-2120, 1380);
        Edge->BaseReflectFraction = .042f;
        Edge->ExponentIn.Connect(0, G.Scalar(TEXT("FresnelPower"), 2.16f, -2400, 1380, 6));
        Expr *Centre = G.Scalar(TEXT("TransmissionOpacity"), .275f, -1430, 1060, 1);
        Expr *Rim = G.Scalar(TEXT("EdgeOpacity"), .94f, -1430, 1240, 1);
        Expr *Density = G.Blend(Centre, Rim, Edge, -1000, 1170);
        Expr *Bead = G.Ramp(Rough, .128f, .221f, -1720, 1760);
        Expr *BeadOpacity = G.Product(Bead, G.Scalar(TEXT("BeadOpacity"), .26f, -1330, 1640, 1), -950, 1620);
        G.Output(MP_Opacity, G.Sum(Density, BeadOpacity, -570, 1170));
        G.Output(MP_Refraction, G.Scalar(TEXT("DropRefraction"), 1.047f, -525, 1400, 1.25f));
        // A very soft sky tint at glancing angles supports the native
        // screen-space reflections when the light is outside the frustum.
        auto *Reflection = G.Node<UMaterialExpressionReflectionVectorWS>(-2410, 2060);
        Expr *Sky = G.Ramp(G.Mask(Reflection, 2, -2150, 2060), -.36f, .58f, -1940, 2060);
        Expr *Low = G.Color(TEXT("LowerRim"), FLinearColor(.092f, .132f, .16f), -1650, 1940);
        Expr *High = G.Color(TEXT("UpperRim"), FLinearColor(.49f, .635f, .79f), -1650, 2240);
        Expr *EdgeTint = G.Blend(Low, High, Sky, -1280, 2150);
        Expr *Glint = G.Product(EdgeTint, G.Sum(Edge, BeadOpacity, -945, 1960), -640, 1930);
        G.Output(MP_EmissiveColor, G.Sum(Emission, Glint, -275, 850));
    }
    G.Finish();
    return Parent;
}

void Instance(const FString &Name, UMaterial *MasterMaterial, FMaps Maps, float Tiling,
              FLinearColor Tint = FLinearColor::White, float Glow = 0.f, FLinearColor Light = FLinearColor::White,
              float RoughScale = 1.f, bool bRoom = true)
{
    if (Existing<UMaterialInstanceConstant>(Name))
        return;
    auto *MI = Create<UMaterialInstanceConstant>(Name);
    MI->SetParentEditorOnly(MasterMaterial, false);
    auto Scalar = [&](const TCHAR *Key, float Value)
    { MI->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(FName(Key)), Value); };
    auto Vector = [&](const TCHAR *Key, FLinearColor Value)
    { MI->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(FName(Key)), Value); };
    auto Map = [&](const TCHAR *Key, UTexture2D *Value)
    { MI->SetTextureParameterValueEditorOnly(FMaterialParameterInfo(FName(Key)), Value); };
    Scalar(TEXT("Repeats"), Tiling);
    Scalar(TEXT("EmissiveGain"), Glow);
    Vector(TEXT("BaseTint"), Tint);
    if (bRoom)
    {
        Vector(TEXT("EmissionTint"), Light);
        Scalar(TEXT("RoughnessScale"), RoughScale);
        Map(TEXT("Albedo"), Maps.Color);
        Map(TEXT("SurfaceNormal"), Maps.Normal);
        Map(TEXT("OcclusionRoughnessMetallic"), Maps.ORM);
    }
    else if (Name == TEXT("MI_Room_15"))
        Scalar(TEXT("RoughnessScale"), .36f);
    MI->PostEditChange();
    Save(MI);
}
} // namespace RunnerMaterials
#include "CouchMaterials.inl"

void BuildRunnerPrints()
{
    using namespace RunnerMaterials;
    const FMaps Paper=Bake(TEXT("Paper"),EFinish::Paper,512,ReadRGBA(TEXT("grain.rgba"),1024,1024));
    // UE's uncompressed non-sRGB BGRA8 format preserves every input byte.
    TGuardValue<bool> ScopedRefresh(Refresh,true);
    UTexture2D* Atlas=Texture(TEXT("Textures/T_OriginalPrints"),4096,
        ReadRGBA(TEXT("prints.rgba"),4096,4096),TC_VectorDisplacementmap,true);
    Master(TEXT("M_Print"),EParent::Print,Paper,Atlas,{},{},true);
    UE_LOG(LogTemp,Display,TEXT("Reference ink rebuilt at 4096 square with separate diffuse and emission curves"));
}

void BuildRunnerMaterials(bool bRefresh)
{
    using namespace RunnerMaterials;
    Refresh=bRefresh;
    const TArray<FColor> Grain = ReadRGBA(TEXT("grain.rgba"), 1024, 1024);
    const FString AtlasName = TEXT("Textures/T_OriginalPrints");
    UTexture2D *Atlas = Existing<UTexture2D>(AtlasName);
    if (!Atlas)
        Atlas = Texture(AtlasName, 4096, ReadRGBA(TEXT("prints.rgba"), 4096, 4096), TC_VectorDisplacementmap, true);
    const FMaps Plaster = Bake(TEXT("EggshellPaint"), EFinish::Plaster, 2048, Grain);
    const FMaps Vinyl = Bake(TEXT("Vinyl"), EFinish::Vinyl, 2048, Grain);
    const FMaps Clay = Bake(TEXT("Terracotta"), EFinish::Clay, 2048, Grain);
    const FMaps Oak = Bake(TEXT("Oak"), EFinish::Oak, 2048, Grain);
    const FMaps Weave = Bake(TEXT("WovenLinen"), EFinish::Weave, 1024, Grain);
    const FMaps Steel = Bake(TEXT("BrushedSteel"), EFinish::Steel, 2048, Grain);
    const FMaps Glass = Bake(TEXT("Condensation"), EFinish::Glass, 2048, Grain);
    const FMaps Opal = Bake(TEXT("OpalGlass"), EFinish::Opal, 512, Grain);
    const FMaps Leaf = Bake(TEXT("Leaf"), EFinish::Vein, 2048, Grain);
    const FMaps Felt = Bake(TEXT("Felt"), EFinish::Felt, 2048, Grain);
    const FMaps Lacquer = Bake(TEXT("Lacquer"), EFinish::Lacquer, 1024, Grain);
    const FMaps Paper = Bake(TEXT("Paper"), EFinish::Paper, 512, Grain);
    const FMaps Scale = Bake(TEXT("Scale"), EFinish::Scute, 2048, Grain);
    const FMaps Stone = Bake(TEXT("CutStone"), EFinish::Slab, 2048, Grain);

    UMaterial *Room = Master(TEXT("M_Apartment"), EParent::Room, Plaster, Atlas);
    UMaterial *Window = Master(TEXT("M_Condensation"), EParent::Glass, Glass, Atlas);
    UMaterial *Pane = DryGlass();
    DryGlassInstance(TEXT("MI_Pane"), Pane, false);
    DryGlassInstance(TEXT("MI_DryGlass"), Pane, true);
    UMaterial *Print = Master(TEXT("M_Print"), EParent::Print, Paper, Atlas);
    UMaterial *Skin = Master(TEXT("M_Character"), EParent::Character, Scale, Atlas, Steel, Felt);
    UMaterial *Fragment = Master(TEXT("M_Debris"), EParent::Debris, Stone, Atlas);
    UMaterial *Effect = Master(TEXT("M_Energy"), EParent::Energy, Weave, Atlas);

    const FLinearColor White = FLinearColor::White;
    Instance(TEXT("MI_Room_00"), Room, Plaster, 4.25f);
    // Two 304.8 mm tiles per repeat, with continuous grout in world UVs.
    Instance(TEXT("MI_Room_01"), Room, Vinyl, 1.f / .6096f);
    Instance(TEXT("MI_Room_02"), Room, Clay, 1.f / .6096f);
    Instance(TEXT("MI_Room_03"), Room, Oak, 2.73f);
    Instance(TEXT("MI_Room_04"), Room, Weave, 10.45f);
    Instance(TEXT("MI_Room_05"), Room, Steel, 5.5f, FLinearColor(1.18f, 1.2f, 1.24f));
    Instance(TEXT("MI_Room_06"), Window, Glass, 5.52f, FLinearColor(.78f, 1.f, 1.21f));
    Instance(TEXT("MI_Room_07"), Room, Opal, 6.f, White, 5.9f, FLinearColor(1, .953f, .824f));
    Instance(TEXT("MI_Room_08"), Room, Opal, 6.f, White, 6.8f, FLinearColor(.691f, .901f, 1));
    Instance(TEXT("MI_Room_09"), Room, Opal, 6.f, White, 3.f, FLinearColor(1, .364f, .053f));
    Instance(TEXT("MI_Room_10"), Room, Lacquer, 6.f, FLinearColor(.11f, .13f, .16f), .18f,
             FLinearColor(1, .331f, .103f), .8f);
    Instance(TEXT("MI_Room_11"), Room, Leaf, 12.f);
    Instance(TEXT("MI_Room_12"), Room, Felt, 7.35f);
    Instance(TEXT("MI_Room_13"), Room, Lacquer, 6.f);
    Instance(TEXT("MI_Room_14"), Print, Paper, 16.f, White, 0, White, 1, false);
    Instance(TEXT("MI_Room_15"), Print, Paper, 16.f, White, .54f, White, .36f, false);
    Instance(TEXT("MI_Character"), Skin, Scale, 1.f, White, 0, White, 2, false);
    Instance(TEXT("MI_Debris"), Fragment, Stone, 1, White, 0, White, 2, false);
    Instance(TEXT("MI_FX"), Effect, Weave, 1.7f, White, 0, White, 1, false);
    UE_LOG(LogTemp, Display,
           TEXT("HouseRunner native materials ready: 43 textures, 7 parent graphs and 21 instances."));
}

#include "RunnerPawn.h"
#include "RunnerFragmentAssets.h"
#include "RunnerFracture.h"
#include "ProceduralMeshComponent.h"
#include "RunnerWorld.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY_STATIC(LogRunnerPhysics, Log, All);
thread_local Runner::ICollision* Runner::Collision = nullptr;

namespace
{
constexpr double Units = 1000.;
constexpr int32 MaxFragments = 84;
constexpr int32 PieceCount = 4838;
constexpr float FragmentLifetime = 12.f;

FVector Direction(const Runner::Vec& V) { return FVector(V[0], -V[1], V[2]); }
FVector Location(const Runner::Vec& V) { return Direction(V) * Units; }
FMatrix Orientation(const Runner::Vec& Forward, const Runner::Vec& Up)
{
    // Front-end frames may have no active gameplay camera.
    return FRotationMatrix::MakeFromXZ(Direction(Forward).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector),
        Direction(Up).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector));
}
FVector FromCoordinates(const float* V) { return FVector(V[0], -V[1], V[2]); }
void ToCoordinates(const FVector& V, float* Out)
{
    Out[0] = float(V.X);
    Out[1] = -float(V.Y);
    Out[2] = float(V.Z);
}
FLinearColor LinearTint(const Runner::Vec& RGB)
{
    return FLinearColor(FMath::Square(RGB[0]), FMath::Square(RGB[1]), FMath::Square(RGB[2]), 1.f);
}

// The grip solver seats the full-size body on its support. The UE sweep has
// a small skin for the cooked surface and collision contact tolerance.
float SweepRadius(float Radius) { return float(Radius * Units) * (1.f - .1f / 3.45f); }

struct FSilkSegment
{
    FVector Midpoint;
    FQuat Rotation;
    double Length;
    float Glint;
};

// The three web builders all leave the same irregular six-ring hammock.
// Cache its normalized geometry once, including the reflection into UE.
const TArray<FSilkSegment>& SilkPattern()
{
    static const TArray<FSilkSegment> Pattern = []
    {
        TArray<FSilkSegment> Segments;
        constexpr int32 Spokes = 13;
        auto Point = [](int32 Ring, int32 I)
        {
            I %= Spokes;
            const double A = 2. * UE_DOUBLE_PI * I / Spokes + .078 * FMath::Sin(I * 2.6);
            const double R = (.26 + .318 * Ring) * (1. + .128 * FMath::Sin(5. * A) + .074 * FMath::Cos(7. * A));
            const double Z = .012 + .134 * FMath::Sin(UE_DOUBLE_PI * Ring / 6.) * (.76 + .22 * FMath::Cos(3. * A));
            return FVector(R * FMath::Cos(A), -.8 * R * FMath::Sin(A), Z);
        };
        auto Strand = [&Segments](const FVector& A, const FVector& B)
        {
            const FVector Mid = (A + B) * .5;
            Segments.Add(FSilkSegment{Mid, FRotationMatrix::MakeFromX(B - A).ToQuat(), (B - A).Size(),
                float(.68 + .25 * FMath::Sin(Mid.X * 53. - Mid.Y * 11.))});
        };
        for (int32 I = 0; I < Spokes; ++I)
            for (int32 Ring = 1; Ring <= 6; ++Ring)
            {
                const FVector A = Point(Ring, I);
                Strand(Point(Ring - 1, I), A);
                if ((I * 7 + Ring * 5) % 19 == 0) continue;
                const FVector B = Point(Ring, I + 1);
                const FVector Bend = (A + B) * .467;
                Strand(A, Bend);
                Strand(Bend, B);
            }
        return Segments;
    }();
    return Pattern;
}

struct FImpactBatch
{
    TArray<FTransform> Transforms;
    TArray<float> Parameters;
    void Reset()
    {
        Transforms.Reset();
        Parameters.Reset();
    }
    void Append(const Runner::EffectPart& Part, bool bLuminous)
    {
        const FVector X = Direction(Part.ax), Y = Direction(Part.ay), Z = Direction(Part.az);
        // The standard cube is 100 units wide. These axes are half extents.
        const FVector Half(X.Size(), Y.Size(), Z.Size());
        const FVector Scale = Half * (Units / 50.);
        if (Scale.GetMin() < 1.e-6) return;
        // Needle-thin sparks can be smaller than the engine's default
        // normalization tolerance in metres.
        const FQuat Rotation = FRotationMatrix::MakeFromXZ(X / Half.X, Z / Half.Z).ToQuat();
        Transforms.Emplace(Rotation, Location(Part.center), Scale);
        const FLinearColor Tint = LinearTint(Part.color);
        Parameters.Append({Tint.R, Tint.G, Tint.B, FMath::Clamp(Part.coat, .15f, .85f),
                           bLuminous ? FMath::Min(24.f, Part.coat * 3.f) : 0.f, .03f});
    }
    void AppendWeb(const Runner::SilkWeb& Web, const Runner::WorldFrame& Frame, double PixelSlope)
    {
        const FVector Origin = Location(Web.origin);
        const FVector Eye = Location(Frame.eye), Axis = Direction(Frame.forward);
        const double Unit = Web.length * Units, Radius = Unit * .0021;
        if (Radius <= 0.) return;
        const FLinearColor Tint = Frame.mode == 1 ? FLinearColor(.77f, .62f, .47f)
            : Frame.mode == 2 ? FLinearColor(.93f, .93f, .93f) : FLinearColor(.81f, .90f, .98f);
        for (const auto& Strand : SilkPattern())
        {
            const FVector Center = Origin + Strand.Midpoint * Unit;
            const double Depth = FVector::DotProduct(Center - Eye, Axis);
            if (Depth <= 0.) continue;
            // Preserve subpixel coverage without merging adjacent strands.
            const double Width = FMath::Clamp(Depth * PixelSlope * .57, Radius, Unit * .016);
            const float Gain = Strand.Glint * float(FMath::Sqrt(Radius / Width));
            const FVector Scale(Strand.Length * Unit / 100., Width / 50., Width / 50.);
            Transforms.Emplace(Strand.Rotation, Center, Scale);
            Parameters.Append({Tint.R, Tint.G, Tint.B, .4f, Gain, 0.f});
        }
    }
    void Flush(UInstancedStaticMeshComponent* Mesh)
    {
        const int32 Count = Transforms.Num();
        const int32 Previous = Mesh->GetInstanceCount();
        if (!Count)
        {
            if (Previous) Mesh->ClearInstances();
            return;
        }
        if (Previous == Count)
            Mesh->BatchUpdateInstancesTransforms(0, Transforms, true, false, true);
        else
        {
            Mesh->ClearInstances();
            Mesh->AddInstances(Transforms, false, true, false);
        }
        Mesh->SetCustomData(0, Count - 1, Parameters, true);
    }
};

struct FChaosChip
{
    TWeakObjectPtr<UPrimitiveComponent> Mesh;
    FVector Velocity = FVector::ZeroVector;
    FVector Spin = FVector::ZeroVector;
    float Age = 0.f;
    bool bFrozen = false;
};
}

URunnerMovementComponent::URunnerMovementComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    bAutoUpdateTickRegistration = false;
}

FVector URunnerMovementComponent::GetPenetrationAdjustment(const FHitResult& Hit) const
{
    // A shared edge on a double-sided thin panel can report an initial
    // overlap normal facing through the panel. Never let the generic pawn
    // depenetration logic push us through the floor. Retry the sweep below.
    return FVector::ZeroVector;
}

FVector URunnerMovementComponent::AdvanceSphere(const FVector& From, const FVector& Goal, float Radius, bool& bBlocked)
{
    USphereComponent* Sphere = CastChecked<USphereComponent>(UpdatedComponent.Get());
    const float CollisionRadius = SweepRadius(Radius);
    if (!FMath::IsNearlyEqual(Sphere->GetUnscaledSphereRadius(), CollisionRadius))
        Sphere->SetSphereRadius(CollisionRadius, false);
    // Map travel, resize and Phase Walk exit can relocate the start of a
    // substep. Ordinary travel always goes through SafeMove and Slide.
    if (!Sphere->GetComponentLocation().Equals(From, .00001))
        Sphere->SetWorldLocation(From, false, nullptr, ETeleportType::TeleportPhysics);
    const FVector Delta = Goal - From;
    if (Delta.IsNearlyZero(1.e-6)) return From;
    FHitResult Hit;
    SafeMoveUpdatedComponent(Delta, Sphere->GetComponentQuat(), true, Hit);
    if (Hit.bStartPenetrating)
    {
        auto* Runner = CastChecked<ARunnerPawn>(GetOwner());
        ++Runner->NativeStartOverlapCount;
        if (Runner->NativeStartOverlapCount <= 5 || Runner->NativeStartOverlapCount % 100 == 0)
        {
            UE_LOG(LogRunnerPhysics, Display, TEXT("Initial overlap %s/%s at %s, requested %s, normal %s, depth %.5f, hit %s"),
                *GetNameSafe(Hit.GetActor()), *GetNameSafe(Hit.GetComponent()), *From.ToString(),
                *Delta.ToString(), *Hit.Normal.ToString(), Hit.PenetrationDepth, *Hit.ImpactPoint.ToString());
        }
        // SafeMove enforces MOVECOMP_NeverIgnoreBlockingOverlaps. At a
        // beveled edge already touching the body that also prevents travel
        // *out* of the initial overlap. A normal swept move filters those
        // separating contacts while retaining every approaching blocker.
        MoveUpdatedComponent(Delta, Sphere->GetComponentQuat(), true, &Hit);
        if (Hit.bStartPenetrating)
        {
            // A conservative inner sweep still stops at a real wall. The full
            // contact sphere was already checked against the source planes.
            Sphere->SetSphereRadius(.88f * CollisionRadius, false);
            MoveUpdatedComponent(Delta, Sphere->GetComponentQuat(), true, &Hit);
            Sphere->SetSphereRadius(CollisionRadius, false);
        }
    }
    bBlocked = Hit.bBlockingHit;
    if (Hit.IsValidBlockingHit())
        SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit);
    return Sphere->GetComponentLocation();
}

struct FRunnerPhysics final : Runner::ICollision
{
    explicit FRunnerPhysics(ARunnerPawn& InPawn) : Pawn(InPawn)
    {
        Pieces.SetNum(PieceCount);
        Broken.Init(false, PieceCount);
        PieceIds.Reserve(PieceCount);
        Fragments.Reserve(MaxFragments);
        for (TActorIterator<AActor> It(Pawn.GetWorld()); It; ++It)
        {
            for (const auto& Tag : It->Tags)
            {
                const FString Name = Tag.ToString();
                const bool bPad = Name.StartsWith(TEXT("HRPad_"));
                if (bPad || Name.StartsWith(TEXT("HRSupport_")))
                {
                    // Seat tags identify the anchor of a garment. Resolve
                    // additional support pieces once all actors are known.
                    const FString SupportTag = bPad ? TEXT("HRPiece_") + Name.Mid(6)
                                                    : TEXT("HRGroup_") + Name.Mid(10);
                    Supports.FindOrAdd(FName(*SupportTag)).Props.AddUnique(*It);
                    // A draped set may span both cushions and several layers.
                    continue;
                }
                if (!Name.StartsWith(TEXT("HRPiece_"))) continue;
                const int32 Id = FCString::Atoi(*Name + 8);
                if (Pieces.IsValidIndex(Id) && !Pieces[Id].IsValid())
                {
                    AActor* Piece = *It;
                    Pieces[Id] = Piece;
                    PieceIds.Add(Piece, Id);
                    ++Pawn.RegisteredPieces;
                }
                break;
            }
        }
        LinkSeatSupports();
        UE_LOG(LogRunnerPhysics, Display, TEXT("Registered %d apartment collision pieces, %d secondary chair supports"),
            Pawn.RegisteredPieces, SeatLinks.Num());
    }

    ARunnerPawn& Pawn;
    TMap<AActor*, int32> PieceIds;
    struct FSupport
    {
        TArray<TWeakObjectPtr<AActor>> Props;
        int32 Missing = 0;
    };
    TMap<FName, FSupport> Supports;
    TMap<TWeakObjectPtr<AActor>,int32> MissingSupports;
    TMap<FName, FName> SeatLinks;
    TArray<TWeakObjectPtr<AActor>> Pieces;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> BedClosures;
    TBitArray<> Broken;
    TArray<FChaosChip> Fragments;
    RunnerFracture::FBank FractureBank;
    FImpactBatch Sparks, Flecks;
    uint64 LastRevision = MAX_uint64;
    int32 LastImpact = 0;
    float FlashTime = 0.f;
    FVector LastCenter = FVector::ZeroVector;

    void InstallBedClosures(const std::vector<Runner::BedSection>& Sections) override
    {
        if (!BedClosures.IsEmpty() || Sections.empty()) return;
        for (const auto& Section : Sections)
        {
            auto* Owner = Pieces.IsValidIndex(Section.id) ? Pieces[Section.id].Get() : nullptr;
            if (!Owner || !Owner->ActorHasTag(TEXT("HRGroup_405"))) continue;
            // Owning the query mesh on the existing actor makes SetGone and
            // repair switch the cloth and its closure in the same call.
            auto* Seal = NewObject<UProceduralMeshComponent>(Owner, NAME_None, RF_Transient);
            Seal->SetupAttachment(Owner->GetRootComponent());
            Seal->SetMobility(EComponentMobility::Static);
            Seal->SetVisibility(false);
            Seal->SetHiddenInGame(true);
            Seal->SetCastShadow(false);
            Seal->SetCanEverAffectNavigation(false);
            Seal->SetGenerateOverlapEvents(false);
            Seal->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Seal->SetCollisionObjectType(ECC_WorldStatic);
            Seal->SetCollisionResponseToAllChannels(ECR_Ignore);
            Seal->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
            Seal->SetMaskFilterOnBodyInstance(Runner::BedSection::QueryMask);
            Seal->bUseComplexAsSimpleCollision = true;
            Seal->bUseAsyncCooking = false;
            TArray<FVector> Points;
            TArray<int32> Indices;
            for (const auto& P : Section.vertices)
                Points.Add(Owner->GetActorTransform().InverseTransformPosition(Location(P)));
            Indices.Append(Section.indices.data(), int32(Section.indices.size()));
            Seal->CreateMeshSection(0, Points, Indices, {}, {}, {}, {}, true);
            Seal->RegisterComponent();
            BedClosures.Add(Seal);
        }
        UE_LOG(LogRunnerPhysics, Display, TEXT("Dog bed query surfaces: %d of %d"),
            BedClosures.Num(), int32(Sections.size()));
    }

    // The occupied pads cross several damage sections. Link any flat seat
    // surface immediately below the garment footprint to its main anchor.
    // Testing the surface itself excludes rails, legs and tall back slats.
    void LinkSeatSupports()
    {
        for (const auto& Pair : Supports)
        {
            const FString AnchorTag = Pair.Key.ToString();
            if (!AnchorTag.StartsWith(TEXT("HRPiece_"))) continue;
            const int32 AnchorId = FCString::Atoi(*AnchorTag + 8);
            if (!Pieces.IsValidIndex(AnchorId) || !Pieces[AnchorId].IsValid()) continue;
            const AActor* Anchor = Pieces[AnchorId].Get();
            FName Group;
            for (const FName& Tag : Anchor->Tags)
                if (Tag.ToString().StartsWith(TEXT("HRGroup_"))) { Group=Tag; break; }
            if (Group.IsNone()) continue;
            const double SeatZ = Anchor->GetComponentsBoundingBox(true).Max.Z;
            FBox Footprint(ForceInit);
            for (const auto& Prop : Pair.Value.Props)
                if (Prop.IsValid()) Footprint += Prop->GetComponentsBoundingBox(true);
            if (!Footprint.IsValid) continue;
            Footprint.Min.Z = SeatZ - 1.;
            Footprint.Max.Z = SeatZ + 1.;
            const FCollisionQueryParams Params(SCENE_QUERY_STAT(RunnerSeatSupports), true, &Pawn);
            for (int32 Id=0; Id<Pieces.Num(); ++Id)
            {
                auto* Part = Pieces[Id].Get();
                if (!Part || Part==Anchor || !Part->ActorHasTag(Group)) continue;
                auto* Mesh = Part->FindComponentByClass<UStaticMeshComponent>();
                if (!Mesh) continue;
                const FBox Overlap = Footprint.Overlap(Mesh->Bounds.GetBox());
                if (!Overlap.IsValid || Overlap.GetSize().X < .5 || Overlap.GetSize().Y < .5) continue;
                bool bSupports = false;
                for (double X : {.5,.2,.8})
                {
                    for (double Y : {.5,.2,.8})
                    {
                        const FVector Point(FMath::Lerp(Overlap.Min.X,Overlap.Max.X,X),
                                            FMath::Lerp(Overlap.Min.Y,Overlap.Max.Y,Y),SeatZ);
                        FHitResult Hit;
                        if (Mesh->LineTraceComponent(Hit,Point+FVector(0.,0.,1.),Point-FVector(0.,0.,1.),Params)
                            && Hit.ImpactNormal.Z>.9 && FMath::Abs(Hit.ImpactPoint.Z-SeatZ)<.2)
                        { bSupports = true; break; }
                    }
                    if (bSupports) break;
                }
                if (bSupports) SeatLinks.Add(FName(*FString::Printf(TEXT("HRPiece_%d"),Id)),Pair.Key);
            }
        }
    }

    bool Ray(const float* Origin, const float* UnitDir, float MaxDistance, int& Piece,
             float* Hit, float* Normal, float& Distance) override
    {
        if (!Pawn.RegisteredPieces) return false;
        UWorld* World = Pawn.GetWorld();
        const FVector Start = FromCoordinates(Origin) * Units;
        const FVector Axis = FromCoordinates(UnitDir);
        const FVector End = Start + Axis * (MaxDistance * Units);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(RunnerTargeting), true, &Pawn);
        FCollisionObjectQueryParams Static(ECC_WorldStatic);
        Static.IgnoreMask = Runner::BedSection::QueryMask;
        FHitResult Result;
        ++Pawn.NativeRayCount;
        if (!World->LineTraceSingleByObjectType(Result, Start, End, Static, Params))
        {
            Piece = INDEX_NONE;
            return Pawn.RegisteredPieces == PieceCount;
        }
        const int32* Index = PieceIds.Find(Result.GetActor());
        if (!Index || Broken[*Index]) return false;
        Piece = *Index;
        Distance = float(Result.Distance / Units);
        ToCoordinates(Result.ImpactPoint / Units, Hit);
        FVector Surface = Result.ImpactNormal;
        if (FVector::DotProduct(Surface, Axis) > 0.) Surface = -Surface;
        ToCoordinates(Surface, Normal);
        ++Pawn.NativeHitCount;
        return true;
    }

    bool Move(const float* From, const float* Desired, float Radius, float* Resolved) override
    {
        if (!Pawn.RegisteredPieces || !Pawn.Movement->UpdatedComponent) return false;
        if (!Pawn.Body->IsCollisionEnabled())
            Pawn.Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        ++Pawn.NativeMoveCount;
        bool bBlocked = false;
        const FVector At = Pawn.Movement->AdvanceSphere(FromCoordinates(From) * Units,
                            FromCoordinates(Desired) * Units, Radius, bBlocked);
        if (bBlocked) ++Pawn.NativeBlockCount;
        ToCoordinates(At / Units, Resolved);
        return true;
    }

    float Clearance(const Runner::Vec& From, const Runner::Vec& To, float Radius) override
    {
        if (!Pawn.RegisteredPieces || Radius <= 0.f) return 1.f;
        const FVector Start = Location(From), End = Location(To);
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(RunnerClearance), true, &Pawn);
        const FCollisionObjectQueryParams Static(ECC_WorldStatic);
        const auto Sphere = FCollisionShape::MakeSphere(SweepRadius(Radius));
        UWorld* World = Pawn.GetWorld();
        if (Start.Equals(End,.00001))
            return World->OverlapAnyTestByObjectType(Start,FQuat::Identity,Static,Sphere,Params) ? 0.f : 1.f;
        FHitResult Hit;
        if (!World->SweepSingleByObjectType(Hit, Start, End, FQuat::Identity, Static, Sphere, Params))
            return 1.f;
        return Hit.bStartPenetrating ? 0.f : FMath::Clamp(Hit.Time,0.f,1.f);
    }

    void SetGone(int Id, bool bGone) override
    {
        if (!Pieces.IsValidIndex(Id) || Broken[Id] == bGone) return;
        if (AActor* Piece = Pieces[Id].Get())
        {
            // Switch visibility and collision before another trace runs.
            Piece->SetActorEnableCollision(!bGone);
            Piece->SetActorHiddenInGame(bGone);
            // Match the source wake-up rule when a resting chip loses its
            // support. Do not keep unrelated bodies awake across the room.
            if (bGone && !Fragments.IsEmpty())
            {
                const FBox Lost = Piece->GetComponentsBoundingBox(true).ExpandBy(2.);
                for (auto& Chip : Fragments)
                    if (auto* Body = Chip.Mesh.Get(); Body && !Chip.bFrozen &&
                        !Body->IsAnyRigidBodyAwake() && Body->Bounds.GetBox().Intersect(Lost))
                        Body->WakeAllRigidBodies();
            }
            for (const FName& Tag : Piece->Tags)
            {
                const FName* Anchor = SeatLinks.Find(Tag);
                FSupport* Support = Supports.Find(Anchor ? *Anchor : Tag);
                if (!Support) continue;
                // Do not reveal props on the first piece of a partial repair.
                Support->Missing += bGone ? 1 : -1;
                if (Support->Missing != (bGone ? 1 : 0)) continue;
                for (const TWeakObjectPtr<AActor>& Prop : Support->Props)
                    if (AActor* Actor = Prop.Get())
                    {
                        int32& LostGroups = MissingSupports.FindOrAdd(Prop);
                        LostGroups += bGone ? 1 : -1;
                        Actor->SetActorHiddenInGame(LostGroups > 0);
                    }
            }
            Broken[Id] = bGone;
            Pawn.RemovedPieces += bGone ? 1 : -1;
        }
    }

    void DropFragment(int32 Index)
    {
        if (auto* Mesh = Fragments[Index].Mesh.Get()) Mesh->DestroyComponent();
        Fragments.RemoveAt(Index, 1, EAllowShrinking::No);
    }

    void ResetFragments() override
    {
        ++Pawn.ResetCount;
        while (!Fragments.IsEmpty()) DropFragment(Fragments.Num() - 1);
        Pawn.Flash->SetVisibility(false);
        FlashTime = 0.f;
        Pawn.Chips->ClearInstances();
        Pawn.Streaks->ClearInstances();
    }

    bool Fracture(int Id, const Runner::Vec& Impact, float Radius,
                  const Runner::FractureImpulse* Impulses, int Count) override
    {
        if (!Pieces.IsValidIndex(Id) || !Broken[Id] || !Pieces[Id].IsValid() ||
            !Pawn.GetWorld()->GetPhysicsScene() || Count <= 0) return false;
        auto* Source = Pieces[Id]->FindComponentByClass<UStaticMeshComponent>();
        const FVector Point = Location(Impact);
        TArray<RunnerFracture::FBody> Cut;
        if (!Source || !FractureBank.Break(*Source, Pawn, Id, Count, Point, Cut))
        {
            if (++Pawn.FractureFallbacks <= 10)
                UE_LOG(LogRunnerPhysics, Display, TEXT("Piece %d using fallback fracture hulls"), Id);
            return false;
        }
        int Exterior = 0, Caps = 0;
        double Area = 0.;
        for (int I=0; I<Cut.Num(); ++I)
        {
            if (Fragments.Num() == MaxFragments) DropFragment(0);
            const auto& Body = Cut[I];
            UProceduralMeshComponent* Mesh = Body.Mesh;
            const FVector Delta = Mesh->GetComponentLocation()-Point;
            const double Falloff = FMath::Min(1., Radius*Units / FMath::Max(1., Delta.Size()));
            const FVector Outward = Delta.GetSafeNormal() * (Falloff*.32);
            const FVector Launch = Direction(Impulses[I].velocity)*.81 + Outward;
            Mesh->SetPhysicsLinearVelocity(Launch * (Units * Body.ImpulseScale));
            // Reflect axial, rather than polar, angular velocity. Wider
            // sections rotate more slowly for the same edge speed.
            const double SpinScale = FMath::Min(1., 58. / FMath::Max(1., Mesh->Bounds.SphereRadius));
            Mesh->SetPhysicsAngularVelocityInRadians(-Direction(Impulses[I].spin) *
                (Impulses[I].speed * SpinScale * Body.ImpulseScale));
            Fragments.AddDefaulted_GetRef().Mesh = Mesh;
            ++Pawn.SpawnedFragments;
            ++Pawn.CutFragments;
            Exterior += Body.Exterior;
            Caps += Body.Cuts;
            Area += Body.ExteriorArea;
        }
        if (Pawn.CutFragments <= 100)
            UE_LOG(LogRunnerPhysics, Display,
                TEXT("Fracture piece %d finish %02d, %d bodies, %d exterior triangles, %d cut triangles, exterior area %.6f%%"),
                Id, Cut[0].Finish, Cut.Num(), Exterior, Caps, 100.*Area/Cut[0].SourceArea);
        return true;
    }

    bool Fragment(const Runner::Vec& Center, const Runner::Vec& Half, const Runner::Vec& Color,
                  const Runner::Vec& Velocity, const Runner::Vec& Spin, float Speed) override
    {
        if (Pawn.Shards.IsEmpty() || !Pawn.RegisteredPieces || !Pawn.GetWorld()->GetPhysicsScene()) return false;
        if (Fragments.Num() == MaxFragments) DropFragment(0);
        UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(&Pawn, NAME_None, RF_Transient);
        Mesh->SetMobility(EComponentMobility::Movable);
        // A coprime stride cycles through all hulls before repeating. Keep
        // this independent of the gameplay RNG and the attack simulation.
        const uint32 Choice = uint32(Pawn.SpawnedFragments) * 5u + 3u;
        Mesh->SetStaticMesh(Pawn.Shards[Choice % Pawn.Shards.Num()]);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Mesh->SetCollisionObjectType(ECC_PhysicsBody);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
        Mesh->SetLinearDamping(.34f);
        Mesh->SetAngularDamping(.65f);
        const FVector Scale = FVector(Half[0], Half[1], Half[2]) * (Units / 50.);
        // Half-turns preserve the axis-aligned source section's dimensions.
        const FQuat Pose = FQuat(FVector::ForwardVector, Spin[0] < 0.f ? UE_DOUBLE_PI : 0.) *
            FQuat(FVector::UpVector, Spin[2] < 0.f ? UE_DOUBLE_PI : 0.);
        Mesh->SetWorldTransform(FTransform(Pose, Location(Center), Scale));
        if (Pawn.DebrisMaterial)
        {
            if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, Pawn.DebrisMaterial))
            {
                Material->SetVectorParameterValue(TEXT("BaseTint"), LinearTint(Color));
                Material->SetScalarParameterValue(TEXT("Repeats"), float(FMath::Clamp(Scale.GetMax() * 2.8, .3, 3.)));
            }
        }
        Mesh->RegisterComponent();
        Mesh->SetUseCCD(true);
        Mesh->SetSimulatePhysics(true);
        if (!Mesh->IsSimulatingPhysics())
        {
            Mesh->DestroyComponent();
            return false;
        }
        Mesh->SetPhysicsLinearVelocity(Direction(Velocity) * Units);
        // Angular velocity is an axial vector under the Y reflection.
        Mesh->SetPhysicsAngularVelocityInRadians(-Direction(Spin) * Speed);
        Fragments.AddDefaulted_GetRef().Mesh = Mesh;
        ++Pawn.SpawnedFragments;
        return true;
    }

    void TickFragments(bool bPlaying, float Seconds)
    {
        for (int32 I = Fragments.Num() - 1; I >= 0; --I)
        {
            FChaosChip& Chip = Fragments[I];
            UPrimitiveComponent* Mesh = Chip.Mesh.Get();
            if (bPlaying) Chip.Age += Seconds;
            if (!Mesh || Chip.Age >= FragmentLifetime)
            {
                DropFragment(I);
                continue;
            }
            if (!bPlaying && !Chip.bFrozen)
            {
                Chip.Velocity = Mesh->GetPhysicsLinearVelocity();
                Chip.Spin = Mesh->GetPhysicsAngularVelocityInRadians();
                Mesh->SetSimulatePhysics(false);
                Chip.bFrozen = true;
            }
            else if (bPlaying)
            {
                if (Chip.bFrozen)
                {
                    Mesh->SetSimulatePhysics(true);
                    Mesh->SetPhysicsLinearVelocity(Chip.Velocity);
                    Mesh->SetPhysicsAngularVelocityInRadians(Chip.Spin);
                    Chip.bFrozen = false;
                }
                // The player is a few millimetres tall in simulation units.
                // Match the 5.8 m/s² chip acceleration at the enlarged UE scale.
                if (Mesh->IsAnyRigidBodyAwake())
                    Mesh->AddForce(FVector(0., 0., -5.8 * Units - Pawn.GetWorld()->GetGravityZ()), NAME_None, true);
            }
        }
    }

    void RenderImpacts(const Runner::WorldFrame& Frame, float Seconds)
    {
        Sparks.Reset();
        Flecks.Reset();
        if (Frame.visible)
        {
            for (const auto& Part : Frame.effects)
            {
                const bool bLuminous = Part.coat > 1.f;
                (bLuminous ? Sparks : Flecks).Append(Part, bLuminous);
            }
            if (!Frame.webs.empty())
            {
                UGameViewportClient* Client = Pawn.GetWorld()->GetGameViewport();
                int32 Height = Client && Client->Viewport ? Client->Viewport->GetSizeXY().Y : 720;
                const double PixelSlope = 2. / (FMath::Max(Height, 1) * Pawn.Focal);
                for (const auto& Web : Frame.webs) Sparks.AppendWeb(Web, Frame, PixelSlope);
            }
        }
        Sparks.Flush(Pawn.Streaks);
        Flecks.Flush(Pawn.Chips);
        if (Frame.impactCount != LastImpact && Frame.impactRadius > 0.f)
        {
            FlashTime = .15f;
            Pawn.Flash->SetWorldLocation(Location(Frame.impact) + FVector(0., 0., 1.));
            Pawn.Flash->SetAttenuationRadius(FMath::Clamp(Frame.impactRadius * 1350.f, 25.f, 250.f));
            const FLinearColor Tint = Frame.effects.empty()
                ? FLinearColor(.21f, .94f, 1.f) : LinearTint(Frame.effects.back().color);
            Pawn.Flash->SetLightColor(Tint);
        }
        LastImpact = Frame.impactCount;
        Pawn.Flash->SetVisibility(Frame.visible && FlashTime > 0.f);
        if (FlashTime > 0.f)
        {
            Pawn.Flash->SetIntensity(8.f * FMath::Square(FlashTime / .15f));
            if (Frame.playing) FlashTime = FMath::Max(0.f, FlashTime - Seconds);
        }
    }
};

ARunnerPawn::ARunnerPawn()
{
    PrimaryActorTick.bCanEverTick = false;
    SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    bUseControllerRotationYaw = false;
    Body = CreateDefaultSubobject<USphereComponent>(TEXT("RunnerBody"));
    SetRootComponent(Body);
    Body->InitSphereRadius(SweepRadius(.00345f));
    Body->SetCollisionObjectType(ECC_Pawn);
    Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Body->SetCollisionResponseToAllChannels(ECR_Ignore);
    Body->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCanEverAffectNavigation(false);
    Body->bTraceComplexOnMove = true;

    Movement = CreateDefaultSubobject<URunnerMovementComponent>(TEXT("RunnerMovement"));
    Movement->SetUpdatedComponent(Body);
    Streaks = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("WeaponStreaks"));
    Chips = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ImpactChips"));
    for (auto* Instances : {Streaks.Get(), Chips.Get()})
    {
        Instances->SetupAttachment(Body);
        Instances->SetAbsolute(true, true, true);
        Instances->SetMobility(EComponentMobility::Movable);
        Instances->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Instances->SetGenerateOverlapEvents(false);
        Instances->SetCanEverAffectNavigation(false);
        Instances->SetCastShadow(false);
        Instances->SetNumCustomDataFloats(6);
    }
    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("ImpactLight"));
    Flash->SetupAttachment(Body);
    Flash->SetAbsolute(true, true, true);
    Flash->SetMobility(EComponentMobility::Movable);
    Flash->SetCastShadows(false);
    Flash->SetVisibility(false);
}

UPawnMovementComponent* ARunnerPawn::GetMovementComponent() const
{
    return Movement.Get();
}

int32 ARunnerPawn::LiveFragments() const
{
    return Scene ? Scene->Fragments.Num() : 0;
}

void ARunnerPawn::BeginPlay()
{
    Super::BeginPlay();
    if (FParse::Param(FCommandLine::Get(), TEXT("RunnerChecks"))) return;
    Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    for (int32 I = 0; I < RunnerFragments::Count; ++I)
    {
        if (auto* Shard = LoadObject<UStaticMesh>(nullptr, *RunnerFragments::Object(I)))
            Shards.Add(Shard);
    }
    UE_LOG(LogRunnerPhysics, Display, TEXT("Loaded %d fracture mesh variants"), Shards.Num());
    DebrisMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HouseRunner/Materials/MI_Debris.MI_Debris"));
    EffectMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/HouseRunner/Materials/MI_FX.MI_FX"));
    Streaks->SetStaticMesh(Cube);
    if (!Shards.IsEmpty()) Chips->SetStaticMesh(Shards[0]);
    if (EffectMaterial) Streaks->SetMaterial(0, EffectMaterial);
    if (DebrisMaterial) Chips->SetMaterial(0, DebrisMaterial);
    Flash->SetIntensityUnits(ELightUnits::Candelas);
    Scene = MakeShared<FRunnerPhysics>(*this);
    if (RegisteredPieces) Runner::Collision = Scene.Get();
}

void ARunnerPawn::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Runner::Collision == Scene.Get()) Runner::Collision = nullptr;
    if (Scene)
    {
        for (auto& Seal : Scene->BedClosures)
            if (Seal.IsValid()) Seal->DestroyComponent();
        Scene->ResetFragments();
        Scene.Reset();
    }
    Super::EndPlay(Reason);
}

void ARunnerPawn::Sync(const Runner::WorldFrame& Frame, float DeltaSeconds)
{
    if (!Scene) return;
    if (RegisteredPieces) Runner::Collision = Scene.Get();
    const FVector Center = Location(Frame.center);
    const ECollisionEnabled::Type Mode = Frame.phasing ? ECollisionEnabled::NoCollision :
                                                         ECollisionEnabled::QueryAndPhysics;
    if (Body->GetCollisionEnabled() != Mode) Body->SetCollisionEnabled(Mode);
    if (!FMath::IsNearlyEqual(Body->GetUnscaledSphereRadius(), SweepRadius(Frame.radius)))
        Body->SetSphereRadius(SweepRadius(Frame.radius), false);
    const FQuat Facing = Orientation(Frame.facing, Frame.bodyUp).ToQuat();
    SetActorLocationAndRotation(Center, Facing, false, nullptr, ETeleportType::TeleportPhysics);
    const FVector Travel = Center - Scene->LastCenter;
    Movement->Velocity = Frame.playing && DeltaSeconds > 0.f && Travel.SizeSquared() < 200. * 200.
        ? Travel / DeltaSeconds : FVector::ZeroVector;
    Movement->UpdateComponentVelocity();
    Scene->LastCenter = Center;
    ViewPosition = Location(Frame.eye);
    ViewRotation = Orientation(Frame.forward, Frame.up).Rotator();
    Focal = Frame.mode == 2 ? 1.353f : 1.73205f;
    bViewReady = true;
    // A frame snapshot also restores consistency when entering an already
    // running session, or after an input event that arrived before BeginPlay.
    if (Frame.revision != Scene->LastRevision)
    {
        for (size_t I = 0; I < Frame.gone.size(); ++I)
            Scene->SetGone(int32(I), Frame.gone[I] != 0);
        Scene->LastRevision = Frame.revision;
    }
    Scene->TickFragments(Frame.playing, DeltaSeconds);
    Scene->RenderImpacts(Frame, DeltaSeconds);
}

void ARunnerPawn::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    if (!bViewReady)
    {
        Super::CalcCamera(DeltaTime, OutResult);
        return;
    }
    float Aspect = 16.f / 9.f;
    if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
    {
        if (Viewport->Viewport)
        {
            const FIntPoint Size = Viewport->Viewport->GetSizeXY();
            if (Size.X > 0 && Size.Y > 0) Aspect = float(Size.X) / float(Size.Y);
        }
    }
    OutResult.Location = ViewPosition;
    OutResult.Rotation = ViewRotation;
    OutResult.AspectRatio = Aspect;
    OutResult.bConstrainAspectRatio = false;
    OutResult.AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
    OutResult.ProjectionMode = ECameraProjectionMode::Perspective;
    OutResult.PerspectiveNearClipPlane = .65f;
    // Convert the source lens to horizontal FOV. Narrow viewports widen the
    // vertical angle instead of cutting off the hero and the near environment.
    OutResult.FOV = 2.f * FMath::RadiansToDegrees(FMath::Atan(FMath::Max(Aspect, 1.24f) / Focal));
    OutResult.DesiredFOV = OutResult.FOV;
}


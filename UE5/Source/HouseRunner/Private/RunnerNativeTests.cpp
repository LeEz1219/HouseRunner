#include "CoreMinimal.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "HouseRunnerGame.h"
#include "RunnerPawn.h"
#include "RunnerWorld.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "ProceduralMeshComponent.h"
#include "RunnerFragmentAssets.h"
#include "RunnerFracture.h"
#include "Tests/AutomationCommon.h"
#include "Tests/AutomationEditorCommon.h"
#include "UnrealClient.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRunnerNativeGameplayTest, "HouseRunner.Editor.NativeGameplay",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

namespace
{
struct FChipSample
{
    TWeakObjectPtr<UPrimitiveComponent> Component;
    FVector AtSpawn;
};

// Accelerate the deterministic 120 Hz gameplay steps, but return to the PIE
// loop between the blast, pause and repair to observe actual Chaos simulation.
struct FNativeRoute
{
    explicit FNativeRoute(FAutomationTestBase& InTest) : Test(InTest) {}
    FAutomationTestBase& Test;
    TArray<FChipSample> Chips;
    TWeakObjectPtr<AActor> Slab;
    FVector Anchor = FVector::ZeroVector;
    int32 Phase = 0;
    double Deadline = 0.;
    double NextWorldTime = 0.;
    uint64 InputTime = FPlatformTime::Cycles64();

    void Key(AHouseRunnerController& PC, FKey Button, bool bDown)
    {
        auto Event = FInputKeyEventArgs::CreateSimulated(Button, bDown ? IE_Pressed : IE_Released, bDown ? 1 : 0);
        // Double tap timing must be independent of first-use shader compilation.
        InputTime += uint64(.016 / FPlatformTime::GetSecondsPerCycle64());
        Event.EventTimestamp = InputTime;
        PC.InputKey(Event);
    }

    void Tap(AHouseRunnerController& PC, FKey Button)
    {
        Key(PC, Button, true);
        Key(PC, Button, false);
    }

    static void Step(AHouseRunnerController& PC, ARunnerPawn& Pawn, int32 Ticks = 0)
    {
        auto& Session = *PC.Session;
        for (int32 I = 0; I < Ticks; ++I) Session.advance(1.f / 120.f);
        int32 W = 0, H = 0;
        PC.GetViewportSize(W, H);
        Session.prepare(W > 0 ? W : 1280, H > 0 ? H : 720);
        Pawn.Sync(Session.world(), Ticks / 120.f);
    }

    static AActor* Probe(ARunnerPawn& Pawn, FVector Origin, double Z, FHitResult* Result = nullptr)
    {
        FCollisionQueryParams Params(SCENE_QUERY_STAT(RunnerTestProbe), true, &Pawn);
        FHitResult Hit;
        Pawn.GetWorld()->LineTraceSingleByObjectType(Hit, Origin, Origin + FVector(0., 0., Z),
            FCollisionObjectQueryParams(ECC_WorldStatic), Params);
        if (Result) *Result = Hit;
        return Hit.GetActor();
    }

    void CheckClothing(ARunnerPawn& Pawn, const TCHAR* Stage)
    {
        // Preserve the old piece IDs for the damage ledger. Neither a fresh
        // session nor a repair should restore the retired clothing blockers.
        TSet<int32> ChairPieces, ScarfPieces, OldFrames, Decorations, OldSofa;
        TArray<AActor*> Centre, Chaise, Garnet, Pearl;
        TMap<int32,AActor*> Clothing;
        TMap<FName, int32> Pads;
        for (TActorIterator<AStaticMeshActor> It(Pawn.GetWorld()); It; ++It)
        {
            for (const FName Tag : It->Tags)
            {
                const FString Name = Tag.ToString();
                const bool bPad = Name.StartsWith(TEXT("HRPad_"));
                const bool bLounge = Name.StartsWith(TEXT("HRLounge_"));
                const bool bSet = Name.StartsWith(TEXT("HRSet_"));
                if (!bPad && !bLounge && !bSet && !Name.StartsWith(TEXT("HRPiece_"))) continue;
                if (bSet)
                {
                    const int32 Id = FCString::Atoi(*Name + 6);
                    Test.TestTrue(TEXT("Valid set ID"), Id >= 1400 && Id < 1410);
                    (Id < 1405 ? Garnet : Pearl).Add(*It);
                }
                else if (bLounge)
                {
                    Decorations.Add(FCString::Atoi(*Name + 9));
                    if (It->ActorHasTag(TEXT("HRSupport_55"))) Centre.Add(*It);
                    if (It->ActorHasTag(TEXT("HRSupport_61"))) Chaise.Add(*It);
                }
                else if (bPad)
                {
                    ++Pads.FindOrAdd(Tag);
                    Clothing.Add(FCString::Atoi(*Name+6),*It);
                }
                else
                {
                    const int32 Id = FCString::Atoi(*Name + 8);
                    if (Id >= 2352 && Id <= 2394) ChairPieces.Add(Id);
                    else if (Id >= 1085 && Id <= 1127) OldSofa.Add(Id);
                    else if (Id >= 1148 && Id <= 1151) ScarfPieces.Add(Id);
                    else if ((Id >= 1152 && Id <= 1169) || Id == 1747 || (Id >= 1942 && Id <= 1944) ||
                             (Id >= 1725 && Id <= 1732) || Id == 1745 || Id == 1746 ||
                             (Id >= 2133 && Id <= 2144) || (Id >= 4044 && Id <= 4098)) OldFrames.Add(Id);
                    else continue;
                }
                const UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
                Test.TestTrue(FString::Printf(TEXT("%s %s has no collision or navigation"), Stage, *Name),
                    Mesh && Mesh->GetCollisionEnabled() == ECollisionEnabled::NoCollision &&
                    !Mesh->CanEverAffectNavigation());
                if (bPad || bLounge || bSet)
                    Test.TestTrue(FString::Printf(TEXT("%s %s has a visible mesh"), Stage, *Name),
                        Mesh && Mesh->GetStaticMesh() && Mesh->IsVisible() && !Mesh->bHiddenInGame && !It->IsHidden());
                else
                    Test.TestTrue(FString::Printf(TEXT("%s %s remains retired"), Stage, *Name),
                        It->IsHidden() && !It->GetActorEnableCollision());
            }
        }
        Test.TestEqual(TEXT("All old sectional garments retained and disabled"),OldSofa.Num(),43);
        Test.TestEqual(TEXT("Complete garnet set"),Garnet.Num(),5);
        Test.TestEqual(TEXT("Complete pearl set"),Pearl.Num(),5);
        Test.TestEqual(TEXT("All retired chair garment pieces retained"), ChairPieces.Num(), 43);
        Test.TestEqual(TEXT("All retired scarf pieces retained"), ScarfPieces.Num(), 4);
        Test.TestEqual(TEXT("All original wall art parts retained"), OldFrames.Num(), 99);
        Test.TestEqual(TEXT("Six sofa props and 25 paper posters"), Decorations.Num(), 31);
        Test.TestEqual(TEXT("Four centre cushion props"), Centre.Num(), 4);
        Test.TestEqual(TEXT("Two chaise props"), Chaise.Num(), 2);
        if (Runner::Collision)
        {
            auto CheckSupport = [&](int32 First, const TArray<AActor*>& Props, const TArray<AActor*>& Other)
            {
                Runner::Collision->SetGone(First, true);
                Runner::Collision->SetGone(First + 1, true);
                Runner::Collision->SetGone(First, false);
                for (auto* Prop : Props) Test.TestTrue(TEXT("Partial cushion repair keeps props hidden"), Prop->IsHidden());
                for (auto* Prop : Other) Test.TestFalse(TEXT("Other cushion unaffected"), Prop->IsHidden());
                Runner::Collision->SetGone(First + 1, false);
                for (auto* Prop : Props) Test.TestFalse(TEXT("Complete cushion repair restores props"), Prop->IsHidden());
            };
            CheckSupport(995, Garnet, Pearl);
            CheckSupport(1130, Pearl, Garnet);
            Runner::Collision->SetGone(4153,true);
            Runner::Collision->SetGone(1055,true);
            Runner::Collision->SetGone(4153,false);
            for (auto* Prop : Pearl) Test.TestTrue(TEXT("Pearl still missing chaise"),Prop->IsHidden());
            Runner::Collision->SetGone(1055,false);
            for (auto* Prop : Pearl) Test.TestFalse(TEXT("Restored complete Pearl stack"),Prop->IsHidden());
            CheckSupport(925, Centre, Chaise);
            CheckSupport(1055, Chaise, Centre);
            if (Clothing.Contains(2290) && Clothing.Contains(2317))
            {
                // Removing and restoring the central piece alone must never
                // expose a garment while another part beneath it is gone.
                for (int32 Main : {2290,2317})
                {
                    AActor* Prop = Clothing.FindRef(Main);
                    AActor* Other = Clothing.FindRef(Main==2290 ? 2317 : 2290);
                    Runner::Collision->SetGone(Main-1,true);
                    Test.TestTrue(TEXT("An opening below the garment hides it"),Prop->IsHidden() && !Other->IsHidden());
                    Runner::Collision->SetGone(Main,true);
                    Runner::Collision->SetGone(Main,false);
                    Test.TestTrue(TEXT("Partial chair repair keeps accessory hidden"),Prop->IsHidden());
                    Runner::Collision->SetGone(Main-1,false);
                    Test.TestTrue(TEXT("Complete chair repair restores accessories"),!Prop->IsHidden() && !Other->IsHidden());
                }
            }
        }
        else Test.AddError(TEXT("No live apartment collision interface"));
        const AActor* BraSeat = Probe(Pawn, FVector(-200., 650., 660.), -300.);
        const AActor* BriefsSeat = Probe(Pawn, FVector(-1100., 142., 660.), -300.);
        Test.TestTrue(TEXT("Trace through bra reaches cushion"), BraSeat && BraSeat->ActorHasTag(TEXT("HRGroup_55")));
        Test.TestTrue(TEXT("Trace through briefs reaches chaise"), BriefsSeat && BriefsSeat->ActorHasTag(TEXT("HRGroup_61")));
        Test.TestEqual(TEXT("Two decorated dining chairs"), Pads.Num(), 2);
        auto CheckSeat = [&](int32 Id, FVector Origin)
        {
            const FName Pad(*FString::Printf(TEXT("HRPad_%d"), Id));
            const FName Seat(*FString::Printf(TEXT("HRPiece_%d"), Id));
            Test.TestEqual(FString::Printf(TEXT("One garment on %s"), *Seat.ToString()), Pads.FindRef(Pad), 1);
            FHitResult Hit;
            const AActor* Support = Probe(Pawn, Origin, -300., &Hit);
            Test.TestTrue(FString::Printf(TEXT("%s trace reaches the original %s cushion"), Stage, *Seat.ToString()),
                Support && Support->ActorHasTag(Seat) && FMath::IsNearlyEqual(Hit.ImpactPoint.Z, 455.5, .1));
            Test.AddInfo(FString::Printf(TEXT("%s chair %d hit %s at Z %.2f, %d retired pieces, %d pads"),
                Stage, Id, *GetNameSafe(Support), Hit.ImpactPoint.Z, ChairPieces.Num(), Pads.Num()));
        };
        CheckSeat(2290, FVector(2330., -172.48, 680.));
        CheckSeat(2317, FVector(1737.52, 750., 680.));

        const auto* Plain = Probe(Pawn, FVector(560.,820.,840.),-650.);
        const auto* Folded = Probe(Pawn, FVector(-855.,540.,900.),-600.);
        Test.TestTrue(TEXT("Garnet trace reaches seat"),Plain && Plain->ActorHasTag(TEXT("HRGroup_58")));
        Test.TestTrue(TEXT("Pearl trace reaches blue layer"),Folded && Folded->ActorHasTag(TEXT("HRGroup_68")));
        Test.AddInfo(FString::Printf(TEXT("%s couch sets %d + %d, %d old pieces, supports %s and %s"),Stage,
                      Garnet.Num(),Pearl.Num(),OldSofa.Num(),*GetNameSafe(Plain),*GetNameSafe(Folded)));
        // Trace through the former scarf to the crown of the back cushion.
        FHitResult CushionHit;
        const AActor* Cushion = Probe(Pawn, FVector(-280., 1155., 1070.), -400., &CushionHit);
        Test.TestTrue(FString::Printf(TEXT("%s scarf trace reaches the original couch cushion"), Stage),
            Cushion && Cushion->ActorHasTag(TEXT("HRGroup_56")) &&
            FMath::IsNearlyEqual(CushionHit.ImpactPoint.Z, 841., 3.));
        Test.AddInfo(FString::Printf(TEXT("%s scarf trace hit %s at Z %.2f, %d retired scarf pieces"),
            Stage, *GetNameSafe(Cushion), CushionHit.ImpactPoint.Z, ScarfPieces.Num()));
    }

    void LogSweep(ARunnerPawn& Pawn, const FVector& Direction)
    {
        const auto* Body = CastChecked<USphereComponent>(Pawn.GetRootComponent());
        FCollisionQueryParams Params(SCENE_QUERY_STAT(RunnerTestSweep), true, &Pawn);
        Params.bFindInitialOverlaps = true;
        TArray<FHitResult> Hits;
        const FVector Start = Pawn.GetActorLocation();
        Pawn.GetWorld()->SweepMultiByObjectType(Hits, Start, Start + Direction, FQuat::Identity,
            FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(Body->GetScaledSphereRadius()), Params);
        for (const auto& Hit : Hits)
        {
            const auto* Component = Cast<UStaticMeshComponent>(Hit.GetComponent());
            Test.AddInfo(FString::Printf(TEXT("Climb sweep %s, actor %s, mesh %s at %s, normal %s distance %.3f depth %.3f"),
                *Direction.ToString(), *GetNameSafe(Hit.GetActor()),
                *GetNameSafe(Component ? Component->GetStaticMesh() : nullptr), *Hit.ImpactPoint.ToString(),
                *Hit.Normal.ToString(), Hit.Distance, Hit.PenetrationDepth));
        }
    }

    void CheckMaterialBreaks(ARunnerPawn& Pawn)
    {
        if (!Runner::Collision) return;
        double LeftArea=0.,RightArea=0.;
        Test.TestTrue(TEXT("Cut preserves cavity, inner island, separate patch and opposite normals"),
            RunnerFracture::ValidateCapGeometry(LeftArea,RightArea));
        Test.AddInfo(FString::Printf(TEXT("Hollow cut areas %.6f and %.6f, expected 349 on each side"),
            LeftArea,RightArea));
        // Use the same simulation bridge as the damage ledger, without
        // expending any weapon casts or touching the gameplay RNG.
        const Runner::FractureImpulse Impulses[3] = {
            {{.12f,.03f,.2f},{.7f,0,.7f},2.f}, {{-.1f,0,.23f},{1,0,0},3.f},
            {{.01f,-.1f,.18f},{0,1,0},4.f}};
        TSet<int32> Densities;
        for (int32 Id : {2290,1055,3701,2250,3693,4734,2741})
        {
            const FName Tag(*FString::Printf(TEXT("HRPiece_%d"),Id));
            UStaticMeshComponent* Source = nullptr;
            for (TActorIterator<AStaticMeshActor> It(Pawn.GetWorld()); It; ++It)
                if (It->ActorHasTag(Tag)) { Source = It->GetStaticMeshComponent(); break; }
            if (!Test.TestNotNull(TEXT("Material test source"),Source)) continue;
            const FVector Point = Source->Bounds.Origin*.001;
            const bool bVessel=Id==3701 || Id==3693 || Id==4734 || Id==2741;
            const FVector Inward=FVector::UpVector*(Id==3701?1.:-1.);
            const FVector Mouth=Source->Bounds.Origin-Inward*Source->Bounds.BoxExtent.Z;
            // Trace through the entire vessel, before disabling its complex
            // surface. Compare five first-hit depths with the assembled
            // fragment hulls in the same frame, including the inverted stem.
            constexpr int32 DepthCount=5;
            FVector Starts[DepthCount],Ends[DepthCount];
            double Intact[DepthCount]{},Broken[DepthCount]{};
            if(bVessel)
            {
                for(int32 J=0;J<DepthCount;++J)
                {
                    const double Angle=.33+J*UE_DOUBLE_HALF_PI;
                    const auto Offset=FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*(J?6.5:0.);
                    Starts[J]=Mouth-Inward*4.+Offset;
                    Ends[J]=Mouth+Inward*(2.*Source->Bounds.BoxExtent.Z+4.)+Offset;
                    FHitResult Hit;
                    const auto* Whole=Source->GetBodyInstance();
                    Intact[J]=Whole && Whole->LineTrace(Hit,Starts[J],Ends[J],true) ? Hit.Distance-4. : -1.;
                    Broken[J]=MAX_dbl;
                }
            }
            Runner::Collision->SetGone(Id,true);
            Test.TestTrue(TEXT("Source surface available for material test"),Runner::Collision->Fracture(
                Id,{float(Point.X),float(-Point.Y),float(Point.Z)},.13f,Impulses,3));
            TInlineComponentArray<UProceduralMeshComponent*> Parts(&Pawn);
            int32 Matched = 0;
            int32 HullCount=0;
            bool bBlocked=false;
            bool Wall[4]{};
            for (auto* Mesh : Parts)
            {
                if (!Mesh->IsSimulatingPhysics() || Mesh->GetCollisionObjectType()!=ECC_PhysicsBody) continue;
                const auto* Body = Mesh->GetBodyInstance();
                const auto* Physical = Body ? Body->GetSimplePhysicalMaterial() : nullptr;
                if (Physical && (Id==2290 || Id==1055 || Id==3701))
                    Densities.Add(FMath::RoundToInt(Physical->Density*1000.f));
                if (bVessel && Body)
                {
                    // Before the next Chaos frame all chunks remain in their
                    // assembled pose. Query the cooked convex collision itself.
                    HullCount+=Mesh->GetBodySetup()->AggGeom.ConvexElems.Num();
                    FHitResult Hit;
                    const FVector AxisPoint=Mouth+Inward*12.;
                    bBlocked|=Body->LineTrace(Hit,Mouth-Inward*4.,Mouth+Inward*20.,false);
                    for(int32 J=0;J<DepthCount;++J)
                        if(Body->LineTrace(Hit,Starts[J],Ends[J],false))
                            Broken[J]=FMath::Min(Broken[J],double(Hit.Distance)-4.);
                    for (int32 Ray=0; Ray<4; ++Ray)
                    {
                        const double Angle=.19+Ray*UE_DOUBLE_HALF_PI;
                        const FVector Offset=FVector(FMath::Cos(Angle),FMath::Sin(Angle),0.)*120.;
                        Wall[Ray]|=Body->LineTrace(Hit,AxisPoint,AxisPoint+Offset,false);
                    }
                }
                bool bSource = false;
                for (int32 Section = 0; Section < Mesh->GetNumSections(); ++Section)
                    for (int32 Slot=0; Slot<Source->GetNumMaterials(); ++Slot)
                        bSource |= Mesh->GetMaterial(Section)==Source->GetMaterial(Slot);
                Test.TestTrue(TEXT("Material response, positive mass and original material"),
                    Physical && Mesh->GetMass() > 0.f && bSource);
                ++Matched;
            }
            Test.TestEqual(TEXT("Three separate material fragments"),Matched,3);
            if (bVessel)
            {
                const int32 Hits=int32(Wall[0])+int32(Wall[1])+int32(Wall[2])+int32(Wall[3]);
                const double Expected=Id==2741?82.93:Id==4734?44.1:72.1;
                double Worst=0.;
                for(int32 J=0;J<DepthCount;++J)
                {
                    if(Broken[J]==MAX_dbl)Broken[J]=-1.;
                    Worst=FMath::Max(Worst,FMath::Abs(Broken[J]-Intact[J]));
                    Test.TestTrue(FString::Printf(TEXT("Vessel %d depth ray %d, intact %.3f mm, debris %.3f mm"),Id,J,Intact[J],Broken[J]),
                        FMath::Abs(Intact[J]-Expected)<.6 && FMath::Abs(Broken[J]-Intact[J])<1.5);
                }
                Test.AddInfo(FString::Printf(TEXT("Vessel %d: %d convexes, first 20 mm %s, wall hits %d/4, %s depth mesh %.3f hull %.3f mm, worst of 5 %.3f mm"),
                    Id,HullCount,bBlocked?TEXT("blocked"):TEXT("clear"),Hits,Id==2741?TEXT("water"):TEXT("bottom"),Intact[0],Broken[0],Worst));
                Test.TestTrue(FString::Printf(TEXT("Vessel %d has open bore and solid wall"),Id),
                    HullCount>Matched && !bBlocked && Hits==4);
            }
            Test.AddInfo(FString::Printf(TEXT("Fracture probe piece %d: %d matching bodies"),Id,Matched));
            Runner::Collision->ResetFragments();
            Runner::Collision->SetGone(Id,false);
        }
        Test.TestEqual(TEXT("Different physical densities for wood, cloth and glass"), Densities.Num(), 3);
        Test.TestTrue(TEXT("Material probes cleared"), Pawn.LiveFragments()==0 && Pawn.RemovedPieces==0);
    }

    void RunExploration(AHouseRunnerController& PC, ARunnerPawn& Pawn)
    {
        auto& Session = *PC.Session;
        const auto& Frame = Session.world();
        const int32 InitialMoves = Pawn.NativeMoveCount;
        Tap(PC, EKeys::Enter);
        Step(PC, Pawn, 12);
        Test.TestTrue(TEXT("Exploration entered via the controller"), Frame.playing && !Frame.front);
        CheckClothing(Pawn, TEXT("Exploration"));
        CheckMaterialBreaks(Pawn);
        Test.TestTrue(TEXT("Possessed sphere has a native movement component"),
            Cast<USphereComponent>(Pawn.GetRootComponent()) && Cast<URunnerMovementComponent>(Pawn.GetMovementComponent()));
        FMinimalViewInfo Day;
        Pawn.CalcCamera(0.f, Day);
        const FVector Eye(Frame.eye[0], -Frame.eye[1], Frame.eye[2]);
        const FVector Forward(Frame.forward[0], -Frame.forward[1], Frame.forward[2]);
        Test.TestTrue(TEXT("Pawn chase camera matches the gameplay eye, direction and near plane"),
            Day.Location.Equals(Eye * 1000., .01) && Day.Rotation.Vector().Equals(Forward, .001) &&
            FMath::IsNearlyEqual(Day.PerspectiveNearClipPlane, .65f));
        Tap(PC, EKeys::Three);
        Step(PC, Pawn, 2);
        FMinimalViewInfo Night;
        Pawn.CalcCamera(0.f, Night);
        Test.TestTrue(TEXT("Night vision widens the native camera lens"), Frame.mode == 2 && Night.FOV > Day.FOV);
        Tap(PC, EKeys::One);

        // Travel using the in-game map. Check every landing against an
        // independent trace of the authored apartment's collision data.
        const FKey Digits[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five,
                               EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
        for (int32 Spot = 0; Spot < UE_ARRAY_COUNT(Digits); ++Spot)
        {
            Tap(PC, EKeys::M);
            Tap(PC, Digits[Spot]);
            Step(PC, Pawn, 15);
            FHitResult Floor;
            AActor* Support = Probe(Pawn, Pawn.GetActorLocation(), -10., &Floor);
            Test.AddInfo(FString::Printf(TEXT("Pad %d location %d at %s, play %d grounded %d support %s, height %.4f normal %s, blocks %d overlaps %d"),
                Spot + 1, Frame.location, *Pawn.GetActorLocation().ToString(), int32(Frame.playing),
                int32(Frame.grounded), *GetNameSafe(Support), Floor.ImpactPoint.Z, *Floor.ImpactNormal.ToString(),
                Pawn.NativeBlockCount, Pawn.NativeStartOverlapCount));
            Test.TestTrue(FString::Printf(TEXT("Map landing %d has support in the UE scene"), Spot + 1),
                Frame.playing && Frame.location == Spot && Frame.grounded && Support);
        }

        // A deliberate downward movement across the floor isolates the
        // component's blocking sweep from the gameplay adhesion solver.
        Tap(PC, EKeys::NumPadOne);
        Step(PC, Pawn, 15);
        const int32 PriorBlocks = Pawn.NativeBlockCount;
        auto Goal = Frame.center;
        Goal[2] -= .04f;
        Runner::Vec Resolved{};
        const bool bSwept = Runner::Collision && Runner::Collision->Move(
            Frame.center.data(), Goal.data(), Frame.radius, Resolved.data());
        Test.TestTrue(TEXT("Native swept sphere stops at the floor"),
            bSwept && Pawn.NativeBlockCount > PriorBlocks && Resolved[2] > Frame.center[2] - .001f);
        Pawn.Sync(Frame, 0.f);

        Tap(PC, EKeys::NumPadTwo);
        Step(PC, Pawn, 15);
        const FVector Start = Pawn.GetActorLocation();
        Key(PC, EKeys::W, true);
        Step(PC, Pawn, 16);
        Key(PC, EKeys::W, false);
        Test.TestTrue(TEXT("W advances the pawn"), Frame.location == 1 &&
            FVector::Dist2D(Start, Pawn.GetActorLocation()) > 4. && Pawn.NativeMoveCount > InitialMoves);
        Tap(PC, EKeys::R);
        Tap(PC, EKeys::SpaceBar);
        Step(PC, Pawn, 10);
        Test.TestTrue(TEXT("Jump leaves the support"), !Frame.grounded && Pawn.GetActorLocation().Z > Start.Z + 5.);
        Key(PC, EKeys::SpaceBar, true);
        Step(PC, Pawn, 40);
        Test.TestTrue(TEXT("Double tap and hold enters powered flight"),
            Frame.flying && Pawn.GetActorLocation().Z > Start.Z + 40.);
        Key(PC, EKeys::LeftControl, true);
        Step(PC, Pawn, 3);
        const double Height = Pawn.GetActorLocation().Z;
        Key(PC, EKeys::W, true);
        Step(PC, Pawn, 48);
        Test.TestTrue(TEXT("Hover maintains flight altitude during forward motion"),
            Frame.hovering && FMath::Abs(Pawn.GetActorLocation().Z - Height) < .1);
        Key(PC, EKeys::W, false);
        Key(PC, EKeys::LeftControl, false);
        Key(PC, EKeys::SpaceBar, false);
        Step(PC, Pawn, 4);
        Test.TestTrue(TEXT("Thrust release starts descent"), !Frame.flying && Pawn.GetActorLocation().Z < Height);

        // Scene 16 only supplies a repeatable start at the south wall. All
        // motion from that position is driven by the normal input handlers.
        Session.scene(16);
        Step(PC, Pawn, 30);
        Test.AddInfo(FString::Printf(TEXT("Climb start %s grounded %d blocks %d overlaps %d"),
            *Pawn.GetActorLocation().ToString(), int32(Frame.grounded), Pawn.NativeBlockCount, Pawn.NativeStartOverlapCount));
        LogSweep(Pawn, FVector(0., 175., 0.));
        Tap(PC, EKeys::E);
        Key(PC, EKeys::LeftShift, true);
        Key(PC, EKeys::W, true);
        Step(PC, Pawn, 160);
        Test.TestTrue(TEXT("Grip carries the player onto the wall"),
            Frame.grip && Pawn.GetActorUpVector().Y < -.98);
        Test.AddInfo(FString::Printf(TEXT("Wall at %s up %s"), *Pawn.GetActorLocation().ToString(),
            *Pawn.GetActorUpVector().ToString()));
        LogSweep(Pawn, FVector(0., 0., 2200.));
        auto Clearance = [&](double DZ0, double DZ1)
        {
            auto Point = [&](double DZ)
            {
                return Runner::Vec{float(Anchor.X*.001),float(-Anchor.Y*.001),float((Anchor.Z+DZ)*.001)};
            };
            return Runner::Collision ? Runner::Collision->Clearance(Point(DZ0),Point(DZ1),.001f) : -1.f;
        };
        Step(PC, Pawn, 800);
        Key(PC, EKeys::W, false);
        Key(PC, EKeys::LeftShift, false);
        Anchor = Pawn.GetActorLocation();
        Slab = Probe(Pawn, Anchor, 20.);
        const float Corridor = Clearance(0.,5.);
        Test.TestTrue(TEXT("Native phase and lens clearance stops before slab"),Corridor > 0.f && Corridor < 1.f);
        Test.TestTrue(TEXT("Growth check rejects the slab surface and permits free air"),
            Clearance(3.45,3.45) == 0.f && Clearance(0.,0.) == 1.f);
        Test.AddInfo(FString::Printf(TEXT("Native sphere stops at %.4f of 5 mm ceiling path"),Corridor));
        Test.TestTrue(TEXT("Wall-to-ceiling transition finds a live slab"),
            Pawn.GetActorUpVector().Z < -.98 && Anchor.Z > 2000. && Slab.IsValid());
        Test.AddInfo(FString::Printf(TEXT("Ceiling at %s up %s"), *Anchor.ToString(),
            *Pawn.GetActorUpVector().ToString()));
        Test.AddInfo(FString::Printf(TEXT("Climb slab %s blocks %d overlaps %d"),
            *GetNameSafe(Slab.Get()), Pawn.NativeBlockCount, Pawn.NativeStartOverlapCount));

        // Look toward the ceiling and fire through the game's text console.
        // The resulting hole must affect UE queries immediately.
        Session.pointer(0, 0, 0, -1000);
        Tap(PC, EKeys::F2);
        for (const char* Letter = "blast 0.09"; *Letter; ++Letter) Session.text(*Letter);
        Tap(PC, EKeys::Enter);
        Tap(PC, EKeys::Escape);
        Step(PC, Pawn);
        Test.TestTrue(TEXT("Blast hid and disabled the targeted actor"), Slab.IsValid() &&
            Slab->IsHidden() && !Slab->GetActorEnableCollision() && !Probe(Pawn, Anchor, 20.));
        Test.TestTrue(TEXT("Blast changed the live apartment pieces"), Pawn.RemovedPieces > 0);
        Test.TestTrue(TEXT("Growth and corridor probes clear the new hole"),
            Clearance(3.45,3.45) == 1.f && Clearance(0.,5.) == 1.f);
        int32 Effects = 0;
        // The emergency library still needs to be valid if an external
        // bank is lost. Validate all variants independently of live cuts.
        for (int32 I = 0; I < RunnerFragments::Count; ++I)
        {
            auto* Shape = LoadObject<UStaticMesh>(nullptr,*RunnerFragments::Object(I));
            if (!Test.TestNotNull(TEXT("Fallback fracture asset"),Shape)) continue;
            const UBodySetup* Body = Shape->GetBodySetup();
            Test.TestTrue(FString::Printf(TEXT("%s has two UV sets and its own simulation hull"),*Shape->GetName()),
                Shape->GetNumTexCoords(0) >= 2 && Body && Body->AggGeom.ConvexElems.Num() == 1 &&
                Body->AggGeom.BoxElems.IsEmpty() && Body->AggGeom.ConvexElems[0].VertexData.Num() > 8);
        }
        const auto* Source = Slab.IsValid() ? Slab->FindComponentByClass<UStaticMeshComponent>() : nullptr;
        if (!Test.TestNotNull(TEXT("Slab static mesh source"),Source)) return;
        const FBox SlabBox = Source->Bounds.GetBox();
        double FacesArea = 0., InteriorArea = 0.;
        int32 CutTriangles = 0;
        bool bAttributes = true;
        TSet<FIntVector> Centers;
        TInlineComponentArray<UStaticMeshComponent*> Components(&Pawn);
        for (auto* Mesh : Components)
        {
            if (auto* Instances = Cast<UInstancedStaticMeshComponent>(Mesh))
                Effects += Instances->GetInstanceCount();
        }
        TInlineComponentArray<UProceduralMeshComponent*> Parts(&Pawn);
        for (auto* Mesh : Parts)
        {
            if (!Mesh->IsSimulatingPhysics() || Mesh->GetCollisionObjectType()!=ECC_PhysicsBody) continue;
            Chips.Add(FChipSample{Mesh,Mesh->GetComponentLocation()});
            Centers.Add(FIntVector(Mesh->GetComponentLocation()));
            const UBodySetup* Body = Mesh->GetBodySetup();
            Test.TestTrue(TEXT("Cut geometry has its own convex body, no movement blocker"),
                Body && Body->AggGeom.ConvexElems.Num()==1 && Body->AggGeom.ConvexElems[0].VertexData.Num()>=4 &&
                Mesh->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Ignore &&
                Mesh->GetCollisionResponseToChannel(ECC_Camera)==ECR_Ignore &&
                Mesh->GetCollisionResponseToChannel(ECC_PhysicsBody)==ECR_Block &&
                Mesh->GetCollisionResponseToChannel(ECC_WorldStatic)==ECR_Block && !Mesh->CanEverAffectNavigation());
            for (int32 S = 0; S < Mesh->GetNumSections(); ++S)
            {
                const auto* Section = Mesh->GetProcMeshSection(S);
                bAttributes &= Mesh->GetMaterial(S) == Source->GetMaterial(0);
                const auto& V = Section->ProcVertexBuffer;
                const auto& Index = Section->ProcIndexBuffer;
                for (const auto& Vertex : V)
                {
                    bAttributes &= SlabBox.ExpandBy(.1).IsInside(Mesh->GetComponentTransform().TransformPosition(Vertex.Position))
                        && FMath::Abs(Vertex.Normal|Vertex.Tangent.TangentX) < .001
                        && !Vertex.UV0.ContainsNaN() && !Vertex.UV1.ContainsNaN()
                        && !Vertex.UV2.ContainsNaN() && !Vertex.UV3.ContainsNaN();
                }
                for (int32 I=0; I<Index.Num(); I+=3)
                {
                    const FVector A = V[Index[I]].Position;
                    const FVector B = V[Index[I+1]].Position;
                    const FVector C = V[Index[I+2]].Position;
                    const double Area = .5*((B-A)^(C-A)).Size();
                    if (FMath::Abs(B.Z-A.Z)<.001 && FMath::Abs(C.Z-A.Z)<.001) FacesArea += Area;
                    else { InteriorArea += Area; ++CutTriangles; }
                }
            }
        }
        Test.TestTrue(TEXT("Impact submitted native mesh instances"), Effects > 0);
        Test.TestEqual(TEXT("Distinct shard pivots"),Centers.Num(),12);
        Test.TestTrue(TEXT("No asset fallback in gameplay"), Pawn.FractureFallbacks == 0 && Pawn.CutFragments >= 12);
        Test.TestTrue(TEXT("Fragments retain original material, UVs, normals and bounds"), bAttributes);
        const FVector Size = SlabBox.GetSize();
        const double Coverage = FacesArea/(2.*Size.X*Size.Y);
        Test.TestTrue(TEXT("Ceiling conserves both surface areas and gains cut interiors"),
            FMath::IsNearlyEqual(Coverage,1.,.001) && InteriorArea > (Size.X+Size.Y)*2.*Size.Z);
        Test.AddInfo(FString::Printf(TEXT("Ceiling exterior %.6f%%, %d cut triangles, %.1f square UE units of interior"),
            Coverage*100.,CutTriangles,InteriorArea));
        Test.TestTrue(TEXT("Fracture created physical fragments"),
            Chips.Num() > 0 && Chips.Num() == Pawn.LiveFragments() && Pawn.SpawnedFragments >= Chips.Num());
        Test.AddInfo(FString::Printf(TEXT("Removed %d pieces, spawned %d Chaos bodies and %d FX instances"),
            Pawn.RemovedPieces, Chips.Num(), Effects));
        // Follow the real player, still looking up, to a useful viewing
        // distance. Give Chaos and the viewport time to update before capture.
        Step(PC,Pawn,34);
    }

    void CheckDebris(AHouseRunnerController& PC, ARunnerPawn& Pawn)
    {
        int32 Moved = 0;
        for (const auto& Chip : Chips)
            if (auto* Mesh = Chip.Component.Get())
                if (Mesh->IsSimulatingPhysics() && !Mesh->GetComponentLocation().Equals(Chip.AtSpawn, .01)) ++Moved;
        Test.TestTrue(TEXT("Chaos advanced fragments across actual PIE frames"), Moved > 0);
        Test.AddInfo(FString::Printf(TEXT("Chaos moved %d of %d sampled bodies"), Moved, Chips.Num()));
        Step(PC, Pawn, 100);
        Test.TestTrue(TEXT("Removing the support detaches the pawn"), Pawn.GetActorLocation().Z < 1900.);
        Tap(PC, EKeys::P);
        Step(PC, Pawn);
        bool bFrozen = true;
        for (auto& Chip : Chips)
        {
            auto* Mesh = Chip.Component.Get();
            bFrozen &= Mesh && !Mesh->IsSimulatingPhysics();
            if (Mesh) Chip.AtSpawn = Mesh->GetComponentLocation();
        }
        Test.TestTrue(TEXT("Pause freezes Chaos debris"), bFrozen && !PC.Session->world().playing);
    }

    void CheckRecovery(AHouseRunnerController& PC, ARunnerPawn& Pawn)
    {
        auto& Session = *PC.Session;
        const auto& Frame = Session.world();
        for (const auto& Chip : Chips)
            if (auto* Mesh = Chip.Component.Get())
                Test.TestTrue(TEXT("Paused fragment stayed still"), Mesh->GetComponentLocation().Equals(Chip.AtSpawn, .01));
        Tap(PC, EKeys::Escape);
        Step(PC, Pawn);
        int32 Resumed = 0;
        for (const auto& Chip : Chips)
            if (auto* Mesh = Chip.Component.Get()) Resumed += Mesh->IsSimulatingPhysics() ? 1 : 0;
        Test.TestTrue(TEXT("Resume restarts physical simulation"), Resumed > 0 && Resumed == Chips.Num());
        const int32 Repairs = Pawn.ResetCount;
        Tap(PC, EKeys::T);
        Step(PC, Pawn, 15);
        Test.TestTrue(TEXT("Repair restored visibility and collision"), Slab.IsValid() &&
            !Slab->IsHidden() && Slab->GetActorEnableCollision() && Probe(Pawn, Anchor, 20.) == Slab.Get());
        Test.TestTrue(TEXT("Repair cleared loose bodies and the damage ledger"),
            Pawn.ResetCount > Repairs && !Pawn.RemovedPieces && !Pawn.LiveFragments());
        CheckClothing(Pawn, TEXT("After repair"));
        for (const auto& Chip : Chips)
            Test.TestFalse(TEXT("Old fragment component destroyed"), Chip.Component.IsValid());

        // Replay the standard daylight work desk blast. Fly clear of the
        // damaged top before the first live Chaos frame, then hover with
        // the ordinary chase camera looking down at the exposed sections.
        Session.scene(7);
        Tap(PC, EKeys::SpaceBar);
        Step(PC, Pawn, 2);
        Test.TestTrue(TEXT("Daylight surface break created live cuts"),
            Frame.playing && Pawn.LiveFragments()>0 && !Pawn.FractureFallbacks);
        Key(PC, EKeys::SpaceBar, true);
        Key(PC, EKeys::LeftShift, true);
        Step(PC, Pawn, 32);
        Key(PC, EKeys::S, true);
        Step(PC, Pawn, 23);
        Key(PC, EKeys::S, false);
        Step(PC, Pawn, 11);
        Key(PC, EKeys::LeftShift, false);
        Key(PC, EKeys::LeftControl, true);
        Session.pointer(0, 0, 115, 765);
        Tap(PC, EKeys::H);
        Step(PC, Pawn, 10);
        Test.TestTrue(TEXT("Hover above the desk breach"), Frame.hovering && Pawn.GetActorLocation().Z > 850.);
        Test.AddInfo(FString::Printf(TEXT("Desk break hover %s, pitch component %.3f, %d active fragments"),
            *Pawn.GetActorLocation().ToString(), Frame.forward[2], Pawn.LiveFragments()));
    }

    void CheckSurvival(AHouseRunnerController& PC, ARunnerPawn& Pawn)
    {
        auto& Session = *PC.Session;
        const auto& Frame = Session.world();
        Key(PC, EKeys::LeftControl, false);
        Key(PC, EKeys::SpaceBar, false);
        Tap(PC, EKeys::H);
        Tap(PC, EKeys::T);
        Step(PC, Pawn, 3);
        Test.TestTrue(TEXT("Daylight repair cleared all debris"), !Pawn.LiveFragments() && !Pawn.RemovedPieces);
        Session.scene(8);
        Session.scene(9);
        Step(PC, Pawn, 30);
        const int32 Animals = int32(Frame.characters.Wildlife.size());
        Test.TestTrue(TEXT("Normal Survival started with 25 wildlife actors"), Frame.playing && Animals == 25);
        const int32 Origin = Frame.location;
        const int32 Resets = Pawn.ResetCount;
        Tap(PC, EKeys::M);
        Tap(PC, Origin == 8 ? EKeys::One : EKeys::Nine);
        Tap(PC, EKeys::T);
        Step(PC, Pawn, 8);
        Test.TestTrue(TEXT("Survival blocks map travel and apartment repair"),
            Frame.playing && Frame.location == Origin && Pawn.ResetCount == Resets);
        const int32 Hits = Frame.impactCount;
        Tap(PC, EKeys::X);
        Step(PC, Pawn, 4);
        Test.TestTrue(TEXT("Survival ultimate registered a hit"), Frame.impactCount > Hits);
        Test.TestTrue(TEXT("Live scene queries returned hits"), Pawn.NativeHitCount > 0);
        Test.AddInfo(FString::Printf(TEXT("Native diagnostics: pieces %d, rays %d, hits %d, moves %d, blocks %d, "
            "fragments spawned %d, resets %d, Survival wildlife %d"), Pawn.RegisteredPieces, Pawn.NativeRayCount,
            Pawn.NativeHitCount, Pawn.NativeMoveCount, Pawn.NativeBlockCount, Pawn.SpawnedFragments,
            Pawn.ResetCount, Animals));
    }

    bool Update()
    {
        UWorld* World = GEditor->PlayWorld;
        auto* PC = World ? World->GetFirstPlayerController<AHouseRunnerController>() : nullptr;
        auto* Pawn = PC ? Cast<ARunnerPawn>(PC->GetPawn()) : nullptr;
        if (Deadline == 0.) Deadline = FPlatformTime::Seconds() + 60.;
        if (!PC || !PC->Session || !Pawn || !Pawn->HasActorBegunPlay() || World->GetTimeSeconds() < NextWorldTime)
        {
            if (FPlatformTime::Seconds() <= Deadline) return false;
            Test.AddError(FString::Printf(TEXT("Timed out in native PIE phase %d"), Phase));
            return true;
        }
        if (Phase == 0)
        {
            if (!Test.TestEqual(TEXT("All apartment actors registered"), Pawn->RegisteredPieces, 4838)) return true;
            RunExploration(*PC, *Pawn);
        }
        else if (Phase == 1)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                FPaths::ScreenShotDir()/TEXT("PIE-Fracture.png")),false,false);
        }
        else if (Phase == 2) CheckDebris(*PC, *Pawn);
        else if (Phase == 3) CheckRecovery(*PC, *Pawn);
        else if (Phase == 4)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                FPaths::ScreenShotDir()/TEXT("PIE-DaylightBreak.png")),false,false);
        }
        else if (Phase == 5)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
                FPaths::ScreenShotDir()/TEXT("PIE-DaylightFall.png")),false,false);
        }
        else
        {
            CheckSurvival(*PC, *Pawn);
            return true;
        }
        ++Phase;
        NextWorldTime = World->GetTimeSeconds() + (Phase == 4 ? .055 : .12);
        Deadline = FPlatformTime::Seconds() + 30.;
        return false;
    }
};
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FRunnerPlayNative, TSharedPtr<FNativeRoute>, Route);
bool FRunnerPlayNative::Update() { return Route->Update(); }

bool FRunnerNativeGameplayTest::RunTest(const FString& Parameters)
{
    if (GEditor->PlayWorld)
    {
        AddError(TEXT("An existing play session is open."));
        return false;
    }
    ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
    ADD_LATENT_AUTOMATION_COMMAND(FRunnerPlayNative(MakeShared<FNativeRoute>(*this)));
    ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
    ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(.7f));
    return true;
}
#endif

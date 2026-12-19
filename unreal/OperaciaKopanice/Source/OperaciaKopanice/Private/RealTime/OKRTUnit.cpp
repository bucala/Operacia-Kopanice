#include "RealTime/OKRTUnit.h"
#include "RealTime/OKRTGuardController.h"
#include "RealTime/OKRTGameMode.h"
#include "RealTime/OKRTVisionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"
#include "Perception/AISense_Sight.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Engine/World.h"

AOKRTUnit::AOKRTUnit()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(30,90);
    GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,540,0);
    GetCharacterMovement()->bUseRVOAvoidance=true;
    GetCharacterMovement()->AvoidanceConsiderationRadius=400;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch=true;
    GetCharacterMovement()->SetCrouchedHalfHeight(45);
    bUseControllerRotationYaw=false;
    AIControllerClass=AOKRTGuardController::StaticClass();
    AutoPossessAI=EAutoPossessAI::Disabled;
    Visual=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SuppliedCharacter"));
    Visual->SetupAttachment(GetRootComponent());
    Visual->SetCollisionProfileName(TEXT("NoCollision"));
    Visual->SetCanEverAffectNavigation(false);
    Visual->SetReceivesDecals(false);
    AnimatedVisual=CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("AnimatedCharacter"));
    AnimatedVisual->SetupAttachment(Visual);
    AnimatedVisual->SetCollisionProfileName(TEXT("NoCollision"));
    AnimatedVisual->SetCanEverAffectNavigation(false);
    AnimatedVisual->SetReceivesDecals(false);
    AnimatedVisual->SetBoundsScale(1.6f);
    Vision=CreateDefaultSubobject<UOKRTVisionComponent>(TEXT("VisionCone"));
    Vision->SetupAttachment(GetRootComponent());
    Stimuli=CreateDefaultSubobject<UAIPerceptionStimuliSourceComponent>(TEXT("SightStimulus"));
    Stimuli->RegisterForSense(UAISense_Sight::StaticClass());
}
void AOKRTUnit::Initialize(bool Guard,bool Officer)
{
    bEnemy=Guard;
    Specialist=Officer ? EOKSpecialist::Officer : EOKSpecialist::Partisan;
    Medkits=!Guard && Officer ? 2 : 0;
    DisplayName=Guard ? TEXT("Hliadka") : Officer ? TEXT("Dôstojník") : TEXT("Partizán");
    const TCHAR* Path=Officer ? TEXT("/Game/Kopanice/Supplied/Officer/SM_OK_Officer.SM_OK_Officer") :
        TEXT("/Game/Kopanice/Supplied/Partisan/SM_OK_Partisan.SM_OK_Partisan");
    Visual->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Path));
    const TCHAR* RigPath=Officer ? TEXT("/Game/Kopanice/Animated/Officer/SK_OK_Officer.SK_OK_Officer") :
        TEXT("/Game/Kopanice/Animated/Partisan/SK_OK_Partisan.SK_OK_Partisan");
    if (auto* Rig=LoadObject<USkeletalMesh>(nullptr,RigPath))
    {
        AnimatedVisual->SetSkinnedAssetAndUpdate(Rig);
        const FBoxSphereBounds Bounds=Rig->GetBounds();
        const float Scale=180.f/FMath::Max(1.f,float(Bounds.BoxExtent.Z*2));
        AnimatedVisual->SetRelativeScale3D(FVector(Scale));
        AnimatedVisual->SetRelativeLocation(FVector(0,0,-(Bounds.Origin.Z-Bounds.BoxExtent.Z)*Scale));
        VisualHeight=Bounds.BoxExtent.Z*2*Scale;
        Visual->SetVisibility(false,false);
        // Keep the pack in body space at rest, then let the chest bone drive it.
        const auto& Skeleton=Rig->GetRefSkeleton();
        int32 Chest=Skeleton.FindBoneIndex(TEXT("chest"));
        if (!Officer && Chest!=INDEX_NONE)
        {
            if (auto* Asset=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/WinterGround/SM_OK_FieldPack.SM_OK_FieldPack")))
            {
                FTransform Rest=Skeleton.GetRefBonePose()[Chest];
                while ((Chest=Skeleton.GetParentIndex(Chest))!=INDEX_NONE)
                    Rest=Rest*Skeleton.GetRefBonePose()[Chest];
                const FTransform Anchor=Rest*AnimatedVisual->GetRelativeTransform();
                auto* Pack=NewObject<UStaticMeshComponent>(this,TEXT("FieldPack"));
                AddInstanceComponent(Pack);
                Pack->SetStaticMesh(Asset);
                Pack->SetCollisionProfileName(TEXT("NoCollision"));
                Pack->SetCanEverAffectNavigation(false);
                Pack->SetReceivesDecals(false);
                Pack->SetupAttachment(AnimatedVisual,TEXT("chest"));
                const FTransform Fit(FQuat::Identity,FVector(-13,0,124),FVector(.92));
                Pack->SetRelativeTransform(Fit.GetRelativeTransform(Anchor));
                Pack->RegisterComponent();
            }
        }
    }
    else
    {
        AnimatedVisual->SetVisibility(false);
        UE_LOG(LogTemp,Warning,TEXT("OK_RT_ANIMATION: missing rig for %s; static fallback"),*DisplayName);
    }
    const FString MaterialPath=FString::Printf(TEXT("/Game/Kopanice/Supplied/%s/M_%s.M_%s"),
        Officer ? TEXT("Officer") : TEXT("Partisan"),Officer ? TEXT("Officer") : TEXT("Partisan"),Officer ? TEXT("Officer") : TEXT("Partisan"));
    if (auto* Material=LoadObject<UMaterialInterface>(nullptr,*MaterialPath))
    {
        // Derived rigs can retain FBX's WorldGridMaterial placeholder. Bind the
        // canonical textured material to the rendered component, not just the mesh asset.
        for (int32 I=0;I<Visual->GetNumMaterials();++I) Visual->SetMaterial(I,Material);
        for (int32 I=0;I<AnimatedVisual->GetNumMaterials();++I) AnimatedVisual->SetMaterial(I,Material);
    }
    else UE_LOG(LogTemp,Error,TEXT("OK_RT_MATERIAL: missing character material %s"),*MaterialPath);
    UE_LOG(LogTemp,Display,TEXT("OK_RT_SIZE: %s enemy=%d height=%.1f cm"),*DisplayName,bEnemy,VisualHeight);
    SetStance(EOKStance::Walk);
    UpdateAnimation(0);
    Vision->bConeVisible=Guard;
    Stimuli->RegisterWithPerceptionSystem();
    SpawnDefaultController();
}
FVector AOKRTUnit::Feet() const
{
    return GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}
void AOKRTUnit::GetQueuedLocations(TArray<FVector>& Locations) const
{
    Locations.Reset();
    for (const FOKRTOrder& Order:Orders)
    {
        if (Order.Kind==EOKOrder::Move || (Order.Kind==EOKOrder::Interact && Order.bApproachInteraction)) Locations.Add(Order.Location);
        else if ((Order.Kind==EOKOrder::Takedown || Order.Kind==EOKOrder::Knockout || Order.Kind==EOKOrder::Bind || Order.Kind==EOKOrder::Carry || Order.Kind==EOKOrder::Heal) && Order.Target.IsValid())
            Locations.Add(Order.Target->Feet());
    }
}
bool AOKRTUnit::GetQueuedOrder(int32 Index,FOKRTOrder& Order) const
{
    if (!Orders.IsValidIndex(Index)) return false;
    Order=Orders[Index]; return true;
}
bool AOKRTUnit::CanUndoLastOrder() const
{
    const auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
    return Game && Game->bTacticalPause && GetWorld()->IsPaused() && !Game->bCommandMode && !Game->bMenu && !Game->bWon && !Game->bLost &&
        IsAlive() && !bEnemy && !Orders.IsEmpty() && (Orders.Num()>1 || !HasStartedOrder());
}
bool AOKRTUnit::HasStartedOrder() const
{
    const auto* AI=Cast<AAIController>(GetController());
    return !Orders.IsEmpty() && (bOrderStarted || (AI && AI->GetMoveStatus()!=EPathFollowingStatus::Idle));
}
bool AOKRTUnit::UndoLastOrder()
{
    if (!CanUndoLastOrder()) return false;
    // Only the waiting tail is editable. Never restart or stop a retained path.
    Orders.Pop(EAllowShrinking::No); return true;
}
void AOKRTUnit::GetActorEyesViewPoint(FVector& Location,FRotator& Rotation) const
{
    const float Height=IsBody() ? 20 : Stance==EOKStance::Prone ? 30 : Stance==EOKStance::Crouch ? 95 : 145;
    Location=Feet()+FVector(0,0,Height);
    Rotation=GetActorRotation();
}
void AOKRTUnit::SetStance(EOKStance Value)
{
    if (CarriedBody.IsValid() && Value==EOKStance::Run) Value=EOKStance::Walk;
    Stance=Value;
    const bool bLow=Value==EOKStance::Crouch || Value==EOKStance::Prone;
    if (!bLow) bInCover=false;
    if (bLow) Crouch(); else UnCrouch();
    float Speed=Value==EOKStance::Run ? 360 : Value==EOKStance::Walk ? 190 : Value==EOKStance::Crouch ? 90 : 50;
    if (CarriedBody.IsValid()) Speed=FMath::Min(Speed,100.f);
    GetCharacterMovement()->MaxWalkSpeed=Speed;
    GetCharacterMovement()->MaxWalkSpeedCrouched=Speed;
    if (!AnimatedVisual->GetSkinnedAsset())
    {
        Visual->SetRelativeLocation(FVector(Value==EOKStance::Prone ? -75 : 0,0,-GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3));
        Visual->SetRelativeRotation(FRotator(Value==EOKStance::Prone ? -85 : Value==EOKStance::Crouch ? -18 : 0,0,0));
    }
}
float AOKRTUnit::VisibilityFactor() const
{
    float Value=Stance==EOKStance::Prone ? .15f : Stance==EOKStance::Crouch ? .35f : 1.f;
    return bInCover ? Value*.3f : Value;
}
bool AOKRTUnit::ValidateOrder(const FOKRTOrder& Order,bool bExecuting,bool bKeepQueue,FString& Reason) const
{
    if (!IsOperational() || bEnemy) { Reason=TEXT("Postava nemôže prijať príkaz."); return false; }
    if (Order.Location.ContainsNaN()) { Reason=TEXT("Neplatná poloha cieľa."); return false; }
    if (CarriedBody.IsValid() && ((Order.Kind==EOKOrder::Stance && Order.Stance==EOKStance::Run) ||
        (Order.Kind==EOKOrder::Move && Order.bRunToDestination)))
    {
        const bool bQueuedDrop=!bExecuting && bKeepQueue && Orders.ContainsByPredicate([](const FOKRTOrder& Pending)
        { return Pending.Kind==EOKOrder::Carry && Pending.Target.IsExplicitlyNull(); });
        if (!bQueuedDrop) { Reason=TEXT("S telom nie je možné bežať. Najprv ho polož."); return false; }
    }
    if (Order.Kind==EOKOrder::Heal)
    {
        const auto* Target=Order.Target.Get();
        if (Specialist!=EOKSpecialist::Officer || Medkits<=0 || !Target || Target->bEnemy || !Target->IsAlive() || Target->Health>=100 || CarriedBody.IsValid())
        { Reason=TEXT("Ošetrenie vyžaduje dôstojníka, lekárničku a zraneného spojenca."); return false; }
        return true;
    }
    if ((Order.Kind==EOKOrder::Distract || Order.Kind==EOKOrder::Whistle) && CarriedBody.IsValid())
    { Reason=TEXT("Najprv polož telo."); return false; }
    if (Order.Kind==EOKOrder::Whistle && Specialist!=EOKSpecialist::Partisan)
    { Reason=TEXT("Pískanie je schopnosť partizána."); return false; }
    if (Order.Kind==EOKOrder::Distract && Distractions<=0)
    { Reason=TEXT("Žiadne predmety na odlákanie."); return false; }
    if (Order.Kind==EOKOrder::Distract && (!bKeepQueue || bExecuting))
    {
        const auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>(); TArray<FVector> Points;
        if (!Game || !Game->StoneTrajectory(this,Feet(),Order.Location,Points))
        { Reason=TEXT("Miesto odlákania je za prekážkou alebo mimo dosahu."); return false; }
    }
    if (Order.Kind!=EOKOrder::Takedown && Order.Kind!=EOKOrder::Knockout && Order.Kind!=EOKOrder::Bind && Order.Kind!=EOKOrder::Carry) return true;
    if (Order.Kind==EOKOrder::Carry && Order.Target.IsExplicitlyNull())
    {
        const bool bQueuedPickup=!bExecuting && bKeepQueue && Orders.ContainsByPredicate([](const FOKRTOrder& Pending)
        { return Pending.Kind==EOKOrder::Carry && Pending.Target.IsValid(); });
        if (CarriedBody.IsValid() || bQueuedPickup) return true;
        Reason=TEXT("Postava nenesie telo."); return false;
    }
    const auto* Target=Order.Target.Get();
    if (!Target || !Target->bEnemy || Target==this || Target->bHiddenBody || Target->Carrier.IsValid())
    { Reason=TEXT("Vyber dostupnú nepriateľskú hliadku."); return false; }
    if (Order.Kind==EOKOrder::Takedown || Order.Kind==EOKOrder::Knockout)
    {
        if (!Target->IsOperational()) { Reason=TEXT("Hliadka je už neutralizovaná."); return false; }
        if (CarriedBody.IsValid()) { Reason=TEXT("Najprv polož telo."); return false; }
    }
    else if (Order.Kind==EOKOrder::Bind)
    {
        const bool bQueuedKnockout=!bExecuting && bKeepQueue && Orders.ContainsByPredicate([Target](const FOKRTOrder& Pending)
        { return Pending.Kind==EOKOrder::Knockout && Pending.Target.Get()==Target; });
        if (!Target->IsAlive() || Target->bBound || (!Target->bUnconscious && !bQueuedKnockout) || CarriedBody.IsValid())
        { Reason=TEXT("Zviazanie vyžaduje omráčenú nezviazanú hliadku a voľné ruky."); return false; }
    }
    else
    {
        const bool bQueuedTakedown=!bExecuting && bKeepQueue && Orders.ContainsByPredicate([Target](const FOKRTOrder& Pending)
        { return Pending.Kind==EOKOrder::Takedown && Pending.Target.Get()==Target; });
        const bool bQueuedBinding=!bExecuting && bKeepQueue && Orders.ContainsByPredicate([Target](const FOKRTOrder& Pending)
        { return Pending.Kind==EOKOrder::Bind && Pending.Target.Get()==Target; });
        if (Target->IsAlive() && !(Target->bUnconscious && Target->bBound) && !bQueuedTakedown && !bQueuedBinding)
        { Reason=TEXT("Prenášať sa dá iba mŕtva alebo zviazaná hliadka."); return false; }
        if (CarriedBody.IsValid()) { Reason=TEXT("Postava už nesie telo."); return false; }
    }
    return true;
}
bool AOKRTUnit::Submit(const FOKRTOrder& Order,bool bAppend)
{
    auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
    const bool bKeepQueue=bAppend || (Game && Game->bTacticalPause);
    FString Reason;
    if (!ValidateOrder(Order,false,bKeepQueue,Reason) || !CanNavigateOrder(Order,bKeepQueue,Reason))
    { if (Game) Game->Message=Reason; return false; }
    if (Order.Kind==EOKOrder::Stance && (!Game || !Game->bTacticalPause))
    { SetStance(Order.Stance); return true; }
    if (bKeepQueue && Orders.Num()>=32)
    { if (Game) Game->Message=TEXT("Front príkazov je plný."); return false; }
    if (!bKeepQueue)
    {
        CancelOrders();
    }
    Orders.Add(Order);
    return true;
}
bool AOKRTUnit::CanNavigateOrder(const FOKRTOrder& Order,bool bFromQueue,FString& Reason)
{
    TArray<FVector> Points;
    return GetOrderPath(Order,bFromQueue,Points,Reason);
}
bool AOKRTUnit::GetOrderPath(const FOKRTOrder& Order,bool bFromQueue,TArray<FVector>& Points,FString& Reason) const
{
    Points.Reset(); Reason.Reset();
    if (Order.Kind==EOKOrder::Distract)
    {
        FVector From=Feet();
        if (bFromQueue) { TArray<FVector> Locations; GetQueuedLocations(Locations); if (!Locations.IsEmpty()) From=Locations.Last(); }
        const auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
        if (Game && Game->StoneTrajectory(this,From,Order.Location,Points)) return true;
        Reason=TEXT("Hod nemá voľnú dráhu, podklad alebo je mimo dosahu."); return false;
    }
    const bool bTargetOrder=Order.Kind==EOKOrder::Takedown || Order.Kind==EOKOrder::Knockout || Order.Kind==EOKOrder::Bind || Order.Kind==EOKOrder::Heal || (Order.Kind==EOKOrder::Carry && Order.Target.IsValid());
    if (Order.Kind!=EOKOrder::Move && !(Order.Kind==EOKOrder::Interact && Order.bApproachInteraction) && !bTargetOrder) return true;
    if (Order.Location.ContainsNaN() || (bTargetOrder && !Order.Target.IsValid()))
    { Reason=TEXT("Neplatný cieľ."); return false; }
    const FVector Destination=bTargetOrder ? Order.Target->Feet() : Order.Location;
    FVector From=Feet();
    if (bFromQueue)
    {
        TArray<FVector> Locations; GetQueuedLocations(Locations);
        if (!Locations.IsEmpty()) From=Locations.Last();
    }
    const float Tolerance=bTargetOrder ? 100.f : Order.Kind==EOKOrder::Interact ? 75.f : 30.f;
    auto Reject=[&Reason]()
    { Reason=TEXT("Cieľ nemá prístupnú cestu. Pôvodné príkazy zostali zachované."); return false; };
    // Identical endpoints can produce an empty UE path. They still need a real
    // navigable point, including a pickup planned immediately after a takedown.
    if (From.Equals(Destination,1.f))
    {
        auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
        FNavLocation Projected;
        if (Nav && Nav->ProjectPointToNavigation(Destination,Projected,FVector(Tolerance,Tolerance,75),
            &GetCharacterMovement()->GetNavAgentPropertiesRef()) &&
            FVector::Dist2D(Projected.Location,Destination)<=Tolerance && FMath::Abs(Projected.Location.Z-Destination.Z)<=75)
        { Points={From,Projected.Location}; return true; }
        return Reject();
    }
    // UE's read-only path query takes a non-const actor as its nav-agent context.
    const auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),From,Destination,const_cast<AOKRTUnit*>(this));
    // UE may project an off-mesh goal onto a nearby bank or floor. Do not accept
    // that projected route as reaching a different clicked destination.
    if (!Path || !Path->IsValid() || Path->IsPartial() || Path->PathPoints.IsEmpty() ||
        FVector::Dist2D(Path->PathPoints.Last(),Destination)>Tolerance ||
        FMath::Abs(Path->PathPoints.Last().Z-Destination.Z)>75)
        return Reject();
    Points=Path->PathPoints;
    return true;
}
void AOKRTUnit::FinishOrder()
{
    if (!Orders.IsEmpty() && Orders[0].SyncBatch)
        if (auto* G=GetWorld()->GetAuthGameMode<AOKRTGameMode>(); G && !G->SyncReleased(Orders[0].SyncBatch))
        { G->CancelSync(Orders[0].SyncBatch); return; }
    if (auto* AI=Cast<AAIController>(GetController())) AI->StopMovement();
    if (Orders.Num()) Orders.RemoveAt(0);
    bOrderStarted=false; ReadyBatch=0;
}
bool AOKRTUnit::PromoteLastMoveToRun(FVector Destination)
{
    if (!IsAlive() || Orders.IsEmpty() || Orders.Last().Kind!=EOKOrder::Move ||
        FVector::Dist2D(Orders.Last().Location,Destination)>60) return false;
    FOKRTOrder Requested=Orders.Last(); Requested.Location=Destination; Requested.bRunToDestination=true;
    FString Reason;
    if (!ValidateOrder(Requested,false,true,Reason) || !CanNavigateOrder(Requested,true,Reason)) return false;
    Orders.Last().bRunToDestination=true;
    // Reapply pace once on execution/resume, including an already-started move.
    if (Orders.Num()==1) bOrderStarted=false;
    return true;
}
void AOKRTUnit::CancelOrders()
{
    if (!Orders.IsEmpty() && Orders[0].SyncBatch)
        if (auto* G=GetWorld()->GetAuthGameMode<AOKRTGameMode>()) G->CancelSync(Orders[0].SyncBatch);
    ReadyBatch=0;
    Orders.Reset(); bOrderStarted=false;
    if (auto* AI=Cast<AAIController>(GetController())) AI->StopMovement();
}
void AOKRTUnit::UpdateOrders()
{
    auto* AI=Cast<AAIController>(GetController());
    auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
    if (!AI || !Game || Orders.IsEmpty()) return;
    const FOKRTOrder Order=Orders[0];
    FString Reason;
    // Recheck queued targets: another unit may have killed, carried or hidden them.
    if (!ValidateOrder(Order,true,true,Reason))
    { Game->Message=Reason; FinishOrder(); return; }
    if (Order.Kind==EOKOrder::Stance) { SetStance(Order.Stance); FinishOrder(); return; }
    if (Order.Kind==EOKOrder::Distract)
    {
        if (Cooldown>0) return;
        if (AwaitSynchronization(Order)) return;
        if (Game->Distract(this,Order.Location)) { --Distractions; Cooldown=6; ReachTime=.55f; bThrowGesture=true; }
        FinishOrder(); return;
    }
    if (Order.Kind==EOKOrder::Whistle)
    {
        if (Cooldown>0 || AwaitSynchronization(Order)) return;
        if (Game->Whistle(this)) Cooldown=4;
        FinishOrder(); return;
    }
    if (Order.Kind==EOKOrder::Interact && !Order.bApproachInteraction)
    { if (AwaitSynchronization(Order)) return; Game->Interact(this,Order.Interaction); FinishOrder(); return; }
    if (Order.Kind==EOKOrder::Carry && Order.Target.IsExplicitlyNull()) { if (AwaitSynchronization(Order)) return; DropBody(); FinishOrder(); return; }
    const bool bTargetOrder=Order.Kind==EOKOrder::Carry || Order.Kind==EOKOrder::Takedown || Order.Kind==EOKOrder::Knockout || Order.Kind==EOKOrder::Bind || Order.Kind==EOKOrder::Heal;
    auto* Target=Order.Target.Get();
    const FVector Destination=bTargetOrder ? Target->Feet() : Order.Location;
    const float Acceptance=bTargetOrder ? 100.f : Order.Kind==EOKOrder::Interact ? 75.f : 25.f;
    if (!bOrderStarted)
    {
        // Recheck once when a queued approach begins; topology may have changed
        // during tactical pause. Active paths remain owned by UE path following.
        if (!CanNavigateOrder(Order,false,Reason))
        { Game->Message=TEXT("Cesta k cieľu už nie je dostupná."); FinishOrder(); return; }
        if (Order.Kind==EOKOrder::Move)
        {
            if (Order.bRunToDestination) SetStance(EOKStance::Run);
        }
        const auto Result=bTargetOrder ? AI->MoveToActor(Target,Acceptance,false,true,true,nullptr,false) :
            AI->MoveToLocation(Destination,Acceptance,false,true,true,false,nullptr,false);
        bOrderStarted=true;
        if (Result==EPathFollowingRequestResult::Failed)
        { Game->Message=TEXT("Cieľ nemá prístupnú cestu."); FinishOrder(); return; }
    }
    if (AI->GetMoveStatus()!=EPathFollowingStatus::Idle) return;
    if (FVector::Dist2D(Feet(),Destination)>Acceptance+45)
    { Game->Message=TEXT("Príkaz nedosiahol cieľ."); FinishOrder(); return; }
    if (bTargetOrder)
    {
        FHitResult Hit; FCollisionQueryParams Params(SCENE_QUERY_STAT(OKRTReach),false,this); Params.AddIgnoredActor(Target);
        if (FMath::Abs(Feet().Z-Target->Feet().Z)>75 ||
            GetWorld()->LineTraceSingleByChannel(Hit,GetActorLocation(),Target->GetActorLocation(),ECC_Visibility,Params))
        { Game->Message=TEXT("Prekážka blokuje prístup k cieľu."); FinishOrder(); return; }
    }
    if ((Order.Kind==EOKOrder::Takedown || Order.Kind==EOKOrder::Knockout) && Target)
    {
        if (Cooldown>0) return;
        const float Behind=FVector::DotProduct(Target->GetActorForwardVector(),(Feet()-Target->Feet()).GetSafeNormal2D());
        if (Order.SyncBatch && Behind>=.1f) { Game->Message=TEXT("Tichý útok vyžaduje prístup zozadu."); FinishOrder(); return; }
        if (AwaitSynchronization(Order)) return;
        if (Behind<.1f)
        {
            if (Order.Kind==EOKOrder::Knockout) { Target->KnockOut(); Game->Message=TEXT("Hliadka omráčená. Nezviazaná sa zotaví."); }
            else { Target->TakeHit(100); Game->Message=TEXT("Hliadka neutralizovaná."); }
            Cooldown=3; ReachTime=.42f; bThrowGesture=false;
        }
        else Game->Message=TEXT("Tichý útok vyžaduje prístup zozadu.");
    }
    else if (Order.Kind==EOKOrder::Bind)
    {
        if (AwaitSynchronization(Order)) return;
        Target->BindBody(); Game->Message=TEXT("Hliadka zviazaná. Môžeš ju odniesť do úkrytu.");
    }
    else if (Order.Kind==EOKOrder::Heal)
    {
        if (Cooldown>0 || AwaitSynchronization(Order)) return;
        Target->Health=FMath::Min(100.f,Target->Health+60); --Medkits; Cooldown=5;
        Game->Message=TEXT("Spojenec ošetrený.");
    }
    else if (AwaitSynchronization(Order)) return;
    if (Order.Kind==EOKOrder::Carry && Target && Target->IsBody())
    {
        AttachBody(Target,false);
    }
    if (Order.Kind==EOKOrder::Interact) Game->Interact(this,Order.Interaction);
    FinishOrder();
}
void AOKRTUnit::TakeHit(float Damage)
{
    if (!IsAlive()) return;
    Health=FMath::Max(0.f,Health-Damage);
    if (IsAlive()) return;
    bUnconscious=false; bBound=false; RecoveryRemaining=0;
    IncapacitatedPose();
}
void AOKRTUnit::IncapacitatedPose()
{
    DropBody(); CancelOrders();
    if (auto* AI=Cast<AAIController>(GetController())) { AI->StopMovement(); AI->ClearFocus(EAIFocusPriority::Gameplay); }
    const FVector Foot=Feet();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCapsuleHalfHeight(30);
    SetActorLocation(Foot+FVector(0,0,30));
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    ResetMotion();
    UpdateAnimation(0);
    Visual->SetRelativeLocation(FVector(90,0,-12));
    Visual->SetRelativeRotation(FRotator(90,0,0));
    Vision->bConeVisible=false; Vision->SetVisibility(false);
}
bool AOKRTUnit::KnockOut(float Duration)
{
    if (!bEnemy || !IsOperational() || !FMath::IsFinite(Duration) || Duration<=0) return false;
    bUnconscious=true; bBound=false; RecoveryRemaining=FMath::Clamp(Duration,.1f,3600.f);
    IncapacitatedPose(); return true;
}
bool AOKRTUnit::BindBody()
{
    if (!bEnemy || !IsAlive() || !bUnconscious || bBound || bHiddenBody || Carrier.IsValid()) return false;
    bBound=true; RecoveryRemaining=0; return true;
}
bool AOKRTUnit::WakeUp()
{
    if (!bEnemy || !IsAlive() || !bUnconscious || bHiddenBody || Carrier.IsValid()) return false;
    const FVector Foot=Feet();
    // Never revive inside a moved prop or under a low ceiling.
    FCollisionQueryParams Params(SCENE_QUERY_STAT(OKWake),false,this);
    if (GetWorld()->OverlapBlockingTestByChannel(Foot+FVector(0,0,91),FQuat::Identity,ECC_Pawn,
        FCollisionShape::MakeCapsule(30,89),Params)) return false;
    bUnconscious=bBound=false; RecoveryRemaining=0;
    GetCharacterMovement()->UnCrouch(false);
    GetCapsuleComponent()->SetCapsuleSize(30,90);
    GetCapsuleComponent()->SetCollisionProfileName(TEXT("Pawn"));
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    SetActorLocation(Foot+FVector(0,0,90),false,nullptr,ETeleportType::TeleportPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    Visual->SetRelativeRotation(FRotator::ZeroRotator);
    Visual->SetRelativeLocation(FVector(0,0,-87));
    ResetMotion();
    SetStance(EOKStance::Walk); UpdateAnimation(0);
    if (auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>()) Vision->bConeVisible=Game->bCones;
    if (auto* AI=Cast<AOKRTGuardController>(GetController()))
    { AI->AlertState=EOKAlert::Patrol; AI->Investigate(Foot); }
    return true;
}
void AOKRTUnit::AttachBody(AOKRTUnit* Body,bool bRestore)
{
    // Stow the pack while the shoulder slot is occupied.
    if (auto* Pack=FindObjectFast<UStaticMeshComponent>(this,TEXT("FieldPack")))
        Pack->SetVisibility(false);
    CarriedBody=Body;
    Body->Carrier=this;
    Body->GetCapsuleComponent()->SetCollisionProfileName(TEXT("NoCollision"));
    Body->AttachToActor(this,FAttachmentTransformRules::KeepWorldTransform);
    Body->SetActorRelativeRotation(FRotator(0,90,0));
    SetStance(Stance);
    CarryBlend=bRestore ? 1.f : 0.f;
    ReachTime=0;
    UpdateAnimation(0);
}

void AOKRTUnit::DropBody(bool bHide)
{
    auto* Body=CarriedBody.Get();
    if (!Body) return;
    Body->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    Body->SetActorRotation(GetActorRotation());
    Body->SetActorLocation(Feet()+GetActorRightVector()*65+FVector(0,0,30));
    Body->Carrier.Reset(); Body->bHiddenBody=bHide;
    Body->SetActorHiddenInGame(bHide);
    if (!bHide)
    {
        Body->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Body->GetCapsuleComponent()->SetCollisionResponseToAllChannels(ECR_Ignore);
        Body->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    }
    else { Body->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); Body->Stimuli->UnregisterFromPerceptionSystem(); }
    if (auto* Pack=FindObjectFast<UStaticMeshComponent>(this,TEXT("FieldPack")))
        Pack->SetVisibility(true);
    CarriedBody.Reset(); SetStance(Stance);
}
void AOKRTUnit::Tick(float Delta)
{
    Super::Tick(Delta);
    if (!IsAlive()) return;
    auto* Game=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
    if (!Game || Game->bWon || Game->bLost || Game->bTacticalPause || Game->bMenu) return;
    if (bUnconscious)
    {
        if (!bBound && !Carrier.IsValid() && !bHiddenBody)
        { RecoveryRemaining=FMath::Max(0.f,RecoveryRemaining-Delta); if (RecoveryRemaining<=0) WakeUp(); }
        return;
    }
    Cooldown=FMath::Max(0.f,Cooldown-Delta);
    bInCover=(Stance==EOKStance::Crouch || Stance==EOKStance::Prone) &&
        Game->IsCover(Feet(),Stance==EOKStance::Prone ? 35.f : 95.f);
    if (!bEnemy) UpdateOrders();
    UpdateAnimation(Delta);
    NoiseClock+=Delta;
    if (!bEnemy && GetVelocity().Size2D()>20 && NoiseClock>.85f)
    {
        NoiseClock=0;
        const float Range=Stance==EOKStance::Run ? 1100 : Stance==EOKStance::Walk ? 260 : Stance==EOKStance::Crouch ? 110 : 55;
        Game->Noise(this,Feet(),1,Range,TEXT("Footstep"));
    }
}

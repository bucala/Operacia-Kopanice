#include "RealTime/OKRTVisionComponent.h"
#include "RealTime/OKRTUnit.h"
#include "RealTime/OKRTGuardController.h"
#include "Components/CapsuleComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

namespace
{
    constexpr float PrimaryHalfAngle = 35.f;
}

UOKRTVisionComponent::UOKRTVisionComponent(const FObjectInitializer& Initializer) : Super(Initializer)
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bTickEvenWhenPaused=true;
    SetCollisionProfileName(TEXT("NoCollision"));
    SetCanEverAffectNavigation(false);
    SetCastShadow(false);
}
void UOKRTVisionComponent::BeginPlay()
{
    Super::BeginPlay();
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Kopanice/WinterGround/M_GuardVision.M_GuardVision"));
    if (ensure(Base)) CreateDynamicMaterialInstance(0,Base);
}
bool UOKRTVisionComponent::Sees(const AOKRTUnit* Target,bool& bPrimary) const
{
    bPrimary=false;
    auto* Owner=Cast<AOKRTUnit>(GetOwner());
    if (!Owner || !Owner->IsOperational() || !Target || Target->bHiddenBody || Target->Carrier.IsValid()) return false;
    FVector Eye; FRotator Rotation;
    Owner->GetActorEyesViewPoint(Eye,Rotation);
    FVector TargetEye; FRotator Ignored;
    Target->GetActorEyesViewPoint(TargetEye,Ignored);
    FVector Delta=TargetEye-Eye;
    const float Distance=Delta.Size2D();
    if (Distance>FarRange || Distance<1) return false;
    const float Dot=FVector::DotProduct(Owner->GetActorForwardVector().GetSafeNormal2D(),Delta.GetSafeNormal2D());
    if (Dot<FMath::Cos(FMath::DegreesToRadians(HalfAngle))) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(OKRTSight),false,Owner);
    Params.AddIgnoredActor(Target);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit,Eye,TargetEye,ECC_Visibility,Params)) return false;
    bPrimary=Distance<NearRange && Dot>FMath::Cos(FMath::DegreesToRadians(PrimaryHalfAngle));
    return true;
}
void UOKRTVisionComponent::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Delta,Type,Function);
    auto* Unit=Cast<AOKRTUnit>(GetOwner());
    const bool Show=bConeVisible && Unit && Unit->IsOperational();
    const bool JustShown=Show && !IsVisible();
    SetVisibility(Show);
    Accumulator+=Delta;
    if (Show && (JustShown || Accumulator>.12f)) { Accumulator=0; Refresh(); }
}
void UOKRTVisionComponent::Refresh()
{
    auto* Unit=Cast<AOKRTUnit>(GetOwner());
    if (!Unit) return;
    SetRelativeLocation(FVector(0,0,-Unit->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+4));
    FVector Eye; FRotator Rotation;
    Unit->GetActorEyesViewPoint(Eye,Rotation);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(OKRTCone),false,Unit);
    if (auto* Material=Cast<UMaterialInstanceDynamic>(GetMaterial(0)))
    {
        Material->SetScalarParameterValue(TEXT("NearCm"),NearRange);
        Material->SetScalarParameterValue(TEXT("NearCos"),FMath::Cos(FMath::DegreesToRadians(PrimaryHalfAngle)));
        const auto* AI=Cast<AOKRTGuardController>(Unit->GetController());
        FLinearColor Tint(.20f,.57f,.38f);
        if (AI && AI->AlertState==EOKAlert::Combat) Tint=FLinearColor(.95f,.10f,.07f);
        else if (AI && (AI->AlertState==EOKAlert::Investigate || AI->Suspicion>.05f)) Tint=FLinearColor(.98f,.54f,.08f);
        Material->SetVectorParameterValue(TEXT("GuardTint"),Tint);
    }

    // One clipped fan for both zones. Local XY also drives the material mask.
    constexpr int32 Segments=48;
    TArray<FVector> Vertices{FVector::ZeroVector};
    TArray<FVector2D> UV{FVector2D::ZeroVector};
    TArray<int32> Indices;
    for (int32 I=0;I<=Segments;++I)
    {
        const float Angle=FMath::DegreesToRadians(-HalfAngle+2*HalfAngle*I/Segments);
        const FVector Local(FMath::Cos(Angle),FMath::Sin(Angle),0);
        const FVector Direction=Unit->GetActorRotation().RotateVector(Local);
        FHitResult Hit;
        const float Reach=GetWorld()->LineTraceSingleByChannel(Hit,Eye,Eye+Direction*FarRange,ECC_Visibility,Params)
            ? FVector::Dist2D(Eye,Hit.ImpactPoint) : FarRange;
        const FVector End=Local*Reach;
        Vertices.Add(End);
        UV.Add(FVector2D(End.X,End.Y));
        if (I>0) Indices.Append({0,I,I+1});
    }
    CreateMeshSection_LinearColor(0,Vertices,Indices,{},UV,{},{},false);
}

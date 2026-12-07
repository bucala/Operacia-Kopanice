#include "RealTime/OKCollapseDust.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"

AOKCollapseDust::AOKCollapseDust()
{
    PrimaryActorTick.bCanEverTick=true;
    InitialLifeSpan=3.9f;
    Tags.Add(TEXT("CollapseDust"));
    Card=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dust"));
    SetRootComponent(Card);
    Card->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Card->SetCanEverAffectNavigation(false);
    Card->SetCastShadow(false);
}
void AOKCollapseDust::BeginPlay()
{
    Super::BeginPlay();
    Card->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Kopanice/WinterGround/M_CollapseDust.M_CollapseDust"));
    if (!ensure(Base)) { Destroy(); return; }
    Dust=Card->CreateDynamicMaterialInstance(0,Base);
    Card->SetWorldScale3D(FVector(4.5,3.5,1));
    Tick(0);
}
void AOKCollapseDust::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Age+=DeltaSeconds;
    if (Dust) Dust->SetScalarParameterValue(TEXT("Age"),Age);
    if (auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0))
    {
        const FRotationMatrix View(Camera->GetCameraRotation());
        Card->SetWorldRotation(FRotationMatrix::MakeFromXY(View.GetUnitAxis(EAxis::Y),View.GetUnitAxis(EAxis::Z)).Rotator());
    }
}

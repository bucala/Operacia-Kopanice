#include "RealTime/OKRTGameMode.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

void AOKRTGameMode::DressScene()
{
    TArray<FBox> Cabins, Occupied;
    for (TActorIterator<AStaticMeshActor> It(GetWorld());It;++It)
    {
        const UStaticMesh* Mesh=It->GetStaticMeshComponent()->GetStaticMesh();
        if (!Mesh) continue;
        const FBox Bounds=It->GetStaticMeshComponent()->Bounds.GetBox();
        if (Mesh->GetName().Contains(TEXT("Cabin"))) Cabins.Add(Bounds);
        else if (Mesh->GetFName()==TEXT("SM_OK_SupplyCrate") || Mesh->GetFName()==TEXT("SM_OK_CommandVan") ||
            Mesh->GetFName()==TEXT("SM_OK_Car")) Occupied.Add(Bounds);
    }
    for (const FBox& Cabin:Cabins)
    {
        Occupied.Add(Cabin);
        // Keep a clear approach along the centre of each facade, including rotated huts.
        const FVector C=Cabin.GetCenter(), E=Cabin.GetExtent();
        Occupied.Add(FBox::BuildAABB(C,FVector(90,E.Y+170,100)));
        Occupied.Add(FBox::BuildAABB(C,FVector(E.X+170,90,100)));
    }
    auto Reserved=[this](FVector P)
    {
        const auto Bounds=TacticalBounds();
        if (!Bounds.IsInside(FVector2D(P))) return true;
        if (MissionId==0 && P.X>920 && P.X<1240) return true;
        for (const FVector Goal:{TNTLocation,DetonatorLocation,HideLocation,ExitLocation,Mission().Spawn})
            if (FVector::Dist2D(P,Goal)<200) return true;
        for (const auto& Guard:Mission().Guards)
        {
            FVector Previous=Guard.Spawn;
            for (const auto& Stop:Guard.Route)
            {
                if (FMath::PointDistToSegment(P,Previous,Stop.Location)<170) return true;
                Previous=Stop.Location;
            }
        }
        return false;
    };
    int32 Instances=0;
    auto Cluster=[&](const TCHAR* Path,float Width,int32 PerCabin,int32 Seed)
    {
        auto* Asset=LoadObject<UStaticMesh>(nullptr,Path); if (!Asset) return;
        auto* Owner=GetWorld()->SpawnActor<AActor>();
        auto* Mesh=NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
        Owner->SetRootComponent(Mesh); Owner->AddInstanceComponent(Mesh);
        Mesh->SetStaticMesh(Asset); Mesh->SetCollisionProfileName(TEXT("NoCollision"));
        Mesh->SetReceivesDecals(false); Mesh->SetCanEverAffectNavigation(false); Mesh->RegisterComponent();
        Owner->Tags.Add(TEXT("AtmosphericDressing"));
        FRandomStream Random(Seed+MissionId);
        const FBox Local=Asset->GetBoundingBox(); const FVector Extent=Local.GetSize();
        for (const FBox& Cabin:Cabins) for (int32 I=0;I<PerCabin;++I)
        {
            const FVector2D Size(Cabin.GetSize());
            const double Gap=Random.FRandRange(65,125);
            const double Along=Random.FRandRange(-.45f,.45f);
            const double Side=(I%4<2 ? -1. : 1.);
            const FVector2D Offset=I%2 ? FVector2D(Side*(Size.X*.5+Gap),Along*Size.Y) :
                FVector2D(Along*Size.X,Side*(Size.Y*.5+Gap));
            FVector P=Cabin.GetCenter()+FVector(Offset.X,Offset.Y,0);
            P.Z=-8.;
            if (Reserved(P)) continue;
            const float Scale=Width/FMath::Max(Extent.X,Extent.Y)*Random.FRandRange(.8f,1.15f);
            const double Radius=.5*FVector2D(Extent).Size()*Scale;
            const FBox Area=FBox::BuildAABB(P,FVector(Radius,Radius,100));
            if (Occupied.ContainsByPredicate([&Area](const FBox& Other){return Other.IntersectXY(Area);})) continue;
            Occupied.Add(Area);
            const FQuat Rotation(FVector::UpVector,Random.FRandRange(0,2*PI));
            const FVector Pivot(Local.GetCenter().X,Local.GetCenter().Y,Local.Min.Z);
            Mesh->AddInstance(FTransform(Rotation,P-Rotation.RotateVector(Pivot*Scale),FVector(Scale)));
            ++Instances;
        }
    };
    // Small perimeter dressing stays non-blocking. Gameplay cover remains owned
    // by the existing tested collision proxies and foliage-cover volumes.
    Cluster(TEXT("/Game/Kopanice/Supplied/Forest/SM_OK_SnowShrub.SM_OK_SnowShrub"),90,10,337);
    Cluster(TEXT("/Game/Kopanice/Supplied/Forest/SM_OK_ForestRock.SM_OK_ForestRock"),100,4,619);
    Cluster(TEXT("/Game/Kopanice/WinterGround/SM_OK_SupplyCrate.SM_OK_SupplyCrate"),65,3,853);
    UE_LOG(LogTemp,Display,TEXT("OK_RT_DRESSING: cabins=%d instances=%d collision=visual-only"),Cabins.Num(),Instances);
}

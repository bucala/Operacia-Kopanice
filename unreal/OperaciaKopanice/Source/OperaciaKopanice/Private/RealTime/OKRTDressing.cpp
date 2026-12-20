#include "RealTime/OKRTGameMode.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
#include "OKVillageHeights.inl"

double VillageGround(const FVector& P)
{
    const double X=FMath::Clamp((P.X+1320.)/120.,0.,38.);
    const double Y=FMath::Clamp((P.Y+1320.)/120.,0.,20.);
    const int32 I=FMath::Min(37,int32(X)), J=FMath::Min(19,int32(Y));
    auto Row=[&](int32 R)
    {
        return FMath::Lerp(double(VillageHeights[R][I]),double(VillageHeights[R][I+1]),X-I);
    };
    return FMath::Lerp(Row(J),Row(J+1),Y-J);
}

double PatrolDistance(FVector P,const FOKRTMission& Mission)
{
    P.Z=0;
    double Distance=1.e6;
    for (const auto& Guard:Mission.Guards)
    {
        FVector From(Guard.Spawn.X,Guard.Spawn.Y,0);
        Distance=FMath::Min(Distance,FVector::Dist2D(P,From));
        for (const auto& Stop:Guard.Route)
        {
            const FVector To(Stop.Location.X,Stop.Location.Y,0);
            Distance=FMath::Min(Distance,FMath::PointDistToSegment(P,From,To));
            From=To;
        }
    }
    return Distance;
}

// Sample a rounded wall perimeter. Both ends of the bank roll below the snow.
// The mesh is batched once per map and never participates in navigation or traces.
void BuildSnowBanks(UWorld* World,const TArray<FBox>& Cabins,bool Village,const FOKRTMission& Mission)
{
    if (Cabins.IsEmpty()) return;
    auto* Snow=LoadObject<UMaterialInterface>(nullptr,Village ?
        TEXT("/Game/Kopanice/WinterGround/M_Snow.M_Snow") :
        TEXT("/Game/Kopanice/WinterGround/M_ForestSnow.M_ForestSnow"));
    if (!Snow) return;
    TArray<FVector> Points,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Faces;
    constexpr int32 Steps=40, Row=Steps+1;
    for (const FBox& Box:Cabins)
    {
        const FVector C=Box.GetCenter(), E=Box.GetExtent();
        const int32 Start=Points.Num();
        for (int32 J=0;J<Row;++J) for (int32 I=0;I<Row;++I)
        {
            const double X=(2.*I/Steps-1.)*(E.X+135);
            const double Y=(2.*J/Steps-1.)*(E.Y+135);
            FVector P(C.X+X,C.Y+Y,0);
            const double U=FMath::Abs(X)-E.X+72, V=FMath::Abs(Y)-E.Y+72;
            const double Wall=FMath::Min(0.,FMath::Max(U,V))+
                FVector2D(FMath::Max(U,0.),FMath::Max(V,0.)).Size()-52.;
            const FVector2D XY(P);
            const double Wind=FMath::PerlinNoise2D(XY*.009);
            const double Ripple=FMath::PerlinNoise2D(XY*.027);
            const double Distance=Wall+Wind*29+Ripple*9;
            const double Door=FMath::SmoothStep(76.,153.,FMath::Min(FMath::Abs(X),FMath::Abs(Y)));
            const double Crest=FMath::SmoothStep(-104.,-16.,Distance)*(1.-FMath::SmoothStep(-16.,112.,Distance));
            // Keep the ground-level sight overlay clear along patrol routes.
            const double Clearance=FMath::SmoothStep(85.,150.,PatrolDistance(P,Mission));
            P.Z=(Village ? VillageGround(P) : -8.)-9.+Clearance*Door*Crest*(40.+Wind*22+Ripple*7);
            Points.Add(P);
        }
        for (int32 J=0;J<Row;++J) for (int32 I=0;I<Row;++I)
        {
            const int32 K=Start+J*Row+I;
            const FVector DX=Points[K+(I<Steps)]-Points[K-(I>0)];
            const FVector DY=Points[K+(J<Steps)*Row]-Points[K-(J>0)*Row];
            Normals.Add(FVector::CrossProduct(DX,DY).GetSafeNormal());
            Tangents.Emplace(DX.GetSafeNormal(),false);
            if (I<Steps && J<Steps) Faces.Append({K,K+Row,K+1,K+1,K+Row,K+Row+1});
        }
    }
    auto* Owner=World->SpawnActor<AActor>();
    auto* Banks=NewObject<UProceduralMeshComponent>(Owner);
    Owner->SetRootComponent(Banks);
    Owner->AddInstanceComponent(Banks);
    Owner->Tags.Add(TEXT("CabinSnowBanks"));
    Banks->SetCollisionProfileName(TEXT("NoCollision"));
    Banks->SetCanEverAffectNavigation(false);
    Banks->SetMaterial(0,Snow);
    Banks->CreateMeshSection_LinearColor(0,Points,Faces,Normals,{},{},Tangents,false);
    Banks->RegisterComponent();
}
}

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
    BuildSnowBanks(GetWorld(),Cabins,MissionId==0,Mission());
    for (const FBox& Cabin:Cabins)
    {
        Occupied.Add(Cabin);
        // Keep a clear approach along the centre of each facade, including rotated huts.
        const FVector C=Cabin.GetCenter(), E=Cabin.GetExtent();
        Occupied.Add(FBox::BuildAABB(C,FVector(90,E.Y+170,100)));
        Occupied.Add(FBox::BuildAABB(C,FVector(E.X+170,90,100)));
    }
    auto Reserved=[this](FVector P,bool LowShrub)
    {
        const auto Bounds=TacticalBounds();
        if (!(LowShrub && MissionId==0) && !Bounds.IsInside(FVector2D(P))) return true;
        if (MissionId==0 && P.X>920 && P.X<1240) return true;
        for (const FVector Goal:{TNTLocation,DetonatorLocation,HideLocation,ExitLocation,Mission().Spawn})
            if (FVector::Dist2D(P,Goal)<200) return true;
        return PatrolDistance(P,Mission())<170.;
    };
    int32 Instances=0;
    auto Cluster=[&](const TCHAR* Path,float Width,int32 PerCabin,int32 Seed,bool LowShrub=false)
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
            const double Gap=LowShrub ? Random.FRandRange(38,90) : Random.FRandRange(65,125);
            const double Along=Random.FRandRange(-.45f,.45f);
            const double Side=(I%4<2 ? -1. : 1.);
            const FVector2D Offset=I%2 ? FVector2D(Side*(Size.X*.5+Gap),Along*Size.Y) :
                FVector2D(Along*Size.X,Side*(Size.Y*.5+Gap));
            FVector P=Cabin.GetCenter()+FVector(Offset.X,Offset.Y,0);
            P.Z=(MissionId==0 ? VillageGround(P) : -8.)-(LowShrub ? 7. : 0.);
            if (Reserved(P,LowShrub)) continue;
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
    Cluster(TEXT("/Game/Kopanice/Supplied/Forest/SM_OK_SnowShrub.SM_OK_SnowShrub"),55,24,1543,true);
    UE_LOG(LogTemp,Display,TEXT("OK_RT_DRESSING: cabins=%d instances=%d collision=visual-only"),Cabins.Num(),Instances);
}

#include "Environment/OKWinterEnvironmentActor.h"
#include "Demo/OKObjectLayout.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

bool AOKWinterEnvironmentActor::BuildEnvironment()
{
    auto* Ground=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/WinterGround/SM_OK_WinterGround.SM_OK_WinterGround"));
    auto* Cobbles=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/WinterGround/SM_OK_WinterCobbles.SM_OK_WinterCobbles"));
    const bool bContinuousTerrain=Ground && Cobbles;
    if (!bContinuousTerrain)
    {
        Mesh(FVector(900,720,-75),FVector(23,19,.8),FLinearColor(.48f,.56f,.60f));
        UE_LOG(LogTemp,Warning,TEXT("OK_ENVIRONMENT: winter ground assets missing; using blockout"));
        return false;
    }
    auto Place=[this](UStaticMesh* Asset,FVector Location,FRotator Rotation,float Scale)
    {
        auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(Location,Rotation);
        auto* Component=Actor->GetStaticMeshComponent();
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetStaticMesh(Asset);
        Component->SetReceivesDecals(Asset->GetFName()==TEXT("SM_OK_WinterGround"));
        Component->SetCollisionProfileName(TEXT("NoCollision"));
        Component->SetCanEverAffectNavigation(false);
        Actor->SetActorScale3D(FVector(Scale));
        return Actor;
    };
    Place(Ground,FVector::ZeroVector,FRotator::ZeroRotator,1);
    Place(Cobbles,FVector::ZeroVector,FRotator::ZeroRotator,1);
    auto* BackdropPlane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Snow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Kopanice/WinterGround/M_Snow.M_Snow"));
    if (BackdropPlane && Snow)
    {
        // Distant snow fills tall views; it stays below the carved river and has no gameplay role.
        auto* Backdrop=Place(BackdropPlane,FVector(900,720,-200),FRotator::ZeroRotator,3000.f);
        Backdrop->GetStaticMeshComponent()->SetMaterial(0,Snow);
        Backdrop->GetStaticMeshComponent()->SetCastShadow(false);
        Backdrop->Tags.Add(TEXT("WinterBackdrop"));
    }
    if (auto* Paths=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/WinterGround/SM_OK_WoodenPaths.SM_OK_WoodenPaths")))
        Place(Paths,FVector::ZeroVector,FRotator::ZeroRotator,1)->Tags.Add(TEXT("ReferenceWoodenPaths"));
    if (auto* Cabin=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/Cabin/SM_OK_Cabin.SM_OK_Cabin")))
    {
        // Background buildings do not introduce new tactical cover or block walkable cells.
        const float Scale=OKLayout::UniformScale(OKLayout::EObject::Cabin,330.f,330.f);
        auto* Alternate=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/CabinAlt/SM_OK_CabinAlt.SM_OK_CabinAlt"));
        int32 Index=0;
        for (const FVector P : {FVector(230,-660,11),FVector(1740,-660,11),
            FVector(-680,360,-10),FVector(2540,320,14)})
        {
            const bool bAlternate=Alternate && (Index==1 || Index==2);
            auto* Asset=bAlternate ? Alternate : Cabin;
            const FVector Bounds=Asset->GetBoundingBox().GetSize();
            const float BuildingScale=bAlternate ? OKLayout::UniformScale(OKLayout::EObject::Cabin,Bounds.X,Bounds.Y) : Scale;
            const double GroundZ=P.Z-(bAlternate ? Bounds.Z*BuildingScale*.19 : 0.);
            const FVector Pivot(P.X,P.Y,GroundZ-Asset->GetBoundingBox().Min.Z*BuildingScale);
            auto* Building=Place(Asset,Pivot,FRotator(0,Index==2 ? 90 : Index==3 ? 180 : 0,0),BuildingScale);
            Building->Tags.Add(TEXT("Cabin4x4"));
            if (bAlternate) Building->Tags.Add(TEXT("SuppliedCabinAlt"));
            ++Index;
        }
    }
    const FVector Trees[]={
        {-370,-360,8},{-730,-50,10},{-550,700,8},{-710,1000,16},{-520,1590,10},
        {30,-760,24},{570,-820,24},{840,-620,16},{1300,-700,18},{2090,-620,24},
        {2260,-130,12},{2520,730,18},{2250,1150,14},{2550,1510,28},
        {-960,270,20},{-990,1250,22},{2740,180,26},{2920,1130,30}};
    auto ClearOfBuildings=[](FVector P)
    {
        if (FMath::Abs(P.X-2640)<610 && FMath::Abs(P.Y-1510)<360) return false;
        for (const FVector B : {FVector(230,-660,0),FVector(1740,-660,0),
            FVector(-680,360,0),FVector(2540,320,0)})
            if (FMath::Abs(P.X-B.X)<500 && FMath::Abs(P.Y-B.Y)<500) return false;
        return true;
    };
    for (int32 I=0; I<UE_ARRAY_COUNT(Trees); ++I)
        if (ClearOfBuildings(Trees[I])) BuildWinterTree(Trees[I],100+I,510.f+(I%4)*35.f);
    // A second, staggered background row adds depth while leaving the board unobstructed.
    for (int32 I=0; I<10; ++I)
        BuildWinterTree(FVector(-1050+I*370,-1400-(I%3)*100,24),150+I,580.f+(I%3)*40.f);
    for (int32 I=0;I<24;++I)
    {
        const float X=I<12 ? -1400.f-(I%3)*105.f : 3020.f+(I%3)*105.f;
        const float Y=-850.f+(I%12)*235.f+FMath::Sin(I*2.4f)*90.f;
        if (ClearOfBuildings(FVector(X,Y,24))) BuildWinterTree(FVector(X,Y,24),220+I,530.f+(I%5)*37.f);
    }
    if (auto* Van=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/CommandVan/SM_OK_CommandVan.SM_OK_CommandVan")))
    {
        const FVector Size=Van->GetBoundingBox().GetSize();
        auto* Vehicle=Place(Van,FVector(2640,1510,12),FRotator(0,90,0),
            OKLayout::UniformScale(OKLayout::EObject::Truck,Size.Y,Size.X));
        Vehicle->Tags.Add(TEXT("SuppliedCommandVan"));
    }
    if (auto* Crate=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/WinterGround/SM_OK_SupplyCrate.SM_OK_SupplyCrate")))
    {
        // Snow elevations sampled from WinterGround. Stack from the actual lid height.
        const FVector Supplies[]={{-250,70,-2},{-250,135,-6},{490,-200,1},{565,-200,2},
            {2180,640,7},{2180,710,10},{2320,1180,12},{2390,1195,12},
            {-400,1000,16},{-420,1080,13},{550,-1000,5}};
        const FBox Box=Crate->GetBoundingBox();
        for (int32 I=0;I<UE_ARRAY_COUNT(Supplies);++I)
        {
            const FVector Pivot=Supplies[I]-FVector(0,0,Box.Min.Z+1);
            Place(Crate,Pivot,FRotator(0,(I%3)*8,0),1)->Tags.Add(TEXT("ReferenceSupplies"));
            if (I==5)
                Place(Crate,Pivot+FVector(0,0,Box.GetSize().Z),FRotator(0,13,0),1)->Tags.Add(TEXT("ReferenceSupplies"));
        }
    }
    if (auto* Shrub=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/Forest/SM_OK_SnowShrub.SM_OK_SnowShrub")))
    {
        for (int32 I=0; I<UE_ARRAY_COUNT(Trees); ++I)
            if (ClearOfBuildings(Trees[I]))
                Place(Shrub,Trees[I]+FVector(90,-80,-5),FRotator(0,I*47,0),.65f+(I%3)*.13f);
    }
    if (auto* Rock=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/Forest/SM_OK_ForestRock.SM_OK_ForestRock")))
    {
        const FVector Rocks[]={{-320,230,-4},{-430,1180,0},{2100,80,4},{2040,1300,2},
            {890,-320,0},{1220,1890,-5},{-960,570,12}};
        for (int32 I=0; I<UE_ARRAY_COUNT(Rocks); ++I)
            Place(Rock,Rocks[I],FRotator(0,I*73,0),.65f+(I%3)*.2f);
        // Keep small shore rocks inside the blocked river column and clear all crossings.
        FRandomStream Shore(1944);
        for (const FVector2D Cluster : {FVector2D(-1,34),FVector2D(1,159),FVector2D(-1,362),
            FVector2D(1,482),FVector2D(1,963),FVector2D(-1,1100),FVector2D(1,1360),FVector2D(-1,1460)})
        {
            const int32 Count=Shore.RandRange(2,4);
            for (int32 I=0; I<Count; ++I)
            {
                const double X=1080+Cluster.X*Shore.FRandRange(68.f,89.f);
                const double Y=Cluster.Y+I*22+Shore.FRandRange(-9.f,9.f);
                const float Scale=I==0 ? Shore.FRandRange(.21f,.31f) : Shore.FRandRange(.09f,.18f);
                const float Yaw=Shore.FRandRange(0.f,360.f);
                Place(Rock,FVector(X,Y,-39),FRotator(0,Yaw,0),Scale);
            }
        }
        for (int32 I=0;I<20;++I)
        {
            const float Y=I<10 ? -240.f-I*180.f : 1700.f+(I-10)*180.f;
            const float Exterior=FMath::Clamp(FMath::Max(-90.f-Y,Y-1530.f)/600.f,0.f,1.f);
            const float X=1080+Exterior*230*FMath::Sin(Y*.0025f);
            Place(Rock,FVector(X+(I%2 ? 92 : -92),Y,-16),FRotator(0,I*73,0),.28f+(I%3)*.07f);
        }
    }
    // Split-rail fencing frames the settlement without enclosing the playable board.
    for (int32 I=0; I<7; ++I)
    {
        const FVector P(-300+I*115,-225,0);
        Mesh(P+FVector(0,0,45),FVector(.10,.10,.95),FLinearColor(.18f,.16f,.13f));
        if (I<6)
            for (float Z : {35.f,65.f})
                Mesh(P+FVector(57,0,Z),FVector(1.16,.07,.09),FLinearColor(.23f,.21f,.18f));
    }
    UE_LOG(LogTemp,Display,TEXT("OK_ENVIRONMENT: continuous snow, cobbles and settlement loaded"));
    return true;
}


#include "Materials/MaterialInstanceDynamic.h"

AOKWinterEnvironmentActor::AOKWinterEnvironmentActor()
{
    Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    Sphere=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    ShapeMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}
AStaticMeshActor* AOKWinterEnvironmentActor::Mesh(FVector Location, FVector Scale, FLinearColor Color, UStaticMesh* Asset)
{
    auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(Location,FRotator::ZeroRotator);
    auto* Component=Actor->GetStaticMeshComponent();
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetStaticMesh(Asset ? Asset : Cube.Get());
    Component->SetCollisionProfileName(TEXT("NoCollision"));
    Component->SetCanEverAffectNavigation(false);
    Component->SetMaterial(0,ShapeMaterial);
    Actor->SetActorScale3D(Scale);
    if (auto* Material=Component->CreateDynamicMaterialInstance(0))
        Material->SetVectorParameterValue(TEXT("Color"),Color);
    return Actor;
}

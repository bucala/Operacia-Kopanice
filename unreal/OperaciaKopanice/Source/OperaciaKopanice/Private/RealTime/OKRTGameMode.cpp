#include "RealTime/OKRTGameMode.h"
#include "RealTime/OKRTSaveGame.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
#include "RealTime/OKRTUnit.h"
#include "RealTime/OKRTGuardController.h"
#include "RealTime/OKRTVisionComponent.h"
#include "RealTime/OKRTNavBoundsVolume.h"
#include "RealTime/OKRTPlayerController.h"
#include "RealTime/OKRTHUD.h"
#include "Environment/OKWinterEnvironmentActor.h"
#include "Demo/OKObjectLayout.h"
#include "Navigation/OKViaductActor.h"
#include "Navigation/OKDynamicNavObstacleComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "RealTime/OKCollapseDust.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/TextureCube.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Perception/AISense_Hearing.h"
#include "Kismet/GameplayStatics.h"
#include "Scalability.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"

AOKRTGameMode::AOKRTGameMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bTickEvenWhenPaused=true;
    DefaultPawnClass=nullptr;
    PlayerControllerClass=AOKRTPlayerController::StaticClass();
    HUDClass=AOKRTHUD::StaticClass();
    PreviewSpline=CreateDefaultSubobject<USplineComponent>(TEXT("NavigationPreview"));
    SetRootComponent(PreviewSpline);
    PreviewSpline->SetCollisionProfileName(TEXT("NoCollision"));
    PreviewSpline->SetCanEverAffectNavigation(false);
}
AStaticMeshActor* AOKRTGameMode::Place(const TCHAR* Path,FVector Location,float Scale)
{
    auto* Asset=LoadObject<UStaticMesh>(nullptr,Path);
    if (!Asset) { UE_LOG(LogTemp,Error,TEXT("OK_RT_ASSET: missing %s"),Path); return nullptr; }
    auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(Location,FRotator::ZeroRotator);
    auto* Mesh=Actor->GetStaticMeshComponent();
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(Asset);
    // Snow impressions must not project onto wheels, crates or facades.
    Mesh->SetReceivesDecals(Asset->GetFName()==TEXT("Plane") && Scale<3000.f);
    Mesh->SetCollisionProfileName(TEXT("NoCollision"));
    Mesh->SetCanEverAffectNavigation(false);
    Actor->SetActorScale3D(FVector(Scale));
    return Actor;
}
UBoxComponent* AOKRTGameMode::Collider(FVector Center,FVector Extent,FName Tag)
{
    auto* Actor=GetWorld()->SpawnActor<AActor>(Center,FRotator::ZeroRotator);
    auto* Box=NewObject<UBoxComponent>(Actor);
    Actor->SetRootComponent(Box);
    Actor->AddInstanceComponent(Box);
    Box->SetBoxExtent(Extent);
    Box->SetCollisionProfileName(TEXT("BlockAll"));
    Box->SetCanEverAffectNavigation(true);
    Box->RegisterComponent();
    Box->SetWorldLocation(Center);
    Actor->Tags.Add(Tag);
    return Box;
}
void AOKRTGameMode::StartPlay()
{
    Super::StartPlay();
    bMissionSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTMissionSmoke"));
    bCampaignSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTCampaignSmoke"));
    bRealtimeSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTRealtimeSmoke"));
    bModernSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTModernSmoke"));
    bLightingSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTLightingSmoke"));
    bNonlethalSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTNonlethalSmoke"));
    bDistractionSmoke=FParse::Param(FCommandLine::Get(),TEXT("OKRTDistractionSmoke"));
    bSmoke=bDistractionSmoke || bNonlethalSmoke || bLightingSmoke || bModernSmoke || bCampaignSmoke || bMissionSmoke || bRealtimeSmoke || FParse::Param(FCommandLine::Get(),TEXT("OKRTSmoke"));
    const FString Requested=UGameplayStatics::ParseOption(OptionsString,TEXT("Mission"));
    if (Requested.IsEmpty()) FParse::Value(FCommandLine::Get(),TEXT("OKMission="),MissionId);
    else MissionId=FCString::Atoi(*Requested);
    MissionId=FMath::Clamp(MissionId,0,OKMissions::Count-1); PreviewMission=MissionId;
    const auto& Definition=Mission();
    TNTLocation=Definition.Supply; DetonatorLocation=Definition.Target;
    ExitLocation=Definition.Exit; HideLocation=Definition.Hide;
    bFrontEnd=!bSmoke && !UGameplayStatics::HasOption(OptionsString,TEXT("Deploy")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("OKQuickStart"));
    SmokeStarted=StageStarted=FPlatformTime::Seconds();
    if (!bSmoke) LoadPreferences();
    BuildScene();
    DressScene();
#if WITH_EDITOR
    // Imported editor assets may still have pending render-data compilation.
    // Complete it before entering a paused menu or command-planning view.
    FAssetCompilingManager::Get().FinishAllCompilation();
#endif
    if (UGameplayStatics::HasOption(OptionsString,TEXT("QuickLoad")))
    {
        PendingLoad=Cast<UOKRTSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot(),0));
        if (ValidateSnapshot(PendingLoad) && PendingLoad->bBridge) BreakBridge();
        if (bModernSmoke) SmokeStage=100;
        if (bNonlethalSmoke) SmokeStage=100;
        if (bDistractionSmoke) SmokeStage=100;
    }
    if (bCampaignSmoke)
    {
        TogglePause(); ToggleMenu();
        Require(!bTacticalPause && !bMenu && !UGameplayStatics::IsGamePaused(GetWorld()),
            TEXT("startup pause and menu cannot freeze navigation construction"));
    }
    for (AOKRTUnit* Unit:Enemies) Unit->Vision->bConeVisible=bCones;
    Message=TEXT("Infiltrácia začala.");
}
void AOKRTGameMode::LoadPreferences()
{
    const TCHAR* Section=TEXT("OperaciaKopanice.RealTime");
    GConfig->GetBool(Section,TEXT("Cones"),bCones,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("PathPreview"),bPathPreview,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("SteppedCamera"),bSteppedCamera,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("ObjectiveMarkers"),bObjectiveMarkers,GGameUserSettingsIni);
    GConfig->GetBool(Section,TEXT("PartyMarkers"),bPartyMarkers,GGameUserSettingsIni);
    GConfig->GetFloat(Section,TEXT("CameraSensitivity"),CameraSensitivity,GGameUserSettingsIni);
    GConfig->GetInt(Section,TEXT("CompletedMissions"),CompletedMissions,GGameUserSettingsIni);
    CameraSensitivity=FMath::Clamp(CameraSensitivity,.5f,2.f);
    Quality=FMath::Clamp(Quality,0,3);
    Scalability::FQualityLevels Levels;
    Levels.SetFromSingleQualityLevel(Quality);
    Scalability::SetQualityLevels(Levels);
}
void AOKRTGameMode::SavePreferences()
{
    // Integration fixtures must not overwrite the player's preferences.
    if (bSmoke) return;
    const TCHAR* Section=TEXT("OperaciaKopanice.RealTime");
    GConfig->SetBool(Section,TEXT("Cones"),bCones,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("PathPreview"),bPathPreview,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("SteppedCamera"),bSteppedCamera,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("Quality"),Quality,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("ObjectiveMarkers"),bObjectiveMarkers,GGameUserSettingsIni);
    GConfig->SetBool(Section,TEXT("PartyMarkers"),bPartyMarkers,GGameUserSettingsIni);
    GConfig->SetFloat(Section,TEXT("CameraSensitivity"),CameraSensitivity,GGameUserSettingsIni);
    GConfig->SetInt(Section,TEXT("CompletedMissions"),CompletedMissions,GGameUserSettingsIni);
    GConfig->Flush(false,GGameUserSettingsIni);
    if (!bPathPreview) PreviewSpline->ClearSplinePoints();
}
void AOKRTGameMode::ToggleCones()
{
    bCones=!bCones;
    for (AOKRTUnit* Unit:Enemies) Unit->Vision->bConeVisible=bCones;
    SavePreferences();
}
void AOKRTGameMode::CycleQuality()
{
    Quality=(Quality+1)%4;
    Scalability::FQualityLevels Levels;
    Levels.SetFromSingleQualityLevel(Quality);
    Scalability::SetQualityLevels(Levels);
    SavePreferences();
}
void AOKRTGameMode::BuildScene()
{
    const bool bVillage=MissionId==0;
    GetWorld()->SpawnActor<ASkyAtmosphere>();
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1500),FRotator(bVillage ? -46.f : -53.f,-40,0));
    auto* SunComponent=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    SunComponent->SetMobility(EComponentMobility::Movable);
    SunComponent->SetIntensity(bVillage ? 3.40f : 2.85f);
    SunComponent->SetLightColor(FLinearColor(1.f,.975f,.930f));
    SunComponent->SetForwardShadingPriority(1);
    SunComponent->SetLightSourceAngle(2.f);
    SunComponent->SetAtmosphereSunLight(true);
    SunComponent->SetCastShadows(true);
    // CSM fallback for non-VSM quality/platforms; do not disable contact with the ground.
    SunComponent->SetDynamicShadowDistanceMovableLight(FMath::Max(12000.f,Mission().MapSize*1.5f));
    SunComponent->SetDynamicShadowCascades(4);
    auto* Sky=GetWorld()->SpawnActor<ASkyLight>();
    auto* SkyComponent=Sky->GetLightComponent();
    SkyComponent->SetMobility(EComponentMobility::Movable);
    SkyComponent->SetIntensity(bVillage ? 4.0f : 4.35f);
    SkyComponent->SetLightColor(FLinearColor(.86f,.94f,1.f));
    // A specified daylight probe works at low quality and in a paused first frame.
    // It does not depend on realtime sky-capture support or its startup history.
    SkyComponent->SourceType=SLS_SpecifiedCubemap;
    SkyComponent->SetCubemap(LoadObject<UTextureCube>(nullptr,TEXT("/Engine/MapTemplates/Sky/DaylightAmbientCubemap.DaylightAmbientCubemap")));
    SkyComponent->bLowerHemisphereIsBlack=true;
    SkyComponent->SetLowerHemisphereColor(FLinearColor(.63f,.71f,.82f));
    SkyComponent->OcclusionMaxDistance=80.f;
    SkyComponent->SetOcclusionContrast(0.f);
    SkyComponent->SetOcclusionExponent(1.f);
    SkyComponent->SetMinOcclusion(.2f);
    SkyComponent->SetRealTimeCapture(false);
    SkyComponent->RecaptureSky();
    if (auto* Fog=GetWorld()->SpawnActor<AExponentialHeightFog>(FVector(900,720,80),FRotator::ZeroRotator))
    {
        auto* FogComponent=Fog->GetComponent();
        FogComponent->SetFogDensity(bVillage ? .006f : .012f);
        FogComponent->SetFogHeightFalloff(.18f);
        FogComponent->SetFogInscatteringColor(FLinearColor(.72f,.82f,.94f));
        FogComponent->SetDirectionalInscatteringExponent(4.f);
        FogComponent->SetDirectionalInscatteringStartDistance(700.f);
        FogComponent->SetDirectionalInscatteringColor(FLinearColor(.88f,.93f,1.f));
        FogComponent->SetSecondFogDensity(bVillage ? .002f : .003f);
        FogComponent->SetSecondFogHeightFalloff(.08f);
        FogComponent->SetSecondFogHeightOffset(420.f);
        FogComponent->SetVolumetricFog(true);
        FogComponent->SetVolumetricFogExtinctionScale(bVillage ? .15f : .23f);
        FogComponent->SetVolumetricFogScatteringDistribution(.35f);
    }
    if (MissionId==0)
    {
    GetWorld()->SpawnActor<AOKWinterEnvironmentActor>()->BuildEnvironment();
    auto* Cabin=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/Cabin/SM_OK_Cabin.SM_OK_Cabin"));
    if (Cabin)
    {
        constexpr float AuthoredWidth=330.f;
        const float Scale=OKLayout::UniformScale(OKLayout::EObject::Cabin,AuthoredWidth,AuthoredWidth);
        const float Base=Cabin->GetBoundingBox().Min.Z;
        Place(TEXT("/Game/Kopanice/Supplied/Cabin/SM_OK_Cabin.SM_OK_Cabin"),FVector(450,270,-12-Base*Scale),Scale);
    }
    auto* Car=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Kopanice/Supplied/Car/SM_OK_Car.SM_OK_Car"));
    if (Car)
    {
        const auto Size=Car->GetBoundingBox().GetSize();
        Place(TEXT("/Game/Kopanice/Supplied/Car/SM_OK_Car.SM_OK_Car"),FVector(1620,1710,-4),
            OKLayout::UniformScale(OKLayout::EObject::Car,Size.X,Size.Y));
    }
    if (auto* Water=Place(TEXT("/Game/Kopanice/WinterGround/SM_OK_RiverSurface.SM_OK_RiverSurface"),FVector::ZeroVector))
    {
        Water->GetStaticMeshComponent()->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Kopanice/WinterGround/M_Water.M_Water")));
        Water->GetStaticMeshComponent()->SetCastShadow(false);
    }
    // Imported ground has no cooked collision. Separate bank surfaces leave a genuine unwalkable river.
    Collider(FVector(437.5,720,-18),FVector(527.5,810,10),TEXT("WalkableWest"));
    Collider(FVector(1542.5,720,-18),FVector(347.5,810,10),TEXT("WalkableEast"));
    Collider(FVector(450,270,235),FVector(340,340,250),TEXT("CabinCollision"));
    Collider(FVector(600,1440,55),FVector(50,65,63),TEXT("StealthCover"));
    // Two boxes fill the existing cover proxy from the boards to its top at 118 cm.
    const TCHAR* SupplyPath=TEXT("/Game/Kopanice/WinterGround/SM_OK_SupplyCrate.SM_OK_SupplyCrate");
    if (const auto* Supply=LoadObject<UStaticMesh>(nullptr,SupplyPath))
    {
        const FBox Box=Supply->GetBoundingBox();
        double BaseZ=-5.;
        for (float Scale : {1.65f,1.05f})
        {
            Place(SupplyPath,FVector(600,1440,BaseZ-Box.Min.Z*Scale),Scale);
            BaseZ+=Box.GetSize().Z*Scale;
        }
    }
    // The supplied deck has a surface pivot. Its abutment overlaps rest on the
    // existing banks; the unchanged river-gap proxy owns crossing and sabotage.
    BridgeFloor=Collider(FVector(1080,720,-18),FVector(140,110,10),TEXT("WalkableBridge"));
    Bridge=GetWorld()->SpawnActor<AOKViaductActor>(FVector(1080,720,-8),FRotator::ZeroRotator);
    if (!Bridge->BuildSuppliedModel())
    {
        Bridge->BuildDemoModel();
        Bridge->SetActorLocation(FVector(1080,720,0));
        Bridge->IntactSpan->SetRelativeScale3D(FVector(2.6,1.5,.22));
        BridgeFloor->SetWorldLocation(FVector(1080,720,0));
        BridgeFloor->SetBoxExtent(FVector(140,110,11));
    }
    TArray<UStaticMeshComponent*> Parts; Bridge->GetComponents(Parts);
    for (auto* Part:Parts) { Part->SetCollisionProfileName(TEXT("NoCollision")); Part->SetCanEverAffectNavigation(false); }
    Bridge->GapBlocker->SetBoxExtent(FVector(140,110,150));
    TNTMarker=Place(TEXT("/Game/Kopanice/WinterGround/SM_OK_SupplyCrate.SM_OK_SupplyCrate"),TNTLocation+FVector(0,0,14));
    SpawnMissionUnit(Mission().Spawn,false,0,{});
    SpawnMissionUnit(Mission().Spawn+FVector(180,0,0),false,0,{});
    for (const auto& Guard:Mission().Guards)
        SpawnMissionUnit(Guard.Spawn,true,Guard.FacingYaw,Guard.Route,Guard.Duty);
    Select(0);
    }
    else BuildAdditionalMission();
    Camera=GetWorld()->SpawnActor<ACameraActor>();
    auto* Lens=Camera->GetCameraComponent();
    Lens->SetFieldOfView(60); Lens->bConstrainAspectRatio=false;
    Lens->bOverrideAspectRatioAxisConstraint=true;
    Lens->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
    Lens->PostProcessSettings.bOverride_AutoExposureBias=true;
    Lens->PostProcessSettings.AutoExposureBias=MissionId==0 ? -.56f : -.49f;
    // Stable tactical exposure: orbiting from snow to a dark wall must not pump
    // exposure or retain an adapted dark frame when the simulation is paused.
    Lens->PostProcessSettings.bOverride_AutoExposureMethod=true;
    Lens->PostProcessSettings.AutoExposureMethod=AEM_Manual;
    Lens->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Lens->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionIntensity=true;
    Lens->PostProcessSettings.AmbientOcclusionIntensity=.2f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionRadius=true;
    Lens->PostProcessSettings.AmbientOcclusionRadius=35.f;
    Lens->PostProcessSettings.bOverride_AmbientOcclusionRadiusInWS=true;
    Lens->PostProcessSettings.AmbientOcclusionRadiusInWS=true;
    Lens->PostProcessSettings.bOverride_ColorSaturation=true;
    Lens->PostProcessSettings.ColorSaturation=FVector4(.98f,1.f,1.f,1.f);
    Lens->PostProcessSettings.bOverride_ColorContrast=true;
    Lens->PostProcessSettings.ColorContrast=FVector4(1.f,1.f,1.f,1.f);
    Lens->PostProcessSettings.bOverride_ColorGamma=true;
    Lens->PostProcessSettings.ColorGamma=FVector4(1.025f,1.025f,1.018f,1.f);
    Lens->PostProcessSettings.bOverride_ColorGainShadows=true;
    Lens->PostProcessSettings.ColorGainShadows=FVector4(.98f,1.01f,1.055f,1.f);
    Lens->PostProcessSettings.bOverride_BloomIntensity=true;
    Lens->PostProcessSettings.BloomIntensity=.1f;
    // Camera orbit and zoom are allowed while tactical pause is active. Do not
    // leave a stale camera-velocity blur in the paused render history.
    Lens->PostProcessSettings.bOverride_MotionBlurAmount=true;
    Lens->PostProcessSettings.MotionBlurAmount=0.f;
    Lens->PostProcessSettings.bOverride_MotionBlurMax=true;
    Lens->PostProcessSettings.MotionBlurMax=0.f;
    UpdateCamera();
    GetWorld()->GetFirstPlayerController()->SetViewTarget(Camera);
    const FVector NavCenter=MissionId==0 ? FVector(900,720,0) : FVector(Mission().MapSize/2,Mission().MapSize/2,0);
    auto* Bounds=GetWorld()->SpawnActor<AOKRTNavBoundsVolume>(NavCenter,FRotator::ZeroRotator);
    if (MissionId!=0) Bounds->Bounds->SetBoxExtent(FVector(Mission().MapSize/2+100,Mission().MapSize/2+100,500));
    if (auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
    { Nav->OnNavigationBoundsUpdated(Bounds); Nav->Build(); }
}
void AOKRTGameMode::Select(int32 Index,bool Append)
{
    if (bMenu || bWon || bLost || !Party.IsValidIndex(Index) || !Party[Index]->IsAlive()) return;
    if (!Append) for (AOKRTUnit* Unit:Party) Unit->Select(false);
    Party[Index]->Select(true); ActiveMember=Index;
    PreviewSpline->ClearSplinePoints();
}
void AOKRTGameMode::SelectAll()
{
    if (bMenu || bWon || bLost) return;
    for (AOKRTUnit* Unit:Party) Unit->Select(Unit->IsAlive());
    if (!Party.IsValidIndex(ActiveMember) || !Party[ActiveMember]->IsAlive())
        for (int32 I=0;I<Party.Num();++I) if (Party[I]->IsAlive()) { ActiveMember=I; break; }
}
void AOKRTGameMode::ToggleSelection(int32 Index)
{
    if (bMenu || bWon || bLost || !Party.IsValidIndex(Index) || !Party[Index]->IsAlive()) return;
    if (!Party[Index]->IsSelected()) { Select(Index,true); return; }
    Party[Index]->Select(false);
    if (ActiveMember==Index)
        for (int32 I=0;I<Party.Num();++I)
            if (Party[I]->IsAlive() && Party[I]->IsSelected()) { ActiveMember=I; break; }
    PreviewSpline->ClearSplinePoints();
}
bool AOKRTGameMode::Command(FOKRTOrder Order,bool Append)
{
    if (bMenu || bWon || bLost) return false;
    int32 Accepted=0,Requested=0;
    FString Failure,AcceptedName;
    const bool Group=Order.Kind==EOKOrder::Move || Order.Kind==EOKOrder::Stance;
    for (AOKRTUnit* Unit:Party)
        if (Unit->IsSelected() && Unit->IsAlive() && (Group || (Party.IsValidIndex(ActiveMember) && Party[ActiveMember]==Unit)))
        {
            ++Requested;
            const auto Individual=IndividualOrder(Order,Unit);
            const bool Promoted=!bCommandMode && Order.Kind==EOKOrder::Move && Order.bRunToDestination &&
                (Append || bTacticalPause || Unit->QueueSize()==1) && Unit->PromoteLastMoveToRun(Individual.Location);
            if (Promoted || (bCommandMode ? StagePlan(Unit,Individual) : Unit->Submit(Individual,Append))) { ++Accepted; AcceptedName=Unit->DisplayName; }
            else if (Failure.IsEmpty()) Failure=Unit->DisplayName+TEXT(": ")+Message;
        }
    const FVector Target=Order.Target.IsValid() ? Order.Target->Feet() : Order.Location;
    const bool WorldTarget=Order.Kind==EOKOrder::Move || Order.Kind==EOKOrder::Distract || Order.Target.IsValid() ||
        (Order.Kind==EOKOrder::Interact && Order.bApproachInteraction);
    CommandFeedback={Target,Order.Kind,Accepted,Requested,FPlatformTime::Seconds(),WorldTarget};
    if (Requested==0) Message=TEXT("Vyber dostupnú postavu.");
    else if (Accepted==Requested) Message=Requested>1 ? FString::Printf(TEXT("Rozkaz prijatý: %d/%d."),Accepted,Requested) :
        AcceptedName+TEXT(": rozkaz prijatý.");
    else Message=Accepted>0 ? FString::Printf(TEXT("Prijaté %d/%d. %s"),Accepted,Requested,*Failure) : Failure;
    return Accepted>0;
}
void AOKRTGameMode::TogglePause()
{
    if (bInitialPausePending || bWon || bLost || bMenu) return;
    if (bCommandMode) { ExecutePlan(); return; }
    bTacticalPause=!bTacticalPause;
    UGameplayStatics::SetGamePaused(GetWorld(),bTacticalPause);
    Message=bTacticalPause ? TEXT("Taktická pauza") : TEXT("Príkazy vykonávané.");
}
void AOKRTGameMode::ToggleMenu()
{
    if (bMenu) { MenuBack(); return; }
    OpenMenuPage(EOKMenuPage::Pause);
}
void AOKRTGameMode::OpenMenuPage(EOKMenuPage Page)
{
    if (bInitialPausePending) return;
    bMenu=true; MenuPage=Page; bOptions=Page==EOKMenuPage::Options;
    if (auto* PC=Cast<AOKRTPlayerController>(GetWorld()->GetFirstPlayerController()))
    {
        PC->CancelPointer();
        PC->bArmed=false;
        if (auto* HUD=Cast<AOKRTHUD>(PC->GetHUD())) HUD->ResetMenuFocus();
    }
    PreviewSpline->ClearSplinePoints();
    UGameplayStatics::SetGamePaused(GetWorld(),true);
}
void AOKRTGameMode::MenuBack()
{
    if (MenuPage!=EOKMenuPage::Pause)
    {
        const EOKMenuPage Leaving=MenuPage;
        OpenMenuPage(Leaving==EOKMenuPage::Briefing ? EOKMenuPage::Missions : EOKMenuPage::Pause);
        FName ReturnFocus=NAME_None;
        switch (Leaving)
        {
        case EOKMenuPage::Missions: ReturnFocus=TEXT("Missions"); break;
        case EOKMenuPage::Briefing: ReturnFocus=TEXT("ReadBriefing"); break;
        case EOKMenuPage::Options: ReturnFocus=TEXT("Options"); break;
        case EOKMenuPage::ConfirmRestart: ReturnFocus=TEXT("Restart"); break;
        case EOKMenuPage::ConfirmQuit: ReturnFocus=TEXT("Quit"); break;
        default: break;
        }
        if (const auto* PC=GetWorld()->GetFirstPlayerController())
            if (auto* HUD=Cast<AOKRTHUD>(PC->GetHUD())) HUD->ResetMenuFocus(ReturnFocus);
        return;
    }
    if (bFrontEnd || bWon || bLost) return;
    bMenu=false; bOptions=false;
    UGameplayStatics::SetGamePaused(GetWorld(),bMenu || bTacticalPause);
}
void AOKRTGameMode::Restart()
{
    StartMission(MissionId);
}
void AOKRTGameMode::StartMission(int32 Id)
{
    if (Id<0 || Id>=OKMissions::Count) return;
    UGameplayStatics::SetGamePaused(GetWorld(),false);
    UGameplayStatics::OpenLevel(GetWorld(),TEXT("/Engine/Maps/Entry"),true,FString::Printf(TEXT("Mission=%d?Deploy=1"),Id));
}
void AOKRTGameMode::UpdateCamera()
{
    if (!Camera) return;
    const FVector Offset=FRotator(CameraTilt,CameraYaw,0).Vector()*CameraDistance;
    Camera->SetActorLocation(CameraTarget+Offset);
    Camera->SetActorRotation((-Offset).Rotation());
}
void AOKRTGameMode::Orbit(float Yaw,float Tilt,float Zoom)
{
    CameraYaw+=Yaw; CameraTilt=FMath::Clamp(CameraTilt+Tilt,25.f,75.f);
    CameraDistance=FMath::Clamp(CameraDistance+Zoom,1700.f,MissionId==0 ? 6500.f : 14500.f); UpdateCamera();
}
void AOKRTGameMode::Pan(float X,float Y)
{
    const FVector Right=Camera->GetActorRightVector().GetSafeNormal2D();
    const FVector Forward=Camera->GetActorForwardVector().GetSafeNormal2D();
    CameraTarget+=Right*X+Forward*Y;
    CameraTarget.X=FMath::Clamp(CameraTarget.X,-300.,MissionId==0 ? 2200. : double(Mission().MapSize+300));
    CameraTarget.Y=FMath::Clamp(CameraTarget.Y,-300.,MissionId==0 ? 2000. : double(Mission().MapSize+300)); UpdateCamera();
}
void AOKRTGameMode::ResetTacticalCamera()
{
    CameraYaw=58.86f;
    CameraTilt=47.f;
    CameraDistance=MissionId==0 ? 4250.f : 9800.f;
    FocusSelected();
}
void AOKRTGameMode::FocusSelected()
{
    if (Party.IsValidIndex(ActiveMember)) CameraTarget=Party[ActiveMember]->Feet();
    UpdateCamera();
}
void AOKRTGameMode::FocusObjective()
{
    if (bMenu || bWon || bLost) return;
    const auto Stage=OKMissions::Stage(Mission(),WorldState());
    CameraTarget=Stage==EOKObjectiveStage::Extraction ? ExitLocation :
        Stage==EOKObjectiveStage::Supply || Mission().Goal==EOKMissionGoal::Documents ? TNTLocation : DetonatorLocation;
    UpdateCamera();
}
void AOKRTGameMode::Noise(AOKRTUnit* Source,FVector Location,float Loudness,float Range,FName Tag)
{
    UAISense_Hearing::ReportNoiseEvent(GetWorld(),Location,Loudness,Source,Range,Tag);
    NoisePulses.Add({Location,Range,0,Source,Tag});
}
void AOKRTGameMode::Alarm(AOKRTUnit* Target,AOKRTUnit* Source)
{
    Message=TEXT("Poplach!");
    for (AOKRTUnit* Guard:Enemies)
        if (Guard!=Source && FVector::Dist2D(Guard->Feet(),Source->Feet())<1400)
            CastChecked<AOKRTGuardController>(Guard->GetController())->Alert(Target,false);
}
EOKInteraction AOKRTGameMode::FindInteractionAt(FVector PickedLocation,FVector& Destination) const
{
    if (!Party.IsValidIndex(ActiveMember) || !Party[ActiveMember]->IsAlive()) return EOKInteraction::Nearby;
    float Nearest=140.f;
    EOKInteraction Found=EOKInteraction::Nearby;
    auto Candidate=[&](FVector Location,EOKInteraction Kind)
    {
        const float Distance=FVector::Dist2D(PickedLocation,Location);
        if (Distance<Nearest) { Nearest=Distance; Destination=Location; Found=Kind; }
    };
    if (Mission().Goal==EOKMissionGoal::Documents)
    { if (!bObjectiveComplete) Candidate(TNTLocation,EOKInteraction::CollectDocuments); }
    else if (!bHasTNT) Candidate(TNTLocation,EOKInteraction::CollectTNT);
    // Resolve future objectives while planning; prerequisites are checked on arrival.
    if (Mission().Goal==EOKMissionGoal::Bridge && !bBridgeDestroyed) Candidate(DetonatorLocation,EOKInteraction::DetonateBridge);
    if (Mission().Goal==EOKMissionGoal::CommandPost && !bObjectiveComplete) Candidate(DetonatorLocation,EOKInteraction::SabotageCommandPost);
    Candidate(HideLocation,EOKInteraction::HideBody);
    return Found;
}
void AOKRTGameMode::Interact(AOKRTUnit* Unit,EOKInteraction Kind)
{
    if (!Unit || !Unit->IsAlive() || bWon || bLost) return;
    const auto State=WorldState();
    if (OKMissions::CanExecute(Mission(),State,EOKInteraction::CollectDocuments) &&
        (Kind==EOKInteraction::Nearby || Kind==EOKInteraction::CollectDocuments) && FVector::Dist2D(Unit->Feet(),TNTLocation)<140)
    { bObjectiveComplete=true; if (TNTMarker) TNTMarker->SetActorHiddenInGame(true); Message=TEXT("Dokumenty získané. Presuňte celý tím k východu."); return; }
    if (OKMissions::CanExecute(Mission(),State,EOKInteraction::SabotageCommandPost) &&
        (Kind==EOKInteraction::Nearby || Kind==EOKInteraction::SabotageCommandPost) && FVector::Dist2D(Unit->Feet(),DetonatorLocation)<140)
    {
        bObjectiveComplete=true;
        Noise(Unit,DetonatorLocation,1,1600,TEXT("Explosion"));
        Message=TEXT("Veliteľstvo vyradené. Ustupte spolu!"); return;
    }
    if ((Kind==EOKInteraction::Nearby || Kind==EOKInteraction::HideBody) &&
        Unit->CarriedBody.IsValid() && FVector::Dist2D(Unit->Feet(),HideLocation)<170)
    { Unit->DropBody(true); Message=TEXT("Telo ukryté."); return; }
    if ((Kind==EOKInteraction::Nearby || Kind==EOKInteraction::CollectTNT) &&
        OKMissions::CanExecute(Mission(),State,EOKInteraction::CollectTNT) && FVector::Dist2D(Unit->Feet(),TNTLocation)<140)
    { bHasTNT=true; if (TNTMarker) TNTMarker->SetActorHiddenInGame(true); Message=TEXT("TNT získané."); return; }
    if ((Kind==EOKInteraction::Nearby || Kind==EOKInteraction::DetonateBridge) &&
        Mission().Goal==EOKMissionGoal::Bridge && bHasTNT && !bBridgeDestroyed && FVector::Dist2D(Unit->Feet(),DetonatorLocation)<140)
    {
        if (!OKMissions::CanExecute(Mission(),State,EOKInteraction::DetonateBridge))
        { Message=TEXT("Najprv presuňte celý tím na východný breh."); return; }
        BreakBridge();
        // Only a live collapse emits dust. Restoring the wreck uses BreakBridge directly.
        GetWorld()->SpawnActor<AOKCollapseDust>(Bridge->GetActorLocation()+FVector(0,0,110),FRotator::ZeroRotator);
        Noise(Unit,FVector(1080,720,0),1,1600,TEXT("Explosion"));
        Message=TEXT("Most zničený. Ustupte spolu."); return;
    }
    Message=TEXT("Nie je tu dostupná interakcia.");
}
bool AOKRTGameMode::IsCover(FVector Location,float BodyHeight) const
{
    for (const auto& Shrub:FoliageCover)
        if (FVector::DistSquared2D(Location,Shrub.Base)<FMath::Square(Shrub.Radius) &&
            Location.Z>=Shrub.Base.Z-15 && Location.Z+BodyHeight<=Shrub.Base.Z+Shrub.Height) return true;
    for (const FVector Point:CoverLocations)
        if (FMath::Abs(Location.Z-Point.Z)<80 && FVector::Dist2D(Location,Point)<170) return true;
    return MissionId==0 && FMath::Abs(Location.Z)<80 && FVector::Dist2D(Location,FVector(600,1440,0))<170;
}
bool AOKRTGameMode::HasCompletePath(FVector From,FVector To) const
{
    auto* Path=UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),From,To);
    return Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num()>1;
}
void AOKRTGameMode::Preview(FVector Destination)
{
    FOKRTOrder Order; Order.Location=Destination; PreviewOrder(Order);
}
bool AOKRTGameMode::PreviewOrder(const FOKRTOrder& Order,bool Append)
{
    PreviewSpline->ClearSplinePoints(false);
    if (!bPathPreview || bMenu || bWon || bLost || !Party.IsValidIndex(ActiveMember)) return false;
    const auto* Unit=Party[ActiveMember].Get();
    if (!Unit->IsAlive() || !Unit->IsSelected()) return false;
    TArray<FVector> Points; FString Reason;
    if (!Unit->GetOrderPath(IndividualOrder(Order,Unit),!bCommandMode && (Append || bTacticalPause),Points,Reason) || Points.IsEmpty()) return false;
    for (const auto& Point:Points) PreviewSpline->AddSplinePoint(Point+FVector(0,0,8),ESplineCoordinateSpace::World,false);
    PreviewSpline->UpdateSpline();
    return true;
}
int32 AOKRTGameMode::PartyMembersOnSafeBank() const
{
    if (!BridgeFloor) return 0;
    // Mission 1 extracts east: the entire capsule must clear the disappearing span.
    const double SpanEnd=BridgeFloor->Bounds.GetBox().Max.X;
    int32 Count=0;
    for (const AOKRTUnit* Unit:Party)
        if (Unit && Unit->IsAlive() && Unit->Feet().X-Unit->GetCapsuleComponent()->GetScaledCapsuleRadius()>SpanEnd)
            ++Count;
    return Count;
}
FString AOKRTGameMode::Objective() const
{
    if (bLost) return TEXT("Misia zlyhala");
    if (bWon) return TEXT("Misia splnená");
    const auto State=WorldState();
    switch (OKMissions::Stage(Mission(),State))
    {
    case EOKObjectiveStage::Supply: return Mission().Goal==EOKMissionGoal::CommandPost ? TEXT("Získajte TNT pri sklade") : TEXT("Získajte TNT");
    case EOKObjectiveStage::Crossing: return FString::Printf(TEXT("Prejdite most: %d/%d v bezpečí"),State.SafeBankCount,State.PartyCount);
    case EOKObjectiveStage::Target: return Mission().Goal==EOKMissionGoal::Documents ? TEXT("Získajte dokumenty z tábora") :
        Mission().Goal==EOKMissionGoal::CommandPost ? TEXT("Vyraďte veliteľstvo") : TEXT("Aktivujte detonátor");
    default: return TEXT("Dosiahnite východ s celým tímom");
    }
}
FOKRTMissionState AOKRTGameMode::WorldState() const
{
    FOKRTMissionState State;
    State.bSupplies=bHasTNT;
    State.bTargetComplete=Mission().Goal==EOKMissionGoal::Bridge ? bBridgeDestroyed : bObjectiveComplete;
    State.PartyCount=Party.Num(); State.SafeBankCount=PartyMembersOnSafeBank();
    for (const AOKRTUnit* Unit:Party)
        if (Unit && Unit->IsAlive())
        {
            ++State.AliveCount;
            if (FVector::Dist2D(Unit->Feet(),ExitLocation)<160) ++State.ExitedCount;
        }
    return State;
}
void AOKRTGameMode::Tick(float Delta)
{
    Super::Tick(Delta);
    const bool LoadedWreck=PendingLoad && ValidateSnapshot(PendingLoad) && PendingLoad->bBridge;
    const bool ReadyRoutes=bInitialPausePending && (LoadedWreck
        ? HasCompletePath(Party[0]->Feet(),TNTLocation) && HasCompletePath(PendingLoad->Units[0].Feet,ExitLocation)
        : HasCompletePath(Party[0]->Feet(),DetonatorLocation) && HasCompletePath(Party[0]->Feet(),ExitLocation));
    if (bInitialPausePending && !UNavigationSystemV1::IsNavigationBeingBuiltOrLocked(GetWorld()) && ReadyRoutes)
    {
        bInitialPausePending=false;
        for (AOKRTUnit* Guard:Enemies)
        {
            CastChecked<AOKRTGuardController>(Guard->GetController())->bBrainEnabled=!bSmoke || bMissionSmoke || bCampaignSmoke || bRealtimeSmoke;
            Guard->Vision->Refresh();
        }
        // Production deployment runs immediately. Older planning fixtures opt in
        // to pause explicitly; the realtime fixture exercises the production path.
        if (bSmoke && !bRealtimeSmoke) TogglePause();
        if (bFrontEnd) OpenMenuPage(EOKMenuPage::Pause);
        if (PendingLoad)
        {
            if (!ApplySnapshot(PendingLoad)) Message=TEXT("Obnovenie uloženej misie zlyhalo.");
            PendingLoad=nullptr;
        }
    }
    if (!bTacticalPause && !bMenu)
    {
        UpdateSynchronization();
        if (!bWon && !bLost) UpdateStones(Delta);
        for (auto& Pulse:NoisePulses) Pulse.Age+=Delta;
        NoisePulses.RemoveAll([](const auto& P){ return P.Age>1.5f; });
        for (AOKRTUnit* Unit:Party)
        {
            if (Unit->Feet().Z<-220 && Unit->IsAlive()) Unit->TakeHit(100);
            if (!Unit->IsAlive()) bLost=true;
        }
        if (OKMissions::CanExtract(WorldState()) && !bLost && !bWon)
        { bWon=true; CompletedMissions|=1<<MissionId; SavePreferences(); }
        if ((bWon || bLost) && !UGameplayStatics::IsGamePaused(GetWorld()))
        { UGameplayStatics::SetGamePaused(GetWorld(),true); }
    }
    if (bDistractionSmoke) DistractionSmokeTick();
    else if (bNonlethalSmoke) NonlethalSmokeTick();
    else if (bLightingSmoke) LightingSmokeTick();
    else if (bModernSmoke) ModernSmokeTick();
    else if (bRealtimeSmoke) RealtimeSmokeTick();
    else if (bCampaignSmoke) CampaignSmokeTick();
    else if (bMissionSmoke) MissionSmokeTick(Delta);
    else if (bSmoke) SmokeTick();
}

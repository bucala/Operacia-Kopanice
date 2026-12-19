#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RealTime/OKRTTypes.h"
#include "RealTime/OKRTMission.h"
#include "OKRTGameMode.generated.h"

class AOKRTUnit;
class AOKViaductActor;
class ACameraActor;
class UBoxComponent;
class USplineComponent;
class AStaticMeshActor;
class UOKRTSaveGame;

USTRUCT()
struct FOKNoisePulse
{
    GENERATED_BODY()
    FVector Location=FVector::ZeroVector;
    float Radius=0;
    float Age=0;
    TWeakObjectPtr<AOKRTUnit> Source;
    FName Tag;
};

struct FOKCommandFeedback
{
    FVector Location=FVector::ZeroVector;
    EOKOrder Kind=EOKOrder::Move;
    int32 Accepted=0;
    int32 Requested=0;
    double IssuedAt=0;
    bool bWorldTarget=false;
};

UCLASS()
class OPERACIAKOPANICE_API AOKRTGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AOKRTGameMode();
    virtual void StartPlay() override;
    virtual void Tick(float Delta) override;
    void Select(int32 Index,bool bAppend=false);
    void ToggleSelection(int32 Index);
    void SelectAll();
    bool Command(FOKRTOrder Order,bool bAppend=false);
    void TogglePause();
    void ToggleCommandMode();
    bool ExecutePlan();
    void CancelPlan();
    bool StagePlan(AOKRTUnit* Unit,const FOKRTOrder& Order);
    bool GetDraft(int32 Index,FOKRTOrder& Order) const;
    bool SyncReleased(int32 Batch) const;
    void CancelSync(int32 Batch);
    bool QuickSave();
    bool QuickLoad();
    bool HasQuickSave() const;
    UOKRTSaveGame* CaptureSnapshot() const;
    bool ValidateSnapshot(const UOKRTSaveGame* Save) const;
    bool ApplySnapshot(const UOKRTSaveGame* Save);
    void FocusWorld(FVector Location);
    FBox2D TacticalBounds() const;
    FVector GetCameraTarget() const { return CameraTarget; }
    bool TeamSees(const AOKRTUnit* Enemy) const;
    UPROPERTY(BlueprintReadOnly) bool bCommandMode=false;
    int32 ActiveSyncBatch=0;
    void ToggleMenu();
    void LoadPreferences();
    void SavePreferences();
    void ToggleCones();
    void CycleQuality();
    void Orbit(float Yaw,float Tilt,float Zoom=0);
    void Pan(float X,float Y);
    void FocusSelected();
    void ResetTacticalCamera();
    void FocusObjective();
    void Restart();
    void StartMission(int32 Id);
    void OpenMenuPage(EOKMenuPage Page);
    void MenuBack();
    const FOKRTMission& Mission() const { return OKMissions::Get(MissionId); }
    bool MissionCompleted(int32 Id) const { return (CompletedMissions & (1<<Id))!=0; }
    void Noise(AOKRTUnit* Source,FVector Location,float Loudness,float Range,FName Tag);
    void Alarm(AOKRTUnit* Target,AOKRTUnit* Source);
    void Interact(AOKRTUnit* Unit,EOKInteraction Kind=EOKInteraction::Nearby);
    bool Distract(AOKRTUnit* Unit,FVector Destination);
    bool Whistle(AOKRTUnit* Unit);
    bool StoneTrajectory(const AOKRTUnit* Unit,FVector From,FVector Destination,TArray<FVector>& Points) const;
    bool NoiseAudible(const AOKRTUnit* Listener,const AOKRTUnit* Source,FVector Location,float Range) const;
    UPROPERTY() TArray<FOKRTStoneFlight> Stones;
    EOKInteraction FindInteractionAt(FVector PickedLocation,FVector& Destination) const;
    bool IsCover(FVector Location,float BodyHeight=95.f) const;
    void Preview(FVector Destination);
    bool PreviewOrder(const FOKRTOrder& Order,bool bAppend=false);
    float CommandFeedbackOpacity() const;
    FOKCommandFeedback CommandFeedback;
    bool HasCompletePath(FVector From,FVector To) const;
    FString Objective() const;
    FOKRTMissionState WorldState() const;
    UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<AOKRTUnit>> Party;
    UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<AOKRTUnit>> Enemies;
    UPROPERTY(BlueprintReadOnly) bool bTacticalPause=false;
    UPROPERTY(BlueprintReadOnly) bool bHasTNT=false;
    UPROPERTY(BlueprintReadOnly) bool bBridgeDestroyed=false;
    UPROPERTY(BlueprintReadOnly) bool bWon=false;
    UPROPERTY(BlueprintReadOnly) bool bLost=false;
    bool bMenu=false;
    bool bOptions=false;
    EOKMenuPage MenuPage=EOKMenuPage::Pause;
    int32 MissionId=0;
    int32 PreviewMission=0;
    bool bFrontEnd=false;
    bool bObjectiveComplete=false;
    bool bCones=true;
    bool bPathPreview=true;
    bool bSteppedCamera=true;
    bool bObjectiveMarkers=true;
    bool bPartyMarkers=true;
    float CameraSensitivity=1.f;
    int32 Quality=2;
    int32 ActiveMember=0;
    FString Message;
    TArray<FOKNoisePulse> NoisePulses;
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly) FVector TNTLocation=FVector(540,1260,0);
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly) FVector DetonatorLocation=FVector(1440,720,0);
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly) FVector ExitLocation=FVector(1620,180,0);
    UPROPERTY(EditDefaultsOnly,BlueprintReadOnly) FVector HideLocation=FVector(540,1440,0);
    UPROPERTY() TObjectPtr<USplineComponent> PreviewSpline;
private:
    UPROPERTY() TObjectPtr<AOKViaductActor> Bridge;
    UPROPERTY() TObjectPtr<UBoxComponent> BridgeFloor;
    UPROPERTY() TObjectPtr<AStaticMeshActor> TNTMarker;
    UPROPERTY() TObjectPtr<AStaticMeshActor> MissionTargetActor;
    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    FVector CameraTarget=FVector(900,720,0);
    float CameraYaw=58.86f;
    float CameraTilt=47.f;
    float CameraDistance=4250.f;
    void BuildScene();
    void DressScene();
    void BreakBridge();
    void UpdateSynchronization();
    FString SaveSlot() const;
    UPROPERTY() TObjectPtr<UOKRTSaveGame> PendingLoad;
    UPROPERTY() TArray<FOKRTOrder> Drafts;
    TArray<bool> DraftValid;
    TArray<bool> SyncParticipants;
    bool bSyncReleased=false;
    bool bPlanPriorPause=false;
    int32 NextSyncBatch=1;
    void BuildAdditionalMission();
    void SpawnMissionUnit(FVector Location,bool Enemy,float Yaw,const TArray<FOKRTPatrolStop>& Route,EOKGuardDuty Duty=EOKGuardDuty::Patrol);
    AStaticMeshActor* MissionProp(const TCHAR* Path,FVector Center,FVector2D Footprint,float Yaw,bool Blocking,FName Tag);
    TArray<FVector> CoverLocations;
    struct FFoliageCover { FVector Base; float Radius; float Height; };
    TArray<FFoliageCover> FoliageCover;
    int32 CompletedMissions=0;
    UBoxComponent* Collider(FVector Center,FVector Extent,FName Tag);
    AStaticMeshActor* Place(const TCHAR* Path,FVector Location,float Scale=1);
    void UpdateCamera();
    int32 PartyMembersOnSafeBank() const;
    void SmokeTick();
    void RealtimeSmokeTick();
    void MissionSmokeTick(float Delta);
    void SmokeSelectionTests();
    void SmokeMarkerTests();
    void SmokeOrderTests();
    void SmokeFeedbackTests();
    bool SmokeFeedbackHUDTests();
    int32 FeedbackHUDSmokeStage=0;
    bool SmokeOrderHUDTests();
    FOKRTOrder IndividualOrder(const FOKRTOrder& Order,const AOKRTUnit* Unit) const;
    int32 OrderHUDSmokeStage=0;
    void SmokeControlsTests();
    void SmokeWorldTests();
    void ModernSmokeTick();
    bool bModernSmoke=false;
    void NonlethalSmokeTick();
    bool bNonlethalSmoke=false;
    void DistractionSmokeTick();
    bool bDistractionSmoke=false;
    void UpdateStones(float Delta);
    void CreateStoneVisual(FOKRTStoneFlight& Stone);
    void LightingSmokeTick();
    bool bLightingSmoke=false;
    void SmokeNavigationTests();
    void CampaignSmokeTick();
    void SmokeForestTests();
    bool bCampaignSmoke=false;
    bool bSmoke=false;
    bool bMissionSmoke=false;
    bool bRealtimeSmoke=false;
    bool bRealtimeSawPatrol=false;
    bool bMissionSawBridge=false;
    float MissionAwayTime=0;
    float MissionLongestAway=0;
    bool bInitialPausePending=true;
    int32 SmokeStage=0;
    double SmokeStarted=0;
    double StageStarted=0;
    FVector PausePosition;
    void Require(bool bCondition,const TCHAR* Label);
};

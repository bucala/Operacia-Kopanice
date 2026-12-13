#include "RealTime/OKRTUnit.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Components/DecalComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TwoBoneIK.h"

void AOKRTUnit::UpdateAnimation(float Delta)
{
    // Exponential response keeps starts and stops consistent across frame rates.
    const float FrameDelta=FMath::Clamp(Delta,0.f,.125f);
    const float Response=1.f-FMath::Exp(-10.f*FrameDelta);
    const float Speed2D=FMath::Min(float(GetVelocity().Size2D()),360.f);
    SmoothedSpeed=FMath::Lerp(SmoothedSpeed,Speed2D,Response);
    const float Speed=SmoothedSpeed;
    MotionBlend=FMath::Lerp(MotionBlend,FMath::Clamp(Speed2D/80.f,0.f,1.f),Response);
    CrouchBlend=FMath::Lerp(CrouchBlend,Stance==EOKStance::Crouch ? 1.f : 0.f,Response);
    ProneBlend=FMath::Lerp(ProneBlend,Stance==EOKStance::Prone ? 1.f : 0.f,Response);
    const float Run=FMath::Clamp((Speed-190)/170.f,0.f,1.f);
    const float Stride=FMath::Lerp(FMath::Lerp(140.f,215.f,Run),84.f,FMath::Max(CrouchBlend,ProneBlend));
    const FVector LocalVelocity=GetActorQuat().UnrotateVector(GetVelocity());
    const float PreviousPhase=GaitPhase;
    // Do not rotate planted ankles for residual avoidance velocities.
    if (Speed2D>4.f)
    {
        const FVector Desired=LocalVelocity.GetSafeNormal2D();
        StepDirection=MotionBlend<.05f ? Desired :
            FMath::Lerp(StepDirection,Desired,1.f-FMath::Exp(-18.f*FrameDelta));
    }
    const float PhaseAdvance=Speed2D>4.f ? FMath::Min(Speed2D/Stride*FrameDelta,.49f) : 0.f;
    GaitPhase=FMath::Frac(GaitPhase+PhaseAdvance);
    // Arm reaches the opposite extreme at foot contact.
    const float Swing=FMath::Cos(2*PI*GaitPhase)*MotionBlend;
    Visual->SetRelativeLocation(FVector(-75*ProneBlend,0,
        -GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3+24*ProneBlend));
    Visual->SetRelativeRotation(FRotator(85*ProneBlend,0,0));
    auto* Rig=Cast<USkeletalMesh>(AnimatedVisual->GetSkinnedAsset());
    if (!Rig) return;
    const auto& Ref=Rig->GetRefSkeleton();
    const auto& Bind=Ref.GetRefBonePose();
    TArray<FTransform,TInlineAllocator<32>> Rest,Pose;
    Rest.SetNum(Bind.Num()); Pose.SetNum(Bind.Num());
    const float Amplitude=FMath::Lerp(14.f,24.f,Run)*(1-.55f*ProneBlend);
    for (int32 I=0;I<Bind.Num();++I)
    {
        const int32 Parent=Ref.GetParentIndex(I);
        Rest[I]=Parent==INDEX_NONE ? Bind[I] : Bind[I]*Rest[Parent];
        FTransform Local=Bind[I];
        const FString Name=Ref.GetBoneName(I).ToString();
        float Angle=0;
        const float Side=Name.EndsWith(TEXT("_l")) ? 1.f : -1.f;
        if (Name.StartsWith(TEXT("thigh_"))) Angle=Side*Swing*Amplitude-32*CrouchBlend;
        else if (Name.StartsWith(TEXT("calf_"))) Angle=FMath::Max(0.f,-Side*Swing)*32+62*CrouchBlend;
        else if (Name.StartsWith(TEXT("foot_"))) Angle=-20*CrouchBlend;
        else if (Name.StartsWith(TEXT("arm_"))) Angle=Side*Swing*Amplitude*.85f*(1-2*ProneBlend)-25*ProneBlend;
        else if (Name.StartsWith(TEXT("forearm_"))) Angle=-8*MotionBlend-34*Run+Side*Swing*4;
        else if (Name==TEXT("chest")) Angle=10*CrouchBlend+9*Run*MotionBlend;
        else if (Name==TEXT("head")) Angle=-8*CrouchBlend;
        // Rotate in the character sagittal plane despite FBX bone-axis conventions.
        const FVector Axis=Rest[I].GetRotation().Inverse().RotateVector(FVector::YAxisVector);
        Local.SetRotation((Local.GetRotation()*FQuat(Axis,FMath::DegreesToRadians(Angle))).GetNormalized());
        Pose[I]=Parent==INDEX_NONE ? Local : Local*Pose[Parent];
        // FBX parents may carry a 100x unit scale and rotated axes. Apply centimetre
        // offsets in component space, never in the imported bone's local space.
        if (Name==TEXT("pelvis"))
            Pose[I].AddToTranslation(FVector(0,0,-23*CrouchBlend+
                (1-FMath::Cos(4*PI*GaitPhase))*.27f*MotionBlend));
    }
    // Drive the ankle back at ground speed over the stance part of each cycle.
    // Only the swing part lifts, so feet no longer slide in a sine-wave arc.
    const FVector Travel=StepDirection;
    const float StanceFraction=FMath::Lerp(.60f,.52f,Run);
    const double MeshScale=AnimatedVisual->GetRelativeScale3D().X;
    for (int32 Side=0;Side<2;++Side)
    {
        const int32 Foot=Ref.FindBoneIndex(Side==0 ? TEXT("foot_l") : TEXT("foot_r"));
        if (Foot==INDEX_NONE || ProneBlend>.98f) continue;
        const int32 Calf=Ref.GetParentIndex(Foot);
        const int32 Thigh=Ref.GetParentIndex(Calf);
        const float Offset=.5f*Side;
        const float Phase=FMath::Frac(GaitPhase+Offset);
        const float Air=FMath::Clamp((Phase-StanceFraction)/(1-StanceFraction),0.f,1.f);
        const double Step=Stride*StanceFraction*.5/MeshScale;
        const float Progress=Phase<StanceFraction ? 1.f-2*Phase/StanceFraction : -1.f+2*FMath::SmoothStep(0.f,1.f,Air);
        FVector Target=Rest[Foot].GetLocation()+Travel*(Step*Progress*MotionBlend);
        Target.Z+=FMath::Square(FMath::Sin(PI*Air))*FMath::Lerp(14.f,29.f,Run)*MotionBlend/MeshScale;
        FTransform Hip=Pose[Thigh], Knee=Pose[Calf], Ankle=Pose[Foot];
        const FVector Pole=Knee.GetLocation()+FVector(80/MeshScale,0,0);
        AnimationCore::SolveTwoBoneIK(Hip,Knee,Ankle,Pole,Target,false,1.,1.);
        Ankle.SetRotation(Rest[Foot].GetRotation());
        const float Blend=1-ProneBlend;
        Pose[Thigh].Blend(Pose[Thigh],Hip,Blend);
        Pose[Calf].Blend(Pose[Calf],Knee,Blend);
        Pose[Foot].Blend(Pose[Foot],Ankle,Blend);
        if (PhaseAdvance>0 && Phase<FMath::Frac(PreviousPhase+Offset) && MotionBlend>.4f && ProneBlend<.15f)
            LeaveSnowFootprint(AnimatedVisual->GetComponentTransform().TransformPosition(Pose[Foot].GetLocation()));
    }
    for (int32 I=0;I<Bind.Num();++I)
        AnimatedVisual->SetBoneTransformByName(Ref.GetBoneName(I),Pose[I],EBoneSpaces::ComponentSpace);
}

void AOKRTUnit::LeaveSnowFootprint(FVector Position) const
{
    const auto* Movement=GetCharacterMovement();
    if (!Movement->IsMovingOnGround() || GetVelocity().SizeSquared2D()<FMath::Square(25.f)) return;
    const AActor* Surface=Movement->CurrentFloor.HitResult.GetActor();
    if (!Surface || !(Surface->ActorHasTag(TEXT("WalkableWest")) || Surface->ActorHasTag(TEXT("WalkableEast")) ||
        Surface->ActorHasTag(TEXT("MissionWalkable")))) return;
    Position.Z=Feet().Z;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Kopanice/WinterGround/M_SnowFootprint.M_SnowFootprint"));
    if (auto* Decal=UGameplayStatics::SpawnDecalAtLocation(this,Material,FVector(22,9,20),
        Position,FRotator(-90,GetActorRotation().Yaw,0),24.f))
        Decal->SetFadeOut(15.f,9.f,false);
}

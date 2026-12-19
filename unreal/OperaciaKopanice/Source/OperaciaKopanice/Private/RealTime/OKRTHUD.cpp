#include "RealTime/OKRTHUD.h"
#include "RealTime/OKRTGameMode.h"
#include "RealTime/OKRTPlayerController.h"
#include "RealTime/OKRTUnit.h"
#include "RealTime/OKRTGuardController.h"
#include "RealTime/OKRTVisionComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Scalability.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"

UTexture2D* AOKRTHUD::Texture(FName Name)
{
    if (auto* Existing=Textures.Find(Name)) return *Existing;
    const FString Path=FString::Printf(TEXT("/Game/Kopanice/ReferenceHUD/T_%s.T_%s"),*Name.ToString(),*Name.ToString());
    auto* Asset=LoadObject<UTexture2D>(nullptr,*Path); Textures.Add(Name,Asset); return Asset;
}
void AOKRTHUD::Label(const FString& Text,float X,float Y,float Scale,FLinearColor Color)
{ DrawText(Text,Color,X,Y,GEngine->GetSmallFont(),Scale); }
void AOKRTHUD::Wrap(const FString& Text,float X,float Y,float Width,float Scale)
{
    TArray<FString> Words; Text.ParseIntoArray(Words,TEXT(" "),true);
    FString Line;
    for (const auto& Word:Words)
    {
        float W,H; GetTextSize(Line+TEXT(" ")+Word,W,H,GEngine->GetSmallFont(),Scale);
        if (W>Width && !Line.IsEmpty()) { Label(Line,X,Y,Scale); Y+=16*Scale; Line=Word; }
        else Line+=(Line.IsEmpty() ? TEXT("") : TEXT(" "))+Word;
    }
    Label(Line,X,Y,Scale);
}
void AOKRTHUD::Icon(FName Name,float X,float Y,float Size,FLinearColor Color)
{
    if (auto* T=Texture(Name)) DrawTexture(T,X,Y,Size,Size,0,0,1,1,Color,BLEND_Translucent);
}
void AOKRTHUD::Button(FName Name,float X,float Y,float Size,const FString& Tip,TFunction<void()> Action,bool Active,bool Enabled)
{
    float MX=0,MY=0;
    const bool Hover=Enabled && PlayerOwner->GetMousePosition(MX,MY) && MX>=X && MY>=Y && MX<X+Size && MY<Y+Size;
    DrawRect(Active ? FLinearColor(.18f,.118f,.041f,.98f) : Hover ? FLinearColor(.12f,.081f,.036f,.98f) : FLinearColor(.031f,.024f,.018f,.96f),X,Y,Size,Size);
    const FLinearColor Edge=Active ? FLinearColor(.93f,.77f,.43f) : Hover ? FLinearColor(.73f,.52f,.25f) : FLinearColor(.26f,.19f,.105f);
    DrawRect(Edge,X,Y+Size-2,Size,2);
    Icon(Name,X+9,Y+9,Size-18,!Enabled ? FLinearColor(.28f,.32f,.31f) : Active ? FLinearColor(.98f,.85f,.57f) : FLinearColor(.91f,.80f,.58f));
    Buttons.Add({FBox2D(FVector2D(X,Y),FVector2D(X+Size,Y+Size)),MoveTemp(Action),Tip});
    Buttons.Last().bEnabled=Enabled;
}
bool AOKRTHUD::OverUI(FVector2D Point) const
{
    for (const auto& P:Panels) if (P.IsInsideOrOn(Point)) return true;
    for (const auto& B:Buttons) if (B.Bounds.IsInsideOrOn(Point)) return true;
    return false;
}
bool AOKRTHUD::Click(FVector2D Point)
{
    // Copy the callback: restarting can invalidate HUD state on the following frame.
    for (const auto& B:Buttons) if (B.Bounds.IsInsideOrOn(Point))
    { if (B.bEnabled) { auto Action=B.Action; Action(); } return true; }
    if (MapPanel.bIsValid && MapPanel.IsInsideOrOn(Point))
    {
        auto* G=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
        const auto Bounds=G->TacticalBounds();
        const FVector2D UV=(Point-MapPanel.Min)/MapPanel.GetSize();
        const FVector2D World=Bounds.Min+UV*Bounds.GetSize();
        G->FocusWorld(FVector(World.X,World.Y,0)); return true;
    }
    return OverUI(Point);
}
bool AOKRTHUD::ValidateLayout() const
{
    if (RenderSize.IsNearlyZero() || Buttons.IsEmpty()) return false;
    for (int32 I=0;I<Buttons.Num();++I)
    {
        const auto& A=Buttons[I].Bounds;
        if (A.Min.X<0 || A.Min.Y<0 || A.Max.X>RenderSize.X || A.Max.Y>RenderSize.Y) return false;
        for (int32 J=I+1;J<Buttons.Num();++J)
        {
            const auto& B=Buttons[J].Bounds;
            if (FMath::Min(A.Max.X,B.Max.X)>FMath::Max(A.Min.X,B.Min.X) &&
                FMath::Min(A.Max.Y,B.Max.Y)>FMath::Max(A.Min.Y,B.Min.Y)) return false;
        }
    }
    return true;
}
void AOKRTHUD::WorldRing(FVector Location,float Radius,FLinearColor Color)
{
    for (int32 I=0;I<40;++I)
    {
        const float A=2*PI*I/40,B=2*PI*(I+1)/40;
        FVector2D P,Q;
        if (PlayerOwner->ProjectWorldLocationToScreen(Location+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,12),P) &&
            PlayerOwner->ProjectWorldLocationToScreen(Location+FVector(FMath::Cos(B)*Radius,FMath::Sin(B)*Radius,12),Q))
            DrawLine(P.X,P.Y,Q.X,Q.Y,Color,1);
    }
}
void AOKRTHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* G=GetWorld()->GetAuthGameMode<AOKRTGameMode>();
    auto* PC=Cast<AOKRTPlayerController>(PlayerOwner);
    if (!Canvas || !G || !PC || G->Party.Num()!=2) return;
    Buttons.Reset(); Panels.Reset(); MapPanel=FBox2D(ForceInit);
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    RenderSize=FVector2D(W,H);
    if (G->bMenu || G->bWon || G->bLost) { DrawMenu(G,W,H); return; }
    const bool Compact=W<800;
    const float Card=Compact ? 88 : 216;
    const float S=Compact ? 38 : 44;
    FBox2D Selection;
    if (PC->GetSelectionBounds(Selection))
    {
        const FVector2D A=Selection.Min,B=Selection.Max;
        const FLinearColor Edge(.85f,.93f,.86f,.9f);
        DrawRect(FLinearColor(.55f,.8f,.65f,.09f),A.X,A.Y,B.X-A.X,B.Y-A.Y);
        DrawLine(A.X,A.Y,B.X,A.Y,Edge,1); DrawLine(B.X,A.Y,B.X,B.Y,Edge,1);
        DrawLine(B.X,B.Y,A.X,B.Y,Edge,1); DrawLine(A.X,B.Y,A.X,A.Y,Edge,1);
    }
    for (int32 I=0;I<2;++I)
    {
        auto* Unit=G->Party[I].Get();
        const float X=16,Y=18+I*(Compact ? Card+58 : 122);
        const float PanelHeight=Compact ? Card+48 : 110;
        const float Portrait=Compact ? Card-14 : 78;
        DrawRect(FLinearColor(.28f,.205f,.115f,.94f),X,Y,Card,PanelHeight);
        DrawRect(FLinearColor(.019f,.015f,.012f,.96f),X+1,Y+1,Card-2,PanelHeight-2);
        const bool Active=Unit->IsSelected() && G->ActiveMember==I;
        DrawRect(Active ? FLinearColor(.81f,.68f,.36f) : Unit->IsSelected() ? FLinearColor(.45f,.72f,.55f) : FLinearColor(.22f,.23f,.22f),X,Y,Card,3);
        if (auto* T=Texture(I==0 ? TEXT("Partisan") : TEXT("Officer")))
            DrawTexture(T,X+7,Y+8,Portrait,Portrait,I==0 ? .395f : .385f,I==0 ? .077f : .032f,I==0 ? .23f : .245f,I==0 ? .265f : .25f,FLinearColor::White,BLEND_Translucent);
        if (Unit->bInCover)
        {
            const float CY=Compact ? Y+Card-28 : Y+86;
            DrawRect(FLinearColor(.035f,.12f,.07f,.95f),X+7,CY,Portrait,18);
            Icon(TEXT("eye"),X+10,CY+1,16,FLinearColor(.6f,.9f,.7f));
            Label(TEXT("KRYT"),X+31,CY+2,.85f,FLinearColor(.7f,.94f,.77f));
        }
        const float TX=Compact ? X+7 : X+96;
        const float NameY=Compact ? Y+Card : Y+13;
        Label(Unit->DisplayName,TX,NameY,1.1f,FLinearColor(.94f,.91f,.79f));
        const float HealthY=Compact ? Y+Card+23 : Y+54;
        const float HealthW=Compact ? Card-14 : Card-106;
        DrawRect(FLinearColor(.13f,.18f,.17f),TX,HealthY,HealthW,5);
        DrawRect(Unit->Health>35 ? FLinearColor(.39f,.72f,.56f) : FLinearColor(.88f,.36f,.28f),TX,HealthY,HealthW*Unit->Health/100,5);
        const float StatsY=Compact ? Y+Card+29 : Y+69;
        Icon(TEXT("circle_dot"),TX,StatsY,14,FLinearColor(.73f,.81f,.78f));
        Label(FString::FromInt(Unit->Distractions),TX+17,StatsY,.85f);
        Icon(TEXT("move_right"),TX+42,StatsY,14,FLinearColor(.73f,.81f,.78f));
        Label(FString::FromInt(Unit->QueueSize()),TX+59,StatsY,.85f);
        if (!Compact)
        {
            const TCHAR* Stances[]={TEXT("Chodza"),TEXT("Beh"),TEXT("Prikrceny"),TEXT("Plazenie")};
            Label(Unit->IsAlive() ? Stances[int32(Unit->Stance)] : TEXT("Vyradeny"),TX,Y+35,.85f,FLinearColor(.64f,.76f,.71f));
            Label(FString::Printf(TEXT("%.0f"),Unit->Health),X+Card-30,Y+36,.8f,FLinearColor(.73f,.82f,.78f));
            if (Unit->Specialist==EOKSpecialist::Officer)
            { Icon(TEXT("heart_pulse"),X+Card-31,StatsY,14,FLinearColor(.56f,.82f,.7f)); Label(FString::FromInt(Unit->Medkits),X+Card-16,StatsY,.85f); }
            Label(Unit->Cooldown>0 ? FString::Printf(TEXT("%.1f s"),Unit->Cooldown) : TEXT("Pripraveny"),TX,Y+90,.8f,
                Unit->Cooldown>0 ? FLinearColor(.94f,.77f,.43f) : FLinearColor(.60f,.74f,.68f));
            Label(FString::FromInt(I+1),X+13,Y+89,.8f,FLinearColor(.94f,.77f,.43f));
        }
        const FBox2D Bounds(FVector2D(X,Y),FVector2D(X+Card,Y+PanelHeight));
        Panels.Add(Bounds); Buttons.Add({Bounds,[PC,I](){ PC->SelectMember(I,PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::RightControl)); },
            Unit->DisplayName+(Active ? TEXT(" (aktivna)") : TEXT(""))+(Unit->bInCover ? TEXT(" / v kryte") : TEXT(""))+
            (Unit->Specialist==EOKSpecialist::Officer ? FString::Printf(TEXT(" / lekarnicky: %d"),Unit->Medkits) : TEXT(" / infiltrace"))});
        if (Unit->IsSelected()) WorldRing(Unit->Feet(),42,Active ? FLinearColor(.91f,.8f,.52f,.9f) : FLinearColor(.65f,.9f,.73f,.7f));
    }
    const float ObjectiveWidth=FMath::Min(320.f,W-Card-64);
    DrawRect(FLinearColor(.019f,.015f,.012f,.96f),W-ObjectiveWidth-16,18,ObjectiveWidth,112);
    DrawRect(FLinearColor(.8f,.68f,.4f),W-ObjectiveWidth-16,18,3,112);
    Panels.Add(FBox2D(FVector2D(W-ObjectiveWidth-16,18),FVector2D(W-16,130)));
    Label(G->Mission().Name,W-ObjectiveWidth-6,28,.9f,FLinearColor(.91f,.8f,.52f));
    Button(TEXT("crosshair"),W-48,22,28,TEXT("Zamerat aktualny ciel"),[G](){ G->FocusObjective(); });
    Buttons.Last().Id=TEXT("FocusObjective");
    Wrap(G->Objective(),W-ObjectiveWidth-6,54,ObjectiveWidth-20,Compact ? .95f : 1.2f);
    Label(G->bCommandMode ? TEXT("SYNCHRONIZOVANY PLAN") : G->ActiveSyncBatch ? TEXT("TIM / SYNCHRONIZACIA") : G->bTacticalPause ? TEXT("TAKTICKA PAUZA") : TEXT("REALNY CAS"),W-ObjectiveWidth-6,106,.9f,
        G->bTacticalPause ? FLinearColor(.91f,.8f,.52f) : FLinearColor(.55f,.83f,.65f));
    for (AOKRTUnit* Enemy:G->Enemies)
    {
        if (Enemy->bUnconscious)
        {
            FVector2D P;
            if (G->TeamSees(Enemy) && PC->ProjectWorldLocationToScreen(Enemy->Feet()+FVector(0,0,65),P))
            {
                const FBox2D Bounds(P-FVector2D(9,9),P+FVector2D(Enemy->bBound ? 9 : 50,10));
                if (Bounds.Min.X<0 || Bounds.Min.Y<0 || Bounds.Max.X>W || Bounds.Max.Y>H ||
                    Panels.ContainsByPredicate([&Bounds](const FBox2D& Panel){ return Bounds.Intersect(Panel); })) continue;
                Icon(Enemy->bBound ? TEXT("link") : TEXT("hand_fist"),P.X-8,P.Y-8,16,FLinearColor(.93f,.8f,.5f));
                if (!Enemy->bBound) Label(FString::Printf(TEXT("%.0fs"),Enemy->RecoveryRemaining),P.X+11,P.Y-7,.85f);
            }
            continue;
        }
        if (!Enemy->IsAlive()) continue;
        FVector2D P;
        if (PC->ProjectWorldLocationToScreen(Enemy->Feet()+FVector(0,0,215),P))
        {
            auto* AI=CastChecked<AOKRTGuardController>(Enemy->GetController());
            if (AI->Suspicion>.01f)
            {
                DrawRect(FLinearColor(.07f,.07f,.07f,.85f),P.X-20,P.Y,40,5);
                DrawRect(AI->AlertState==EOKAlert::Combat ? FLinearColor(.95f,.16f,.1f) : FLinearColor(.95f,.72f,.25f),P.X-20,P.Y,40*AI->Suspicion,5);
            }
        }
    }
    for (const auto& Pulse:G->NoisePulses)
        WorldRing(Pulse.Location,Pulse.Radius*FMath::Min(1.f,Pulse.Age/.8f),FLinearColor(.9f,.8f,.35f,1-Pulse.Age/1.5f));
    for (int32 I=1;I<G->PreviewSpline->GetNumberOfSplinePoints();++I)
    {
        FVector2D A,B;
        if (PC->ProjectWorldLocationToScreen(G->PreviewSpline->GetLocationAtSplinePoint(I-1,ESplineCoordinateSpace::World),A) &&
            PC->ProjectWorldLocationToScreen(G->PreviewSpline->GetLocationAtSplinePoint(I,ESplineCoordinateSpace::World),B))
            DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor(.8f,.91f,.83f,.8f),1.4f);
    }
    if (PC->bArmed && PC->ArmedOrder==EOKOrder::Distract && G->PreviewSpline->GetNumberOfSplinePoints()>0)
        WorldRing(G->PreviewSpline->GetLocationAtSplinePoint(G->PreviewSpline->GetNumberOfSplinePoints()-1,ESplineCoordinateSpace::World),
            1500,FLinearColor(.95f,.76f,.32f,.3f));
    for (const auto& Guard:G->Enemies)
    {
        const auto* AI=Cast<AOKRTGuardController>(Guard->GetController());
        if (!Guard->IsOperational() || !AI || AI->AlertState!=EOKAlert::Investigate || !G->TeamSees(Guard)) continue;
        FVector2D From,To;
        if (PC->ProjectWorldLocationToScreen(Guard->Feet()+FVector(0,0,15),From) &&
            PC->ProjectWorldLocationToScreen(AI->LastKnown+FVector(0,0,15),To))
            DrawLine(From.X,From.Y,To.X,To.Y,FLinearColor(.95f,.68f,.22f,.55f),1);
        WorldRing(AI->LastKnown,22,FLinearColor(.95f,.68f,.22f,.65f));
    }
    if (G->bPathPreview)
    {
        for (AOKRTUnit* Planned:G->Party)
        {
            if (!Planned->IsSelected() || Planned->QueueSize()==0) continue;
            TArray<FVector> Destinations; Planned->GetQueuedLocations(Destinations);
            FVector From=Planned->Feet();
            const FLinearColor PathColor=G->ActiveMember==G->Party.IndexOfByKey(Planned)
                ? FLinearColor(.95f,.78f,.32f,.82f) : FLinearColor(.42f,.9f,.62f,.72f);
            for (const FVector Destination:Destinations)
            {
                const auto* NavPath=UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(),From,Destination,Planned);
                if (NavPath && NavPath->IsValid() && !NavPath->IsPartial())
                {
                    for (int32 Point=1;Point<NavPath->PathPoints.Num();++Point)
                    {
                        FVector2D A,B;
                        if (PC->ProjectWorldLocationToScreen(NavPath->PathPoints[Point-1]+FVector(0,0,10),A) &&
                            PC->ProjectWorldLocationToScreen(NavPath->PathPoints[Point]+FVector(0,0,10),B))
                            DrawLine(A.X,A.Y,B.X,B.Y,PathColor,2.2f);
                    }
                    WorldRing(Destination,18,PathColor);
                }
                From=Destination;
            }
        }
    }
    const FVector Points[]={G->TNTLocation,G->DetonatorLocation,G->ExitLocation,G->HideLocation};
    const TCHAR* Names[]={G->Mission().Goal==EOKMissionGoal::Documents ? TEXT("Dokumenty") : TEXT("TNT"),
        G->Mission().Goal==EOKMissionGoal::CommandPost ? TEXT("Velitelstvo") : TEXT("Detonator"),TEXT("Vychod"),TEXT("Ukryt")};
    for (int32 I=0;I<4;++I)
    {
        if (!G->bObjectiveMarkers || (I==0 && (G->bHasTNT || G->bObjectiveComplete)) ||
            (I==1 && (G->bBridgeDestroyed || G->bObjectiveComplete || G->Mission().Goal==EOKMissionGoal::Documents))) continue;
        FVector2D P;
        if (PC->ProjectWorldLocationToScreen(Points[I]+FVector(0,0,65),P))
        {
            const float Marker=Compact ? 12 : 20;
            Icon(TEXT("hand"),P.X-Marker/2,P.Y-Marker/2,Marker,FLinearColor(.94f,.84f,.54f));
            if (!Compact) Label(Names[I],P.X+12,P.Y-5,.85f);
        }
    }
    DrawDrafts(G);
    DrawTacticalMap(G,W,H);
    const float X=W-16-7*(S+4),Y=H-16-3*(S+4);
    const float SkillsY=Y-S-4;
    DrawRect(FLinearColor(.58f,.40f,.17f,.9f),X-6,SkillsY-8,7*(S+4)+8,1);
    auto* Unit=G->Party[G->ActiveMember].Get();
    DrawRect(FLinearColor(.017f,.012f,.009f,.90f),X-6,SkillsY-6,7*(S+4)+8,H-SkillsY-4);
    Panels.Add(FBox2D(FVector2D(X-6,SkillsY-6),FVector2D(W-12,H-10)));
    Button(TEXT("hand_fist"),X,SkillsY,S,TEXT("Omracit zozadu (K)"),[PC](){ PC->Arm(EOKOrder::Knockout); },PC->bArmed && PC->ArmedOrder==EOKOrder::Knockout,!Unit->CarriedBody.IsValid());
    Buttons.Last().Id=TEXT("Knockout");
    Button(TEXT("link"),X+S+4,SkillsY,S,TEXT("Zviazat omracenu hliadku (G)"),[PC](){ PC->Arm(EOKOrder::Bind); },PC->bArmed && PC->ArmedOrder==EOKOrder::Bind,!Unit->CarriedBody.IsValid());
    Buttons.Last().Id=TEXT("Bind");
    Button(TEXT("volume_2"),X+2*(S+4),SkillsY,S,TEXT("Piskanie / partizan (Y)"),[PC](){ PC->Whistle(); },false,
        Unit->Specialist==EOKSpecialist::Partisan && !Unit->CarriedBody.IsValid());
    Buttons.Last().Id=TEXT("Whistle");
    Button(G->bTacticalPause ? TEXT("play") : TEXT("pause"),X,Y,S,G->bTacticalPause ? TEXT("Pokracovat (Space)") : TEXT("Takticka pauza (Space)"),[G](){ G->TogglePause(); },G->bTacticalPause);
    Button(TEXT("swords"),X+(S+4),Y,S,TEXT("Smrtelny tichy utok (T)"),[PC](){ PC->Arm(EOKOrder::Takedown); },PC->bArmed && PC->ArmedOrder==EOKOrder::Takedown,!Unit->CarriedBody.IsValid());
    Button(TEXT("circle_dot"),X+2*(S+4),Y,S,TEXT("Hodit kamen (F)"),[PC](){ PC->Arm(EOKOrder::Distract); },PC->bArmed && PC->ArmedOrder==EOKOrder::Distract,
        Unit->Distractions>0 && !Unit->CarriedBody.IsValid());
    Button(TEXT("hand"),X+3*(S+4),Y,S,TEXT("Interakcia (E)"),[PC](){ PC->Arm(EOKOrder::Interact); },PC->bArmed && PC->ArmedOrder==EOKOrder::Interact);
    Button(TEXT("backpack"),X+4*(S+4),Y,S,TEXT("Preniest / polozit telo (B)"),[PC](){ PC->Arm(EOKOrder::Carry); });
    Button(TEXT("eye"),X+5*(S+4),Y,S,TEXT("Zorné polia hliadok. V pruhovanej zóne pomáha plazenie."),[G](){ G->ToggleCones(); },G->bCones);
    Button(TEXT("menu"),X+6*(S+4),Y,S,TEXT("Menu (Esc)"),[G](){ G->ToggleMenu(); });
    const FName StanceIcons[]={TEXT("footprints"),TEXT("move_right"),TEXT("chevron_down"),TEXT("minus")};
    const TCHAR* StanceNames[]={TEXT("Chodza (W)"),TEXT("Beh (R)"),TEXT("Prikrcenie (C)"),TEXT("Plazenie (V)")};
    for (int32 I=0;I<4;++I)
        Button(StanceIcons[I],X+I*(S+4),Y+S+4,S,StanceNames[I],[PC,I](){ PC->SetPartyStance(static_cast<EOKStance>(I)); },static_cast<int32>(Unit->Stance)==I,I!=1 || !Unit->CarriedBody.IsValid());
    Button(TEXT("rotate_ccw"),X+4*(S+4),Y+S+4,S,TEXT("Otocit kameru"),[G](){ G->Orbit(G->bSteppedCamera ? -45 : -8,0); });
    Button(TEXT("rotate_cw"),X+5*(S+4),Y+S+4,S,TEXT("Otocit kameru"),[G](){ G->Orbit(G->bSteppedCamera ? 45 : 8,0); });
    Button(TEXT("minus"),X+6*(S+4),Y+S+4,S,TEXT("Zrusit prikazy (X)"),[G,PC](){ PC->bArmed=false; if (G->bCommandMode) G->CancelPlan(); else for (AOKRTUnit* U:G->Party) if (U->IsSelected()) U->CancelOrders(); });
    const float Third=Y+2*(S+4);
    Button(TEXT("layers"),X,Third,S,TEXT("Synchronizovany plan (Z)"),[G,PC](){ PC->bArmed=false; G->ToggleCommandMode(); },G->bCommandMode,!G->ActiveSyncBatch);
    Buttons.Last().Id=TEXT("CommandMode");
    Button(TEXT("check"),X+(S+4),Third,S,TEXT("Vykonat plan (Enter)"),[G](){ G->ExecutePlan(); },false,G->bCommandMode);
    Buttons.Last().Id=TEXT("ExecutePlan");
    Button(TEXT("x"),X+2*(S+4),Third,S,TEXT("Zrusit synchronizaciu"),[G](){ if (G->bCommandMode) G->CancelPlan(); else G->CancelSync(G->ActiveSyncBatch); },false,G->bCommandMode || G->ActiveSyncBatch!=0);
    Buttons.Last().Id=TEXT("CancelPlan");
    Button(TEXT("heart_pulse"),X+3*(S+4),Third,S,TEXT("Osetrenie / dostojnik (H)"),[PC](){ PC->Arm(EOKOrder::Heal); },PC->bArmed && PC->ArmedOrder==EOKOrder::Heal,Unit->Specialist==EOKSpecialist::Officer && Unit->Medkits>0);
    Buttons.Last().Id=TEXT("Heal");
    Button(TEXT("save"),X+4*(S+4),Third,S,TEXT("Rychle ulozenie (F5)"),[G](){ G->QuickSave(); });
    Buttons.Last().Id=TEXT("QuickSave");
    Button(TEXT("folder_open"),X+5*(S+4),Third,S,TEXT("Obnovit misiu (F9)"),[G](){ G->QuickLoad(); },false,G->HasQuickSave());
    Buttons.Last().Id=TEXT("QuickLoad");
    Button(TEXT("map"),X+6*(S+4),Third,S,TEXT("Takticka mapa"),[this](){ bMapVisible=!bMapVisible; },bMapVisible,W>=800 && H>=650);
    Buttons.Last().Id=TEXT("TacticalMap");
    const float MessageW=Compact ? W-32 : FMath::Min(490.f,X-32);
    const float MessageY=Compact ? SkillsY-52 : H-68;
    DrawRect(FLinearColor(.022f,.016f,.012f,.82f),16,MessageY,MessageW,44);
    Panels.Add(FBox2D(FVector2D(16,MessageY),FVector2D(16+MessageW,MessageY+44)));
    const bool RejectedTarget=G->CommandFeedbackOpacity()>0 && G->CommandFeedback.Accepted==0;
    const TCHAR* TargetPrompt=TEXT("Odlákanie  ·  vyber miesto");
    switch (PC->ArmedOrder)
    {
    case EOKOrder::Takedown: TargetPrompt=TEXT("Tichý útok  ·  vyber hliadku"); break;
    case EOKOrder::Knockout: TargetPrompt=TEXT("Omráčenie  ·  vyber hliadku"); break;
    case EOKOrder::Bind: TargetPrompt=TEXT("Zviazanie  ·  vyber omráčenú hliadku"); break;
    case EOKOrder::Carry: TargetPrompt=TEXT("Prenášanie  ·  vyber telo"); break;
    case EOKOrder::Interact: TargetPrompt=TEXT("Interakcia  ·  vyber objekt"); break;
    case EOKOrder::Heal: TargetPrompt=TEXT("Ošetrenie  ·  vyber spojenca"); break;
    default: break;
    }
    const FString Feedback=PC->bArmed && !RejectedTarget ? TEXT("Vyber cieľ vo svete. Esc alebo pravé tlačidlo zruší výber.") : G->Message;
    Wrap(Unit->Cooldown>0 ? FString::Printf(TEXT("%s | %.1fs"),*Feedback,Unit->Cooldown) : Feedback,24,MessageY+10,MessageW-16,.95f);
    const float QueueY=(Compact ? MessageY : SkillsY)-78;
    DrawOrderQueue(G,FVector2D(Compact ? 16 : X,QueueY),Compact ? W-32 : 7*(S+4)-4);
    if (PC->bArmed)
    {
        const float PromptX=Compact ? 16 : X;
        const float PromptWidth=Compact ? W-32 : 7*(S+4)-4;
        const float PromptY=QueueY-32;
        DrawRect(FLinearColor(.15f,.093f,.027f,.98f),PromptX,PromptY,PromptWidth,26);
        DrawRect(FLinearColor(.93f,.77f,.43f),PromptX,PromptY,3,26);
        Label(TargetPrompt,PromptX+10,PromptY+5,.88f,FLinearColor(.98f,.85f,.57f));
        Button(TEXT("x"),PromptX+PromptWidth-26,PromptY,26,TEXT("Zrušiť výber cieľa (Esc)"),[PC](){ PC->bArmed=false; });
        Buttons.Last().Id=TEXT("CancelTarget");
        Panels.Add(FBox2D(FVector2D(PromptX,PromptY),FVector2D(PromptX+PromptWidth,PromptY+26)));
    }
    DrawCommandFeedback();
    DrawPartyMarkers();
    float MouseX,MouseY;
    if (PC->GetMousePosition(MouseX,MouseY))
    {
        FString Tip;
        for (const auto& B:Buttons) if (B.Bounds.IsInsideOrOn(FVector2D(MouseX,MouseY)))
        { Tip=B.Tip; break; }
        const int32 Member=PartyMarkerAt(FVector2D(MouseX,MouseY));
        if (Tip.IsEmpty() && G->Party.IsValidIndex(Member)) Tip=G->Party[Member]->DisplayName;
        if (!Tip.IsEmpty())
        {
            const float TW=FMath::Min(290.f,W-32),TX=FMath::Clamp(MouseX,16.f,W-TW-16),TY=FMath::Clamp(MouseY-48,16.f,H-70);
            DrawRect(FLinearColor(.02f,.02f,.02f,.96f),TX,TY,TW,44); Wrap(Tip,TX+8,TY+8,TW-16,.9f);
        }
    }
}

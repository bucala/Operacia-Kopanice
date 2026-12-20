#include "RealTime/OKRTHUD.h"
#include "RealTime/OKRTGameMode.h"
#include "RealTime/OKRTPlayerController.h"
#include "RealTime/OKRTUnit.h"
#include "RealTime/OKRTGuardController.h"
#include "RealTime/OKRTVisionComponent.h"
#include "Components/SplineComponent.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "RenderUtils.h"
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
void AOKRTHUD::Plate(float X,float Y,float Width,float Height,bool Active,bool Hex)
{
    if (Width<=4 || Height<=4) return;
    auto Shape=[&](float Inset,FLinearColor Color)
    {
        const float L=X+Inset,T=Y+Inset,R=X+Width-Inset,B=Y+Height-Inset;
        const float C=FMath::Min(FMath::Min(Width-2*Inset,Height-2*Inset)*.27f,Hex ? 14.f : 8.f);
        DrawRect(Color,L+C,T,R-L-2*C,B-T);
        if (!Hex) DrawRect(Color,L,T+C,R-L,B-T-2*C);
        const float MidY=(T+B)*.5f;
        const float N=Hex ? MidY : T+C, S=Hex ? MidY : B-C;
        auto Triangle=[&](FVector2D A,FVector2D B,FVector2D D)
        {
            FCanvasUVTri Tri;
            Tri.V0_Pos=A; Tri.V1_Pos=B; Tri.V2_Pos=D;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Color;
            FCanvasTriangleItem Item(Tri,GWhiteTexture);
            Item.BlendMode=SE_BLEND_Translucent;
            Canvas->DrawItem(Item);
        };
        Triangle({L+C,T},{L,N},{L+C,N});
        Triangle({L+C,B},{L,S},{L+C,S});
        Triangle({R-C,T},{R,N},{R-C,N});
        Triangle({R-C,B},{R,S},{R-C,S});
    };
    Shape(0,Active ? FLinearColor(.83f,.57f,.19f,.99f) : FLinearColor(.33f,.25f,.125f,.98f));
    Shape(1.4f,Active ? FLinearColor(.126f,.091f,.035f,.99f) : FLinearColor(.009f,.010f,.012f,.97f));
    DrawRect(FLinearColor(.73f,.52f,.22f,Active ? .24f : .07f),X+15,Y+2,FMath::Max(0.f,Width-30),1);
}

void AOKRTHUD::Button(FName Name,float X,float Y,float Size,const FString& Tip,TFunction<void()> Action,bool Active,bool Enabled)
{
    float MX=0,MY=0;
    const bool Hover=Enabled && PlayerOwner->GetMousePosition(MX,MY) && MX>=X && MY>=Y && MX<X+Size && MY<Y+Size;
    Plate(X,Y,Size,Size,Active || Hover,true);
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
bool AOKRTHUD::CloseInventory()
{
    const bool bWasOpen=bInventoryOpen;
    bInventoryOpen=false;
    return bWasOpen;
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
    if (G->bMenu || G->bWon || G->bLost) { bInventoryOpen=false; DrawMenu(G,W,H); return; }
    ResetMenuFocus();
    const bool Compact=W<800;
    FBox2D Selection;
    if (PC->GetSelectionBounds(Selection))
    {
        const FVector2D A=Selection.Min,B=Selection.Max;
        const FLinearColor Edge(.85f,.93f,.86f,.9f);
        DrawRect(FLinearColor(.55f,.8f,.65f,.09f),A.X,A.Y,B.X-A.X,B.Y-A.Y);
        DrawLine(A.X,A.Y,B.X,A.Y,Edge,1); DrawLine(B.X,A.Y,B.X,B.Y,Edge,1);
        DrawLine(B.X,B.Y,A.X,B.Y,Edge,1); DrawLine(A.X,B.Y,A.X,A.Y,Edge,1);
    }
    const float MapHeight=H<560 ? 111 : 144;
    const float TeamY=16+MapHeight+45;
    for (int32 I=0;I<2;++I)
    {
        auto* Member=G->Party[I].Get();
        const float X=16,Y=TeamY+I*73;
        const bool Active=Member->IsSelected() && G->ActiveMember==I;
        Plate(X,Y,84,66,Active,true);
        if (auto* Portrait=Texture(I==0 ? TEXT("Partisan") : TEXT("Officer")))
            DrawTexture(Portrait,X+21,Y+6,42,42,I==0 ? .395f : .385f,I==0 ? .077f : .032f,
                I==0 ? .23f : .245f,I==0 ? .265f : .25f,FLinearColor::White,BLEND_Translucent);
        Label(FString::FromInt(I+1),X+11,Y+14,.9f,FLinearColor(.94f,.74f,.39f));
        Label(Member->DisplayName,X+21,Y+47,.72f);
        DrawRect(FLinearColor(.18f,.13f,.073f),X+16,Y+60,52,2);
        DrawRect(Member->Health>35 ? FLinearColor(.92f,.65f,.26f) : FLinearColor(.88f,.28f,.22f),
            X+16,Y+60,52*Member->Health/100,2);
        const FBox2D Bounds({X,Y},{X+84,Y+66});
        Panels.Add(Bounds);
        Buttons.Add({Bounds,[PC,I](){ PC->SelectMember(I,PC->IsInputKeyDown(EKeys::LeftControl) ||
            PC->IsInputKeyDown(EKeys::RightControl)); },Member->DisplayName});
        if (Member->IsSelected()) WorldRing(Member->Feet(),42,FLinearColor(.91f,.8f,.52f,Active ? .9f : .60f));
    }
    const float ObjectiveX=FMath::Max(210.f,(W-456)/2);
    const float ObjectiveWidth=FMath::Min(456.f,W-ObjectiveX-16);
    const TCHAR* SimulationState=G->bCommandMode ? TEXT("Tímový plán") :
        G->bTacticalPause ? TEXT("Taktická pauza") : TEXT("Reálny čas");
    if (bObjectiveVisible)
    {
        Plate(ObjectiveX,16,ObjectiveWidth,65,true,true);
        Label(G->Mission().Name,ObjectiveX+16,23,.82f,FLinearColor(.92f,.74f,.39f));
        Wrap(G->Objective(),ObjectiveX+16,38,ObjectiveWidth-35,Compact ? .79f : .91f);
        Label(SimulationState,ObjectiveX+16,64,.72f,FLinearColor(.94f,.78f,.48f));
        Panels.Add(FBox2D({ObjectiveX,16},{ObjectiveX+ObjectiveWidth,81}));
    }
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
        G->Mission().Goal==EOKMissionGoal::CommandPost ? TEXT("Veliteľstvo") : TEXT("Detonátor"),TEXT("Východ"),TEXT("Úkryt")};
    for (int32 I=0;I<4;++I)
    {
        if (!G->bObjectiveMarkers || (I==0 && (G->bHasTNT || G->bObjectiveComplete)) ||
            (I==1 && (G->bBridgeDestroyed || G->bObjectiveComplete || G->Mission().Goal==EOKMissionGoal::Documents))) continue;
        FVector2D P;
        if (PC->ProjectWorldLocationToScreen(Points[I]+FVector(0,0,65),P))
        {
            const float Marker=Compact ? 12 : 20;
            Icon(TEXT("crosshair"),P.X-Marker/2,P.Y-Marker/2,Marker,FLinearColor(.94f,.84f,.54f));
            const FBox2D MarkerLabel({P.X-46,P.Y+12},{P.X+46,P.Y+31});
            if (!Compact && !Panels.ContainsByPredicate([&MarkerLabel](const FBox2D& B){return B.Intersect(MarkerLabel);}))
            {
                Plate(P.X-46,P.Y+12,92,19,false,true);
                Label(Names[I],P.X-34,P.Y+15,.76f,FLinearColor(.94f,.84f,.54f));
            }
        }
    }
    DrawDrafts(G);
    DrawTacticalMap(G,W,H);
    const float Slot=W<580 ? 36 : Compact ? 44 : 52;
    const float Gap=5;
    const float Y=H-16-Slot;
    const float X=(W-(5*Slot+4*Gap))/2;
    auto* Unit=G->Party[G->ActiveMember].Get();
    const bool bPartisan=Unit->Specialist==EOKSpecialist::Partisan;
    const bool bFreeHands=!Unit->CarriedBody.IsValid();
    auto Action=[&](int32 Index,FName Id,FName Image,const TCHAR* Key,const TCHAR* Tip,TFunction<void()> Callback,bool Active=false,bool Enabled=true)
    {
        const float At=X+Index*(Slot+Gap);
        Button(Image,At,Y,Slot,Tip,MoveTemp(Callback),Active,Enabled);
        Buttons.Last().Id=Id;
        Label(Key,At+Slot*.65f,Y+3,.72f,FLinearColor(.98f,.80f,.43f));
    };
    Action(0,TEXT("Knockout"),TEXT("hand_fist"),TEXT("K"),TEXT("Omráčiť hliadku (K)"),[PC](){ PC->Arm(EOKOrder::Knockout); },
        PC->bArmed && PC->ArmedOrder==EOKOrder::Knockout,bFreeHands);
    const FName Stances[]={TEXT("footprints"),TEXT("move_right"),TEXT("chevron_down"),TEXT("minus")};
    const TCHAR* Keys[]={TEXT("W"),TEXT("R"),TEXT("C"),TEXT("V")};
    const int32 Stance=int32(Unit->Stance);
    Action(1,TEXT("Stance"),Stances[Stance],Keys[Stance],TEXT("Zmeniť postoj (W / R / C / V)"),[PC,Stance,bFreeHands]()
    {
        const int32 Next=(Stance+1)%4;
        PC->SetPartyStance(static_cast<EOKStance>(!bFreeHands && Next==1 ? 2 : Next));
    });
    Action(2,bPartisan ? FName(TEXT("Whistle")) : FName(TEXT("Heal")),bPartisan ? FName(TEXT("volume_2")) : FName(TEXT("heart_pulse")),
        bPartisan ? TEXT("Y") : TEXT("H"),bPartisan ? TEXT("Pískať (Y)") : TEXT("Ošetriť spojenca (H)"),
        [PC,bPartisan](){ if (bPartisan) PC->Whistle(); else PC->Arm(EOKOrder::Heal); },
        PC->bArmed && PC->ArmedOrder==EOKOrder::Heal,bFreeHands && (bPartisan || Unit->Medkits>0));
    if (!bPartisan) Label(FString::FromInt(Unit->Medkits),X+2*(Slot+Gap)+9,Y+Slot-15,.73f);
    Action(3,TEXT("Recon"),TEXT("eye"),TEXT("O"),TEXT("Prepínať zorné polia hliadok (O)"),[G](){ G->ToggleCones(); },G->bCones);
    Action(4,TEXT("Interact"),TEXT("hand"),TEXT("E"),TEXT("Interakcia (E)"),[PC](){ PC->Arm(EOKOrder::Interact); },
        PC->bArmed && PC->ArmedOrder==EOKOrder::Interact);

    Button(G->bTacticalPause ? TEXT("play") : TEXT("pause"),W-82,87,31,
        G->bTacticalPause ? TEXT("Pokračovať (medzerník)") : TEXT("Taktická pauza (medzerník)"),
        [G](){ G->TogglePause(); },G->bTacticalPause);
    Button(TEXT("menu"),W-47,87,31,TEXT("Menu (Esc)"),[G](){ G->ToggleMenu(); });
    if (!bInventoryOpen)
    {
        const float CameraX=W-47;
        auto CameraButton=[&](FName Id,FName Image,float AtY,const TCHAR* Tip,TFunction<void()> Action)
        {
            Button(Image,CameraX,AtY,31,Tip,MoveTemp(Action));
            Buttons.Last().Id=Id;
        };
        CameraButton(TEXT("CameraZoomIn"),TEXT("zoom_in"),127,TEXT("Priblížiť kameru"),[G](){ G->Orbit(0,0,-250); });
        CameraButton(TEXT("CameraZoomOut"),TEXT("zoom_out"),162,TEXT("Oddialiť kameru"),[G](){ G->Orbit(0,0,250); });
        CameraButton(TEXT("CameraLeft"),TEXT("rotate_ccw"),197,TEXT("Otočiť kameru doľava (Q)"),
            [G](){ G->Orbit(G->bSteppedCamera ? -45 : -8,0); });
        CameraButton(TEXT("CameraRight"),TEXT("rotate_cw"),232,TEXT("Otočiť kameru doprava (])"),
            [G](){ G->Orbit(G->bSteppedCamera ? 45 : 8,0); });
    }
    const float PackX=W-16-Slot;
    Button(TEXT("backpack"),PackX,Y,Slot,TEXT("Inventár a ďalšie akcie"),[this,PC](){ bInventoryOpen=!bInventoryOpen; if (bInventoryOpen) PC->bArmed=false; },bInventoryOpen);
    Buttons.Last().Id=TEXT("Inventory");
    if (bInventoryOpen)
    {
        const float PX=W-201, PY=Y-150;
        Plate(PX,PY,185,142,true);
        Panels.Add(FBox2D({PX,PY},{PX+185,PY+142}));
        Label(TEXT("INVENTÁR"),PX+12,PY+9,.91f,FLinearColor(.93f,.74f,.39f));
        Button(TEXT("x"),PX+150,PY+6,27,TEXT("Zavrieť inventár (Esc)"),[this](){ CloseInventory(); });
        Buttons.Last().Id=TEXT("CloseInventory");
        Label(FString::Printf(TEXT("Kamene   %d"),Unit->Distractions),PX+12,PY+32,.84f);
        Label(FString::Printf(TEXT("TNT   %s"),G->bHasTNT && !G->bObjectiveComplete ? TEXT("získané") : TEXT("—")),PX+12,PY+51,.84f);
        Label(FString::Printf(TEXT("Dokumenty   %s"),G->Mission().Goal==EOKMissionGoal::Documents && G->bObjectiveComplete ?
            TEXT("získané") : TEXT("—")),PX+12,PY+69,.84f);
        Button(TEXT("circle_dot"),PX+10,PY+97,35,TEXT("Hodiť kameň (F)"),[PC,this](){ bInventoryOpen=false; PC->Arm(EOKOrder::Distract); },
            false,bFreeHands && Unit->Distractions>0);
        Button(TEXT("link"),PX+53,PY+97,35,TEXT("Zviazať hliadku (G)"),[PC,this](){ bInventoryOpen=false; PC->Arm(EOKOrder::Bind); },false,bFreeHands);
        Buttons.Last().Id=TEXT("Bind");
        Button(TEXT("backpack"),PX+96,PY+97,35,TEXT("Preniesť alebo položiť telo (B)"),[PC,this](){ bInventoryOpen=false; PC->Arm(EOKOrder::Carry); });
        Button(TEXT("swords"),PX+139,PY+97,35,TEXT("Tichý útok (T)"),[PC,this](){ bInventoryOpen=false; PC->Arm(EOKOrder::Takedown); },false,bFreeHands);
    }
    const float ActiveW=W<580 ? 89 : Compact ? 104 : 204;
    Plate(16,Y-3,ActiveW,Slot+3,true);
    if (auto* Portrait=Texture(bPartisan ? TEXT("Partisan") : TEXT("Officer")))
        DrawTexture(Portrait,22,Y+3,Slot-7,Slot-9,bPartisan ? .395f : .385f,bPartisan ? .077f : .032f,
            bPartisan ? .23f : .245f,bPartisan ? .265f : .25f,FLinearColor::White,BLEND_Translucent);
    const float StatsX=16+Slot, HealthWidth=ActiveW-Slot-8;
    Label(Compact ? TEXT("HP") : Unit->DisplayName,StatsX,Y+6,.86f);
    Label(FString::Printf(TEXT("%s%.0f"),Compact ? TEXT("") : TEXT("HP  "),Unit->Health),StatsX,Y+(Slot<40 ? 15 : 21),.78f);
    DrawRect(FLinearColor(.23f,.16f,.08f),StatsX,Y+Slot-9,HealthWidth,4);
    DrawRect(Unit->Health>35 ? FLinearColor(.91f,.67f,.25f) : FLinearColor(.89f,.33f,.25f),
        StatsX,Y+Slot-9,HealthWidth*Unit->Health/100,4);
    Panels.Add(FBox2D({16,Y-3},{16+ActiveW,Y+Slot}));

    const float Width=FMath::Min(348.f,W-32);
    const float QueueX=(W-Width)/2, QueueY=Y-77;
    if (!bInventoryOpen) DrawOrderQueue(G,{QueueX,QueueY},Width);
    if (!bInventoryOpen && !G->bCommandMode && !G->ActiveSyncBatch)
    {
        Button(TEXT("layers"),PackX-41,Y+Slot-36,36,TEXT("Synchronizovaný plán (Z)"),
            [G,PC](){ PC->bArmed=false; G->ToggleCommandMode(); });
        Buttons.Last().Id=TEXT("CommandMode");
        Label(TEXT("Z"),PackX-18,Y+Slot-34,.68f,FLinearColor(.98f,.80f,.43f));
    }
    if (!bInventoryOpen && (G->bCommandMode || G->ActiveSyncBatch))
    {
        Button(TEXT("check"),QueueX+Width-36,QueueY-82,34,TEXT("Vykonať plán (Enter)"),[G](){ G->ExecutePlan(); },false,G->bCommandMode);
        Buttons.Last().Id=TEXT("ExecutePlan");
        Button(TEXT("x"),QueueX+Width-75,QueueY-82,34,TEXT("Zrušiť plán (Esc)"),
            [G](){ if(G->bCommandMode) G->CancelPlan(); else G->CancelSync(G->ActiveSyncBatch); });
    }
    const bool Rejected=G->CommandFeedbackOpacity()>0 && G->CommandFeedback.Accepted==0;
    const TCHAR* Prompt=TEXT("Vyber miesto");
    switch (PC->ArmedOrder)
    {
    case EOKOrder::Heal: Prompt=TEXT("Vyber zraneného spojenca"); break;
    case EOKOrder::Bind: Prompt=TEXT("Vyber omráčenú hliadku"); break;
    case EOKOrder::Takedown: case EOKOrder::Knockout: Prompt=TEXT("Vyber hliadku"); break;
    case EOKOrder::Carry: Prompt=TEXT("Vyber telo"); break;
    case EOKOrder::Interact: Prompt=TEXT("Vyber objekt"); break;
    default: break;
    }
    // Keep pause and planning state in the objective header. Show play feedback briefly.
    if (LastToastMessage!=G->Message)
    {
        LastToastMessage=G->Message;
        ToastTime=GetWorld()->GetRealTimeSeconds();
    }
    const bool Recent=GetWorld()->GetRealTimeSeconds()-ToastTime<4.0;
    const FString Toast=PC->bArmed && !Rejected ? FString(Prompt) : Recent || Rejected ? G->Message : FString();
    if (!bInventoryOpen && (!Toast.IsEmpty() || PC->bArmed))
    {
        const float TW=FMath::Min(340.f, W*.61f), TX=(W-TW)/2, TY=QueueY-45;
        Plate(TX,TY,TW,38,PC->bArmed);
        Wrap(Toast,TX+12,TY+6,TW-(PC->bArmed ? 52 : 24),.83f);
        if (PC->bArmed)
        {
            Button(TEXT("x"),TX+TW-36,TY+3,31,TEXT("Zrušiť výber cieľa (Esc)"),[PC](){ PC->bArmed=false; });
            Buttons.Last().Id=TEXT("CancelTarget");
        }
        Panels.Add(FBox2D({TX,TY},{TX+TW,TY+38}));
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

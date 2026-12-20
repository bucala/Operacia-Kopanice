#include "RealTime/OKRTHUD.h"
#include "RealTime/OKRTGameMode.h"
#include "RealTime/OKRTPlayerController.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"

bool AOKRTHUD::FindButton(FName Id,FVector2D& Center) const
{
    for (const auto& B:Buttons) if (B.Id==Id) { Center=B.Bounds.GetCenter(); return true; }
    return false;
}
void AOKRTHUD::ResetMenuFocus(FName Restore)
{
    FocusedMenuButton=Restore;
    bMenuButtonsReady=false;
}

void AOKRTHUD::ShowControlsTab()
{
    OptionsTab=3;
    ResetMenuFocus(TEXT("OptionsTab3"));
}

void AOKRTHUD::CycleMenuFocus(bool bReverse)
{
    if (!bMenuButtonsReady) return;
    TArray<FName,TInlineAllocator<24>> Enabled;
    for (const FButton& Button:Buttons)
        if (Button.bEnabled && !Button.Id.IsNone()) Enabled.Add(Button.Id);
    if (Enabled.IsEmpty()) return;
    const int32 Current=Enabled.IndexOfByKey(FocusedMenuButton);
    const int32 Next=Current==INDEX_NONE ? (bReverse ? Enabled.Num()-1 : 0) :
        (Current+(bReverse ? -1 : 1)+Enabled.Num())%Enabled.Num();
    FocusedMenuButton=Enabled[Next];
}

void AOKRTHUD::MoveMenuFocus(FVector2D Direction)
{
    if (!bMenuButtonsReady) return;
    const FButton* Current=Buttons.FindByPredicate([this](const FButton& Button)
    { return Button.bEnabled && Button.Id==FocusedMenuButton; });
    if (!Current)
    {
        CycleMenuFocus(Direction.X<0 || Direction.Y<0);
        return;
    }
    const FVector2D Origin=Current->Bounds.GetCenter();
    double Best=TNumericLimits<double>::Max();
    for (const FButton& Button:Buttons)
    {
        if (!Button.bEnabled || Button.Id.IsNone()) continue;
        const FVector2D Delta=Button.Bounds.GetCenter()-Origin;
        const double Ahead=FVector2D::DotProduct(Delta,Direction);
        if (Ahead<=1.) continue;
        const double Side=FMath::Abs(FVector2D::CrossProduct(Delta,Direction));
        const double Score=Ahead+3.*Side;
        if (Score>=Best) continue;
        Best=Score;
        FocusedMenuButton=Button.Id;
    }
}

void AOKRTHUD::ActivateMenuFocus()
{
    if (!bMenuButtonsReady || FocusedMenuButton.IsNone()) return;
    const FButton* Button=Buttons.FindByPredicate([this](const FButton& Candidate)
    { return Candidate.bEnabled && Candidate.Id==FocusedMenuButton; });
    if (Button && Button->Action)
    {
        auto Action=Button->Action;
        Action();
    }
}

void AOKRTHUD::MenuAction(FName Id,FName Image,const FString& Text,FVector2D P,FVector2D Size,TFunction<void()> Action,bool Active)
{
    const FBox2D Bounds(P,P+Size);
    float X=0,Y=0;
    const bool Hover=PlayerOwner->GetMousePosition(X,Y) && Bounds.IsInsideOrOn(FVector2D(X,Y));
    Plate(P.X,P.Y,Size.X,Size.Y,Active,true);
    if (Hover && !Active)
        DrawLine(P.X+18,P.Y+Size.Y-4,P.X+Size.X-18,P.Y+Size.Y-4,FLinearColor(.91f,.69f,.35f),1);
    if (Id==FocusedMenuButton)
        DrawLine(P.X+18,P.Y+3,P.X+Size.X-18,P.Y+3,FLinearColor(1.f,.90f,.65f),2);
    if (!Image.IsNone()) Icon(Image,P.X+10,P.Y+(Size.Y-22)/2,22,FLinearColor(.92f,.74f,.38f));
    Label(Text,P.X+(Image.IsNone() ? 12 : 44),P.Y+(Size.Y-16)/2,1.f,
        Active ? FLinearColor(1.f,.88f,.60f) : FLinearColor(.89f,.85f,.77f));
    Buttons.Add({Bounds,MoveTemp(Action),Text,Id});
}
void AOKRTHUD::DrawMenu(AOKRTGameMode* G,float W,float H)
{
    Buttons.Reset(); Panels.Reset(); Panels.Add(FBox2D(FVector2D::ZeroVector,FVector2D(W,H)));
    DrawRect(FLinearColor(.010f,.011f,.013f,.88f),0,0,W,H);
    const bool Compact=W<800;
    const float MW=FMath::Min(920.f,W-40),MX=(W-MW)/2;
    const float Top=FMath::Max(14.f,(H-650)/2);
    const float Footer=FMath::Min(H-58,Top+600);
    const FLinearColor Gold(.94f,.74f,.39f);
    const float HeaderHeight=Compact ? 65 : 91;
    Plate(MX,Top,MW,HeaderHeight);
    Label(TEXT("OPERÁCIA KOPANICE"),MX+20,Top+(HeaderHeight-24)/2,Compact ? 1.65f : 2.15f,Gold);
    Label(TEXT("Tab / šípky   Enter   Esc   F1"),MX+MW-152,Top+HeaderHeight-19,.77f,Gold);
    const float X=MX,Y=Top+HeaderHeight+14;
    const float RowW=Compact ? MW : 370;
    auto Page=[G](EOKMenuPage P) { G->OpenMenuPage(P); };
    auto Row=[&](FName Id,FName Image,const FString& Text,float DY,TFunction<void()> Action,bool Active=false)
    { MenuAction(Id,Image,Text,FVector2D(X,Y+DY),FVector2D(RowW,44),MoveTemp(Action),Active); };
    auto Back=[&]()
    { MenuAction(TEXT("MenuBack"),TEXT("undo_2"),TEXT("Späť"),FVector2D(X,Footer),FVector2D(120,40),[G](){ G->MenuBack(); }); };
    // The existing options flag is retained for older Blueprint/test callers.
    const EOKMenuPage Current=G->bOptions ? EOKMenuPage::Options : G->MenuPage;
    if (Current==EOKMenuPage::Pause)
    {
        const bool Ended=G->bWon || G->bLost;
        Label(G->bFrontEnd ? TEXT("Hlavné menu") : G->bWon ? TEXT("Operácia úspešná") : G->bLost ? TEXT("Tím bol odhalený") : TEXT("Operácia pozastavená"),X,Y,1.3f,Gold);
        int32 Index=0;
        const int32 Rows=5+int32(!G->bFrontEnd)+2*int32(!G->bFrontEnd && !Ended)+int32(G->bWon && G->MissionId+1<OKMissions::Count);
        const float Spacing=FMath::Min(52.f,(Footer-Y-50)/Rows);
        auto PauseRow=[&](FName Id,FName Image,const FString& Text,TFunction<void()> Action,bool Enabled=true)
        {
            MenuAction(Id,Image,Text,FVector2D(X,Y+42+Spacing*Index++),FVector2D(RowW,Spacing-6),MoveTemp(Action));
            Buttons.Last().bEnabled=Enabled;
            if (!Enabled) DrawRect(FLinearColor(.016f,.013f,.01f,.70f),X,Y+42+Spacing*(Index-1),RowW,Spacing-6);
        };
        if (!G->bFrontEnd && !Ended) PauseRow(TEXT("Resume"),TEXT("play"),TEXT("Pokračovať v misii"),[G](){ G->MenuBack(); });
        if (G->bWon && G->MissionId+1<OKMissions::Count)
            PauseRow(TEXT("NextMission"),TEXT("move_right"),TEXT("Ďalšia operácia"),[G](){ G->PreviewMission=G->MissionId+1; G->OpenMenuPage(EOKMenuPage::Briefing); });
        PauseRow(TEXT("Missions"),TEXT("grid_2x2"),TEXT("Výber misie"),[Page](){ Page(EOKMenuPage::Missions); });
        PauseRow(TEXT("Options"),TEXT("settings"),TEXT("Nastavenia"),[Page](){ Page(EOKMenuPage::Options); });
        PauseRow(TEXT("Controls"),TEXT("grid_2x2"),TEXT("Ovládanie (F1)"),[G,this]()
        {
            G->OpenMenuPage(EOKMenuPage::Options);
            ShowControlsTab();
        });
        if (!G->bFrontEnd && !Ended) PauseRow(TEXT("SaveMission"),TEXT("save"),TEXT("Uložiť rozpracovanú misiu"),[G](){ G->QuickSave(); });
        PauseRow(TEXT("LoadMission"),TEXT("folder_open"),TEXT("Obnoviť uloženú misiu"),[G](){ G->QuickLoad(); },G->HasQuickSave());
        if (!G->bFrontEnd) PauseRow(TEXT("Restart"),TEXT("rotate_ccw"),TEXT("Restart misie"),[Page](){ Page(EOKMenuPage::ConfirmRestart); });
        PauseRow(TEXT("Quit"),TEXT("menu"),TEXT("Ukončiť hru"),[Page](){ Page(EOKMenuPage::ConfirmQuit); });
        if (!Compact)
        {
            const float RX=X+420;
            Label(G->Mission().Name,RX,Y+42,1.25f,Gold);
            Wrap(G->Mission().Briefing,RX,Y+82,MW-420,1.05f);
            Label(G->bWon ? TEXT("Výsledok • tím evakuovaný") : G->Mission().Setting,RX,Y+250,1.f,FLinearColor(.63f,.77f,.7f));
        }
    }
    else if (Current==EOKMenuPage::Missions)
    {
        const auto& M=OKMissions::Get(G->PreviewMission);
        const bool Stacked=W<620;
        const float Column=Stacked ? MW : (MW-18)*.5f;
        const float Right=Stacked ? X : X+Column+18;
        Plate(X+MW*.30f,Y,MW*.40f,30,true,true);
        Label(TEXT("OPERÁCIE"),X+MW*.30f+22,Y+7,1.f,Gold);
        const float SelectorY=Y+36;
        auto Browse=[G](int32 Direction)
        {
            G->PreviewMission=(G->PreviewMission+Direction+OKMissions::Count)%OKMissions::Count;
        };
        MenuAction(TEXT("PreviousRegion"),TEXT("arrow_left"),TEXT(""),{X,SelectorY},{44,32},[Browse](){ Browse(-1); });
        MenuAction(TEXT("NextRegion"),TEXT("arrow_right"),TEXT(""),{X+Column-44,SelectorY},{44,32},[Browse](){ Browse(1); });
        const TCHAR* Regions[]={TEXT("Myjavské kopanice"),TEXT("Biele Karpaty"),TEXT("Kopaničiarska osada")};
        Label(Regions[M.Id],X+56,SelectorY+8,Compact ? .80f : 1.f,Gold);
        const float Thumb=(Column-12)/3;
        const float TileY=SelectorY+37;
        const float TileHeight=Stacked ? 48 : 63;
        for (int32 I=0;I<OKMissions::Count;++I)
        {
            const float TX=X+I*(Thumb+6);
            MenuAction(FName(*FString::Printf(TEXT("Mission%d"),I)),NAME_None,TEXT(""),{TX,TileY},{Thumb,TileHeight},
                [G,I](){ G->PreviewMission=I; },M.Id==I);
            MissionPreview(I,TX+15,TileY+5,Thumb-30,TileHeight-13,M.Id==I);
            Plate(TX+14,TileY+TileHeight-21,35,17,M.Id==I,true);
            Label(FString::Printf(TEXT("%02d"),I+1),TX+23,TileY+TileHeight-19,.73f,Gold);
        }
        if (!Stacked)
        {
            Plate(X,TileY+TileHeight+12,Column,29,false,true);
            Label(TEXT("Štandardný režim"),X+17,TileY+TileHeight+19,.88f);
        }
        const float DetailY=Stacked ? TileY+TileHeight+7 : SelectorY;
        const float DetailH=Footer-DetailY-7;
        Plate(Right,DetailY,Column,DetailH);
        const float ImageH=FMath::Clamp(DetailH-(Stacked ? 130.f : 185.f),26.f,155.f);
        MissionPreview(M.Id,Right+10,DetailY+10,Column-20,ImageH,true);
        const float TextY=DetailY+ImageH+16;
        Label(TEXT("MISIA"),Right+12,TextY,.76f,Gold);
        Label(M.Name,Right+12,TextY+15,Compact ? .87f : 1.05f);
        Label(TEXT("CIEĽ"),Right+12,TextY+37,.76f,Gold);
        const TCHAR* Goals[]={TEXT("Získajte TNT, prejdite cez most a aktivujte detonátor."),
            TEXT("Získajte dokumenty z tábora a odveďte tím k východu."),
            TEXT("Vyraďte veliteľské stanovište a ustúpte s celým tímom.")};
        Wrap(Goals[M.Id],Right+12,TextY+52,Column-24,.86f);
        const FString Progress=G->MissionCompleted(M.Id) ? TEXT("Postup   1 / 1") : TEXT("Postup   0 / 1");
        if (Stacked)
        {
            Label(TEXT("Štandardný režim"),Right+12,Footer-32,.77f,Gold);
            Label(Progress,Right+Column-88,Footer-32,.77f,Gold);
            MenuAction(TEXT("Deploy"),TEXT("play"),TEXT("ŠTART HRY"),{Right+Column-155,Footer},{155,40},
                [G](){ G->StartMission(G->PreviewMission); },true);
        }
        else
        {
            Label(Progress,Right+12,Footer-63,.8f,Gold);
            MenuAction(TEXT("Deploy"),TEXT("play"),TEXT("ŠTART HRY"),{Right+10,Footer-48},{Column-20,34},
                [G](){ G->StartMission(G->PreviewMission); },true);
        }
        const FVector2D BriefingPosition=Stacked ? FVector2D(X+128,Footer) : FVector2D(Right+10,Footer-103);
        const float BriefingHeight=Stacked ? 40 : 28;
        MenuAction(TEXT("ReadBriefing"),NAME_None,TEXT("Brífing"),BriefingPosition,{104,BriefingHeight},
            [G](){ G->OpenMenuPage(EOKMenuPage::Briefing); });
        Back();
    }
    else if (Current==EOKMenuPage::Briefing)
    {
        const auto& Mission=OKMissions::Get(G->PreviewMission);
        const float PanelHeight=Footer-Y-9;
        const float ImageHeight=FMath::Clamp(PanelHeight-173.f,64.f,226.f);
        Plate(X,Y,MW,PanelHeight);
        MissionPreview(Mission.Id,X+12,Y+12,MW-24,ImageHeight,true);
        const float TextY=Y+ImageHeight+23;
        Label(Mission.Name,X+17,TextY,Compact ? 1.08f : 1.31f,Gold);
        Label(Mission.Setting,X+17,TextY+25,.82f,FLinearColor(.78f,.73f,.64f));
        Label(TEXT("BRÍFING"),X+17,TextY+45,.83f,Gold);
        Wrap(Mission.Briefing,X+17,TextY+63,MW-34,Compact ? .91f : 1.06f);
        Back();
        MenuAction(TEXT("Deploy"),TEXT("play"),TEXT("ŠTART HRY"),{X+MW-155,Footer},{155,40},
            [G](){ G->StartMission(G->PreviewMission); },true);
    }
    else if (Current==EOKMenuPage::Options)
    {
        const TCHAR* Tabs[]={TEXT("Obraz"),TEXT("Kamera"),TEXT("Rozhranie"),TEXT("Ovládanie")};
        for (int32 I=0;I<UE_ARRAY_COUNT(Tabs);++I)
            MenuAction(FName(*FString::Printf(TEXT("OptionsTab%d"),I)),NAME_None,Tabs[I],FVector2D(X+I*(MW/4),Y),FVector2D(MW/4-4,40),[this,I](){ OptionsTab=I; },OptionsTab==I);
        auto Toggle=[&](FName Id,const TCHAR* Text,float DY,bool Value,TFunction<void()> Action)
        {
            Row(Id,NAME_None,Text,DY,MoveTemp(Action),Value);
            DrawRect(Value ? FLinearColor(.58f,.39f,.14f) : FLinearColor(.13f,.13f,.14f),X+RowW-48,Y+DY+13,34,18);
            DrawRect(FLinearColor(.9f,.94f,.88f),X+RowW-45+(Value ? 16 : 0),Y+DY+16,12,12);
        };
        if (OptionsTab==0)
        {
            Label(TEXT("Kvalita renderovania"),X,Y+65,1.05f,Gold);
            const TCHAR* Names[]={TEXT("Nízka"),TEXT("Stredná"),TEXT("Vysoká"),TEXT("Ultra")};
            for (int32 I=0;I<4;++I)
                MenuAction(FName(*FString::Printf(TEXT("Quality%d"),I)),NAME_None,Names[I],FVector2D(X+I*MW/4,Y+98),FVector2D(MW/4-4,42),[G,I](){ while (G->Quality!=I) G->CycleQuality(); },G->Quality==I);
            Label(TEXT("Windows / Lumen / Nanite"),X,Y+169,.95f,FLinearColor(.76f,.68f,.53f));
        }
        if (OptionsTab==1)
        {
            Toggle(TEXT("CameraMode"),TEXT("Otáčanie po 45 stupňoch"),64,G->bSteppedCamera,[G](){ G->bSteppedCamera=!G->bSteppedCamera; G->SavePreferences(); });
            Label(FString::Printf(TEXT("Citlivosť kamery: %.2f"),G->CameraSensitivity),X,Y+142,1.05f,Gold);
            MenuAction(TEXT("SensitivityDown"),TEXT("minus"),TEXT(""),FVector2D(X,Y+178),FVector2D(44,44),[G](){ G->CameraSensitivity=FMath::Max(.5f,G->CameraSensitivity-.25f); G->SavePreferences(); });
            MenuAction(TEXT("SensitivityUp"),TEXT("zoom_in"),TEXT(""),FVector2D(X+56,Y+178),FVector2D(44,44),[G](){ G->CameraSensitivity=FMath::Min(2.f,G->CameraSensitivity+.25f); G->SavePreferences(); });
        }
        if (OptionsTab==2)
        {
            const float RowStep=FMath::Min(56.f,(Footer-Y-118)/3);
            Toggle(TEXT("Cones"),TEXT("Zorné kužele"),64,G->bCones,[G](){ G->ToggleCones(); });
            Toggle(TEXT("Routes"),TEXT("Trasy rozkazov"),64+RowStep,G->bPathPreview,[G](){ G->bPathPreview=!G->bPathPreview; G->SavePreferences(); });
            Toggle(TEXT("Markers"),TEXT("Značky cieľov"),64+RowStep*2,G->bObjectiveMarkers,[G](){ G->bObjectiveMarkers=!G->bObjectiveMarkers; G->SavePreferences(); });
            Toggle(TEXT("PartyMarkers"),TEXT("Značky tímu"),64+RowStep*3,G->bPartyMarkers,[G](){ G->bPartyMarkers=!G->bPartyMarkers; G->SavePreferences(); });
        }
        if (OptionsTab==3)
        {
            const TCHAR* Keys[]={TEXT("1 / 2 / 3"),TEXT("Ľavé / pravé tlačidlo"),TEXT("Shift + klik"),TEXT("Medzerník / Esc"),
                TEXT("W / R / C / V"),TEXT("E / F / B"),TEXT("K / G / T"),TEXT("Y / H"),TEXT("Z / Enter"),TEXT("O / F5 / F9")};
            const TCHAR* Actions[]={TEXT("Člen tímu / celý tím"),TEXT("Rozkaz / výber jednotky"),TEXT("Pridať rozkaz do fronty"),
                TEXT("Pauza / zrušiť výber alebo otvoriť menu"),TEXT("Chôdza / beh / prikrčenie / plazenie"),
                TEXT("Interakcia / kameň / prenášanie"),TEXT("Omráčiť / zviazať / tichý útok"),TEXT("Pískanie partizána / ošetrenie dôstojníkom"),TEXT("Naplánovať / vykonať synchronizované akcie"),
                TEXT("Zorné polia / uložiť / načítať hru")};
            const float Start=Y+52;
            const float LineHeight=FMath::Min(32.f,(Footer-Start-8)/UE_ARRAY_COUNT(Keys));
            const float KeyWidth=Compact ? 135.f : 180.f;
            for (int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
            {
                const float LineY=Start+I*LineHeight;
                Plate(X,LineY,MW,LineHeight-1,false,true);
                Label(Keys[I],X+8,LineY+4,Compact ? .74f : .90f,Gold);
                Wrap(Actions[I],X+KeyWidth,LineY+4,MW-KeyWidth-8,Compact ? .73f : .90f);
            }
        }
        Back();
        if (OptionsTab!=3)
            MenuAction(TEXT("ApplyOptions"),TEXT("check"),TEXT("POUŽIŤ"),{X+MW-142,Footer},{142,40},
                [G](){ G->SavePreferences(); G->MenuBack(); },true);
    }
    else
    {
        const bool Restarting=Current==EOKMenuPage::ConfirmRestart;
        Label(Restarting ? TEXT("Reštartovať aktuálnu misiu?") : TEXT("Ukončiť hru?"),X,Y,1.3f,Gold);
        Wrap(TEXT("Rozpracovaný postup tejto misie sa stratí. Dokončené operácie a nastavenia zostanú uložené."),X,Y+54,MW,1.05f);
        Back();
        MenuAction(TEXT("Confirm"),Restarting ? TEXT("rotate_ccw") : TEXT("menu"),Restarting ? TEXT("Reštartovať") : TEXT("Ukončiť"),FVector2D(X+MW-180,Footer),FVector2D(180,40),[G,Restarting,this](){ if (Restarting) G->Restart(); else PlayerOwner->ConsoleCommand(TEXT("quit")); });
    }
    bMenuButtonsReady=true;
}

void AOKRTHUD::MissionPreview(int32 Index,float X,float Y,float Width,float Height,bool Active)
{
    if (auto* Preview=Texture(FName(*FString::Printf(TEXT("MissionPreview%d"),Index))))
    {
        const float Ratio=Width/Height;
        const float ImageRatio=float(Preview->GetSizeX())/Preview->GetSizeY();
        const float U=FMath::Min(1.f,Ratio/ImageRatio), V=FMath::Min(1.f,ImageRatio/Ratio);
        DrawTexture(Preview,X,Y,Width,Height,(1-U)/2,(1-V)/2,U,V,
            Active ? FLinearColor::White : FLinearColor(.53f,.52f,.49f),BLEND_Translucent);
    }
}

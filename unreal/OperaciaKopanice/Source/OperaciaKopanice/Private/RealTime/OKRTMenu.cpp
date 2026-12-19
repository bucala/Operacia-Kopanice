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
void AOKRTHUD::MenuAction(FName Id,FName Image,const FString& Text,FVector2D P,FVector2D Size,TFunction<void()> Action,bool Active)
{
    const FBox2D Bounds(P,P+Size);
    float X=0,Y=0;
    const bool Hover=PlayerOwner->GetMousePosition(X,Y) && Bounds.IsInsideOrOn(FVector2D(X,Y));
    const FLinearColor Border=Active ? FLinearColor(.91f,.67f,.27f) :
        Hover ? FLinearColor(.68f,.48f,.22f) : FLinearColor(.24f,.18f,.10f);
    DrawRect(Border,P.X,P.Y,Size.X,Size.Y);
    DrawRect(Active ? FLinearColor(.18f,.105f,.034f) : Hover ? FLinearColor(.105f,.071f,.031f) :
        FLinearColor(.034f,.028f,.022f),P.X+1,P.Y+1,Size.X-2,Size.Y-2);
    DrawRect(Border,P.X+1,P.Y+2,Active || Hover ? 4 : 2,Size.Y-4);
    if (!Image.IsNone()) Icon(Image,P.X+10,P.Y+(Size.Y-22)/2,22,FLinearColor(.92f,.74f,.38f));
    Label(Text,P.X+(Image.IsNone() ? 12 : 44),P.Y+(Size.Y-16)/2,1.f,
        Active ? FLinearColor(1.f,.88f,.60f) : FLinearColor(.89f,.85f,.77f));
    Buttons.Add({Bounds,MoveTemp(Action),Text,Id});
}
void AOKRTHUD::DrawMenu(AOKRTGameMode* G,float W,float H)
{
    Buttons.Reset(); Panels.Reset(); Panels.Add(FBox2D(FVector2D::ZeroVector,FVector2D(W,H)));
    DrawRect(FLinearColor(.012f,.008f,.005f,.84f),0,0,W,H);
    const bool Compact=W<800;
    const float MW=FMath::Min(920.f,W-40),MX=(W-MW)/2;
    const float Top=FMath::Max(14.f,(H-650)/2);
    const float Footer=FMath::Min(H-58,Top+600);
    const FLinearColor Gold(.94f,.74f,.39f);
    const float HeaderHeight=Compact ? 65 : 91;
    DrawRect(FLinearColor(.012f,.010f,.008f,.97f),MX,Top,MW,HeaderHeight);
    DrawRect(Gold,MX,Top,MW,2);
    if (auto* Logo=Texture(TEXT("OperaciaLogo")))
    {
        const float LogoHeight=HeaderHeight-8;
        const float LogoWidth=LogoHeight*Logo->GetSizeX()/Logo->GetSizeY();
        DrawTexture(Logo,MX+12,Top+4,LogoWidth,LogoHeight,0,0,1,1,FLinearColor::White,BLEND_Translucent);
    }
    else Label(TEXT("OPERÁCIA KOPANICE"),MX+12,Top+20,1.3f,Gold);
    if (W>=600) Label(TEXT("ZIMA 1944"),MX+MW-96,Top+HeaderHeight-23,.91f,Gold);
    const float X=MX,Y=Top+HeaderHeight+14;
    const float RowW=Compact ? MW : 370;
    auto Page=[G](EOKMenuPage P) { G->OpenMenuPage(P); };
    auto Row=[&](FName Id,FName Image,const FString& Text,float DY,TFunction<void()> Action,bool Active=false)
    { MenuAction(Id,Image,Text,FVector2D(X,Y+DY),FVector2D(RowW,44),MoveTemp(Action),Active); };
    auto Back=[&]()
    { MenuAction(TEXT("MenuBack"),TEXT("undo_2"),TEXT("Spat"),FVector2D(X,Footer),FVector2D(120,40),[G](){ G->MenuBack(); }); };
    // The existing options flag is retained for older Blueprint/test callers.
    const EOKMenuPage Current=G->bOptions ? EOKMenuPage::Options : G->MenuPage;
    if (Current==EOKMenuPage::Pause)
    {
        const bool Ended=G->bWon || G->bLost;
        Label(G->bFrontEnd ? TEXT("Hlavne menu") : G->bWon ? TEXT("Operacia uspesna") : G->bLost ? TEXT("Tim bol odhaleny") : TEXT("Operacia pozastavena"),X,Y,1.3f,Gold);
        int32 Index=0;
        const int32 Rows=4+int32(!G->bFrontEnd)+2*int32(!G->bFrontEnd && !Ended)+int32(G->bWon && G->MissionId+1<OKMissions::Count);
        const float Spacing=FMath::Min(52.f,(Footer-Y-50)/Rows);
        auto PauseRow=[&](FName Id,FName Image,const FString& Text,TFunction<void()> Action,bool Enabled=true)
        {
            MenuAction(Id,Image,Text,FVector2D(X,Y+42+Spacing*Index++),FVector2D(RowW,Spacing-6),MoveTemp(Action));
            Buttons.Last().bEnabled=Enabled;
            if (!Enabled) DrawRect(FLinearColor(.016f,.013f,.01f,.70f),X,Y+42+Spacing*(Index-1),RowW,Spacing-6);
        };
        if (!G->bFrontEnd && !Ended) PauseRow(TEXT("Resume"),TEXT("play"),TEXT("Pokracovat v misii"),[G](){ G->MenuBack(); });
        if (G->bWon && G->MissionId+1<OKMissions::Count)
            PauseRow(TEXT("NextMission"),TEXT("move_right"),TEXT("Dalsia operacia"),[G](){ G->PreviewMission=G->MissionId+1; G->OpenMenuPage(EOKMenuPage::Briefing); });
        PauseRow(TEXT("Missions"),TEXT("grid_2x2"),TEXT("Vyber misie"),[Page](){ Page(EOKMenuPage::Missions); });
        PauseRow(TEXT("Options"),TEXT("settings"),TEXT("Nastavenia"),[Page](){ Page(EOKMenuPage::Options); });
        if (!G->bFrontEnd && !Ended) PauseRow(TEXT("SaveMission"),TEXT("save"),TEXT("Ulozit rozpracovanu misiu"),[G](){ G->QuickSave(); });
        PauseRow(TEXT("LoadMission"),TEXT("folder_open"),TEXT("Obnovit ulozenu misiu"),[G](){ G->QuickLoad(); },G->HasQuickSave());
        if (!G->bFrontEnd) PauseRow(TEXT("Restart"),TEXT("rotate_ccw"),TEXT("Restart misie"),[Page](){ Page(EOKMenuPage::ConfirmRestart); });
        PauseRow(TEXT("Quit"),TEXT("menu"),TEXT("Ukoncit hru"),[Page](){ Page(EOKMenuPage::ConfirmQuit); });
        if (!Compact)
        {
            const float RX=X+420;
            Label(G->Mission().Name,RX,Y+42,1.25f,Gold);
            Wrap(G->Mission().Briefing,RX,Y+82,MW-420,1.05f);
            Label(G->bWon ? TEXT("Vysledok: tim evakuovany") : G->Mission().Setting,RX,Y+250,1.f,FLinearColor(.63f,.77f,.7f));
        }
    }
    else if (Current==EOKMenuPage::Missions)
    {
        Label(TEXT("Operacie"),X,Y,1.35f,Gold);
        for (int32 I=0;I<OKMissions::Count;++I)
        {
            const auto& M=OKMissions::Get(I);
            const float RY=Y+44+I*(H<650 ? 78 : 102);
            MenuAction(FName(*FString::Printf(TEXT("Mission%d"),I)),TEXT("move_right"),M.Name,FVector2D(X,RY),FVector2D(MW,48),
                [G,I](){ G->PreviewMission=I; G->OpenMenuPage(EOKMenuPage::Briefing); },G->MissionId==I);
            Label(M.Setting,X+12,RY+55,.95f,FLinearColor(.76f,.68f,.53f));
            Label(G->MissionCompleted(I) ? TEXT("SPLNENA") : I==G->MissionId && !G->bFrontEnd ? TEXT("AKTUALNA") : TEXT("DOSTUPNA"),X+(H<650 ? MW-105 : 12),RY+(H<650 ? 55 : 75),.8f,Gold);
        }
        Back();
    }
    else if (Current==EOKMenuPage::Briefing)
    {
        const auto& M=OKMissions::Get(G->PreviewMission);
        Label(M.Name,X,Y,1.3f,Gold);
        Label(M.Setting,X,Y+30,1.f,FLinearColor(.76f,.68f,.53f));
        Wrap(M.Briefing,X,Y+72,MW,1.1f);
        Label(TEXT("NASADENY TIM"),X,FMath::Min(Y+236,Footer-59),.9f,Gold);
        Label(TEXT("Partizan / Dostojnik"),X,FMath::Min(Y+270,Footer-35),1.f);
        if (H>=650) Label(M.Id==0 ? TEXT("Kompaktna osada") : TEXT("Lesna oblast / 86.4 x 86.4 m"),X,Y+350,.95f,FLinearColor(.76f,.68f,.53f));
        Back();
        MenuAction(TEXT("Deploy"),TEXT("play"),TEXT("Nasadit tim"),FVector2D(X+MW-180,Footer),FVector2D(180,40),[G](){ G->StartMission(G->PreviewMission); },true);
    }
    else if (Current==EOKMenuPage::Options)
    {
        const TCHAR* Tabs[]={TEXT("Obraz"),TEXT("Kamera"),TEXT("Rozhranie"),TEXT("Ovládanie")};
        for (int32 I=0;I<UE_ARRAY_COUNT(Tabs);++I)
            MenuAction(FName(*FString::Printf(TEXT("OptionsTab%d"),I)),NAME_None,Tabs[I],FVector2D(X+I*(MW/4),Y),FVector2D(MW/4-4,40),[this,I](){ OptionsTab=I; },OptionsTab==I);
        auto Toggle=[&](FName Id,const TCHAR* Text,float DY,bool Value,TFunction<void()> Action)
        {
            Row(Id,NAME_None,Text,DY,MoveTemp(Action),Value);
            DrawRect(Value ? FLinearColor(.34f,.62f,.48f) : FLinearColor(.2f,.25f,.23f),X+RowW-48,Y+DY+13,34,18);
            DrawRect(FLinearColor(.9f,.94f,.88f),X+RowW-45+(Value ? 16 : 0),Y+DY+16,12,12);
        };
        if (OptionsTab==0)
        {
            Label(TEXT("Kvalita renderovania"),X,Y+65,1.05f,Gold);
            const TCHAR* Names[]={TEXT("Nizka"),TEXT("Stredna"),TEXT("Vysoka"),TEXT("Ultra")};
            for (int32 I=0;I<4;++I)
                MenuAction(FName(*FString::Printf(TEXT("Quality%d"),I)),NAME_None,Names[I],FVector2D(X+I*MW/4,Y+98),FVector2D(MW/4-4,42),[G,I](){ while (G->Quality!=I) G->CycleQuality(); },G->Quality==I);
            Label(TEXT("Windows / Lumen / Nanite"),X,Y+169,.95f,FLinearColor(.76f,.68f,.53f));
        }
        if (OptionsTab==1)
        {
            Toggle(TEXT("CameraMode"),TEXT("Otacanie po 45 stupnoch"),64,G->bSteppedCamera,[G](){ G->bSteppedCamera=!G->bSteppedCamera; G->SavePreferences(); });
            Label(FString::Printf(TEXT("Citlivost kamery: %.2f"),G->CameraSensitivity),X,Y+142,1.05f,Gold);
            MenuAction(TEXT("SensitivityDown"),TEXT("minus"),TEXT(""),FVector2D(X,Y+178),FVector2D(44,44),[G](){ G->CameraSensitivity=FMath::Max(.5f,G->CameraSensitivity-.25f); G->SavePreferences(); });
            MenuAction(TEXT("SensitivityUp"),TEXT("zoom_in"),TEXT(""),FVector2D(X+56,Y+178),FVector2D(44,44),[G](){ G->CameraSensitivity=FMath::Min(2.f,G->CameraSensitivity+.25f); G->SavePreferences(); });
        }
        if (OptionsTab==2)
        {
            Toggle(TEXT("Cones"),TEXT("Zorne kuzele"),64,G->bCones,[G](){ G->ToggleCones(); });
            Toggle(TEXT("Routes"),TEXT("Trasy rozkazov"),120,G->bPathPreview,[G](){ G->bPathPreview=!G->bPathPreview; G->SavePreferences(); });
            Toggle(TEXT("Markers"),TEXT("Znacky cielov"),176,G->bObjectiveMarkers,[G](){ G->bObjectiveMarkers=!G->bObjectiveMarkers; G->SavePreferences(); });
            Toggle(TEXT("PartyMarkers"),TEXT("Znacky timu"),232,G->bPartyMarkers,[G](){ G->bPartyMarkers=!G->bPartyMarkers; G->SavePreferences(); });
        }
        if (OptionsTab==3)
        {
            const TCHAR* Keys[]={TEXT("1 / 2 / 3"),TEXT("Ľavé / pravé tlačidlo"),TEXT("Shift + klik"),TEXT("Medzerník / Esc"),
                TEXT("W / R / C / V"),TEXT("E / F / B"),TEXT("K / G / T"),TEXT("Y / H"),TEXT("Z / Enter"),TEXT("F5 / F9")};
            const TCHAR* Actions[]={TEXT("Člen tímu / celý tím"),TEXT("Rozkaz / výber jednotky"),TEXT("Pridať rozkaz do fronty"),
                TEXT("Pauza / zrušiť výber alebo otvoriť menu"),TEXT("Chôdza / beh / prikrčenie / plazenie"),
                TEXT("Interakcia / kameň / prenášanie"),TEXT("Omráčiť / zviazať / tichý útok"),TEXT("Pískanie partizána / ošetrenie dôstojníkom"),TEXT("Naplánovať / vykonať synchronizované akcie"),
                TEXT("Uložiť / načítať hru")};
            const float Start=Y+52;
            const float LineHeight=FMath::Min(32.f,(Footer-Start-8)/UE_ARRAY_COUNT(Keys));
            const float KeyWidth=Compact ? 135.f : 180.f;
            for (int32 I=0;I<UE_ARRAY_COUNT(Keys);++I)
            {
                const float LineY=Start+I*LineHeight;
                DrawRect(FLinearColor(.046f,.033f,.019f,I%2 ? .72f : .91f),X,LineY,MW,LineHeight-1);
                Label(Keys[I],X+8,LineY+4,Compact ? .74f : .90f,Gold);
                Wrap(Actions[I],X+KeyWidth,LineY+4,MW-KeyWidth-8,Compact ? .73f : .90f);
            }
        }
        Back();
    }
    else
    {
        const bool Restarting=Current==EOKMenuPage::ConfirmRestart;
        Label(Restarting ? TEXT("Restartovat aktualnu misiu?") : TEXT("Ukoncit hru?"),X,Y,1.3f,Gold);
        Wrap(TEXT("Rozpracovany postup tejto misie sa strati. Dokoncene operacie a nastavenia zostanu ulozene."),X,Y+54,MW,1.05f);
        Back();
        MenuAction(TEXT("Confirm"),Restarting ? TEXT("rotate_ccw") : TEXT("menu"),Restarting ? TEXT("Restartovat") : TEXT("Ukoncit"),FVector2D(X+MW-180,Footer),FVector2D(180,40),[G,Restarting,this](){ if (Restarting) G->Restart(); else PlayerOwner->ConsoleCommand(TEXT("quit")); });
    }
}

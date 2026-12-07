#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/UserInterfaceSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "HAL/IConsoleManager.h"
#include "PigstyMacWindow.h"

bool APigstyGameMode::RunFullscreenChecks()
{
    if(SmokeScenario!=TEXT("frontend-fullscreen-input"))return false;
    if(!Pig || SmokeAge<1)return true;
    auto* PC=Cast<APigstyController>(Pig->GetController());auto* UI=PC->Interface->Frontend.Get();
    auto Window=GetWorld()->GetGameViewport()->GetWindow();if(!Window.IsValid())return true;
    auto& App=FSlateApplication::Get();
    auto Mode=[&](EWindowMode::Type M){auto* Settings=GEngine->GetGameUserSettings();Settings->SetFullscreenMode(M);Settings->ApplyResolutionSettings(false);UI->Open(EPigstyPage::Home);};
    auto Find=[&](FName Action)->UPigstyNavButton*{UPigstyNavButton* Found=nullptr;UI->WidgetTree->ForEachWidget([&](UWidget* W){auto* B=Cast<UPigstyNavButton>(W);if(B && B->Action==Action)Found=B;});return Found;};
    auto Click=[&](UWidget* B,const FString& Label){
        if(!B){SmokeAssert(false,Label+TEXT(" button exists"));return;}
        const FGeometry& G=B->GetCachedGeometry();const FVector2D P=G.GetAbsolutePosition()+G.GetAbsoluteSize()*.5;
        auto Path=App.LocateWindowUnderMouse(P,App.GetInteractiveTopLevelWindows());
        const bool Hit=Path.ContainsWidget(B->GetCachedWidget().Get());SmokeAssert(Hit,Label+TEXT(" visible center matches its Slate hit target"));
        FString HitTrace;for(int I=0;I<Path.Widgets.Num();++I)HitTrace+=Path.Widgets[I].Widget->GetTypeAsString()+TEXT(" > ");
        UE_LOG(LogTemp,Display,TEXT("FULLSCREEN_HITTRACE %s path=%s phase=%d pause=%d front=%d button_visible=%d stats=%d shade=%d pause_panel=%d details=%d"),*Label,*HitTrace,int(State()->Phase),PC->IsPaused(),UI->IsOpen(),B->IsVisible(),PC->bStatsDetails,PC->Interface->StatsShade->IsVisible(),PC->Interface->PausePanel->IsVisible(),PC->bDetailsOpen);
        UE_LOG(LogTemp,Display,TEXT("FULLSCREEN_INPUT %s mode=%d dpi=%.2f window=%s size=%s button=%s size=%s hit=%d"),*Label,int(Window->GetWindowMode()),Window->GetDPIScaleFactor(),*Window->GetPositionInScreen().ToString(),*Window->GetSizeInScreen().ToString(),*G.GetAbsolutePosition().ToString(),*G.GetAbsoluteSize().ToString(),Hit);
        App.SetCursorPos(P);TSet<FKey> Released;
        FPointerEvent Move(App.GetUserIndexForMouse(),FSlateApplication::CursorPointerIndex,P,P,Released,FKey(),0,FModifierKeysState());App.ProcessMouseMoveEvent(Move,false);
        App.OnMouseDown(Window->GetNativeWindow(),EMouseButtons::Left,P);
        App.OnMouseUp(EMouseButtons::Left,P);
    };
    if(SmokeStep==0){
        SmokeAssert(GetDefault<UUserInterfaceSettings>()->bAllowHighDPIInGameMode,TEXT("Retina rendering and input share high-DPI mode"));
        auto* Transform=IConsoleManager::Get().FindConsoleVariable(TEXT("Slate.Transform.FullscreenMouseInput"));SmokeAssert(Transform && Transform->GetInt()==0,TEXT("Mac does not apply a second primary-display pointer scale"));
        Mode(EWindowMode::WindowedFullscreen);++SmokeStep;return true;
    }
    if(SmokeStep==1 && SmokeAge>4){
        SmokeAssert(Window->GetWindowMode()!=EWindowMode::Windowed,TEXT("native Mac fullscreen transition actually completed"));
#if PLATFORM_MAC
        FVector2D Origin,Size;if(PigstyReadMacContentGeometry(Window->GetNativeWindow()->GetOSWindowHandle(),Origin,Size)){
            UE_LOG(LogTemp,Display,TEXT("MAC_NATIVE_CONTENT origin=%s size=%s slate_origin=%s slate_size=%s"),*Origin.ToString(),*Size.ToString(),*Window->GetPositionInScreen().ToString(),*Window->GetSizeInScreen().ToString());
            SmokeAssert(Origin.Equals(Window->GetPositionInScreen(),1),TEXT("fullscreen Slate origin matches the actual Cocoa content view"));
            SmokeAssert(Size.Equals(Window->GetSizeInScreen(),1),TEXT("fullscreen Slate dimensions match the actual Cocoa content view"));
        }else SmokeAssert(false,TEXT("native Cocoa geometry is available"));
#endif
        Click(Find(TEXT("Levels")),TEXT("fullscreen home navigation"));SmokeAssert(UI->CurrentPage()==EPigstyPage::Levels,TEXT("fullscreen center click opens level selection"));++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>5){Click(Find(TEXT("Back")),TEXT("fullscreen catalog back"));SmokeAssert(UI->CurrentPage()==EPigstyPage::Home,TEXT("fullscreen center click returns home"));++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>6){UI->HidePage();PC->SetPause(false);State()->SetPhase(EPigstyPhase::Preparing);++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>7){Click(PC->Interface->PauseButton,TEXT("fullscreen pause"));SmokeAssert(PC->IsPaused(),TEXT("fullscreen top-right pause click pauses gameplay"));++SmokeStep;}
    else if(SmokeStep==5 && SmokeAge>8){Click(PC->Interface->ResumeButton,TEXT("fullscreen resume"));SmokeAssert(!PC->IsPaused(),TEXT("fullscreen pause menu center click resumes gameplay"));Mode(EWindowMode::Windowed);++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>11){Click(Find(TEXT("Defenses")),TEXT("windowed home navigation"));SmokeAssert(UI->CurrentPage()==EPigstyPage::Defenses,TEXT("windowed center click opens defense catalog"));++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>12){Click(Find(TEXT("Back")),TEXT("windowed catalog back"));SmokeAssert(UI->CurrentPage()==EPigstyPage::Home,TEXT("windowed center click returns home"));FinishSmoke();}
    return true;
}

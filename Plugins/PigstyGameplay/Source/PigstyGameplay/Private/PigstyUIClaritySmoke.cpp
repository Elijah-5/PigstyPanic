#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "PigstyInfoPresentation.h"
#include "Blueprint/WidgetTree.h"
#include "PigstyStatusPresentation.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunUIClarityChecks()
{
    const bool Rules=SmokeScenario==TEXT("inspect-ui-rules"),Preview=SmokeScenario==TEXT("inspect-ui-preview"),Layout=SmokeScenario==TEXT("inspect-ui-layout");
    if(!Rules && !Preview && !Layout)return false;if(!Pig || SmokeAge<.6f)return true;
    auto* PC=Cast<APigstyController>(Pig->GetController());auto* UI=PC ? PC->Interface.Get() : nullptr;if(!UI)return true;
    auto TickUI=[&](){UI->NativeTick(UI->GetCachedGeometry(),.016f);UI->ForceLayoutPrepass();};
    auto FindTower=[&](EDefenseKind K){for(APigstyDefense* D:Defenses)if(D && D->Kind==K)return D;return static_cast<APigstyDefense*>(nullptr);};
    auto FindPriest=[&](){for(APigstyInvader* E:Invaders)if(E && E->Kind==EInvaderKind::Priest && E->IsBoss())return E;return static_cast<APigstyInvader*>(nullptr);};
    if(SmokeStep==0){
        bTestUnlocks=true;ProgressSave->HighestUnlocked=15;State()->Corn=50000;State()->SetPhase(EPigstyPhase::Preparing);SpawnClock=MAX_flt;
        const float Ref=Routes[0]->Length()*.52f;const FVector Center=Routes[0]->Position(Ref);FString Error;
        for(int K=0;K<PigstyDefenseCount;++K){const EDefenseKind Kind=EDefenseKind(K);float Score=MAX_flt;FIntPoint Cell(-1);
            for(int X=1;X<23;++X)for(int Y=3;Y<18;++Y){const FIntPoint C(X,Y);const FVector At=PigstyRules::CellToWorld(C,Balance->CellSize);if(Grid->ValidatePlacement(Kind,C,At+FVector(100,0,0)).IsEmpty()){const float Dist=FVector::DistSquared2D(At,Center+FVector(K%3*180,K/3*100,0));if(Dist<Score){Score=Dist;Cell=C;}}}
            const FVector At=PigstyRules::CellToWorld(Cell,Balance->CellSize);auto* D=Grid->TryBuild(Kind,Cell,At+FVector(100,0,0),Error);SmokeAssert(D!=nullptr,TEXT("UI fixture builds on a legal grid cell"));if(!D){FinishSmoke();return true;}
            D->TryUpgrade(At,Error);if(Kind==EDefenseKind::Beehive){D->Specialize(2,At,Error);D->Evolve(At,Error);D->Evolve(At,Error);}else if(Kind==EDefenseKind::Scarecrow){D->Specialize(2,At,Error);D->Evolve(At,Error);}else if(Kind==EDefenseKind::MudSprinkler)D->Specialize(2,At,Error);D->SetActorTickEnabled(false);
        }
        auto* Hive=FindTower(EDefenseKind::Beehive);Pig->SetActorLocation(Hive->GetActorLocation()+FVector(-200,-260,50));Pig->CameraBoom->TargetArmLength=1800;
        for(int I=0;I<12;++I){const auto Kind=I==0 ? EInvaderKind::Priest : I==1 ? EInvaderKind::Heavy : EInvaderKind(I%PigstyInvaderCount);auto* E=SpawnInvader(Kind,0,I<2 ? 5 : FMath::Min(4,PigstyRules::MaxInvaderTier(Kind)));E->Column=I%3;E->Progress=Ref+480-(I/3)*105;E->SetActorLocation(Routes[0]->ColumnPosition(E->Progress,E->Column));E->SetActorTickEnabled(false);E->Health->Current*=.8f;}
        auto* Priest=FindPriest();Priest->RecordHealing(120);Priest->HolyBlessings=12;Priest->ApplySting(10,.75f,8,.4f);Priest->RootRemaining=2;Priest->SlowRemaining=5;Priest->SlowMultiplier=.5f;UpdateAuras();
        auto* Corn=GetWorld()->SpawnActor<APigstyCorn>(FindTower(EDefenseKind::CornPatch)->GetActorLocation()+FVector(120,0,20),FRotator::ZeroRotator);Corn->Configure(this,15);Pickups.Add(Corn);
        State()->Corn=480;State()->RemainingToSpawn=0;PC->SelectedDefense.Reset();PC->SelectedInvader.Reset();SmokeInspectProgress=SmokeAge;++SmokeStep;TickUI();
        if(!Rules)return true;
    }
    auto* Hive=FindTower(EDefenseKind::Beehive);auto* Priest=FindPriest();
    if(Rules){
        if(SmokeStep>1)return true;++SmokeStep;PC->SelectedDefense=Hive;Pig->SetActorLocation(Hive->GetActorLocation()+FVector(100,0,50));TickUI();
        SmokeAssert(UI->MetricValues.Num()<=3 && UI->ContextStats->GetVisibility()==ESlateVisibility::Collapsed,TEXT("selected Emperor shows at most three metrics and no mechanism paragraph"));
        SmokeAssert(UI->LevelTitle->GetVisibility()==ESlateVisibility::Collapsed && UI->StyValue->GetVisibility()==ESlateVisibility::Collapsed,TEXT("battle HUD hides duplicate level title and numeric pigsty health"));
        SmokeAssert(UI->HarvestHint->GetText().ToString()==TEXT("15") && UI->HarvestRowWidget->IsVisible(),TEXT("harvest uses a basket count without production prose"));
        UI->PriorityClicked();SmokeAssert(UI->PriorityPopup->IsVisible(),TEXT("target priority opens a direct selection grid"));UI->ChooseCompactAction(TEXT("Priority"),int(EPigstyPriority::Boss));SmokeAssert(Hive->Priority==EPigstyPriority::Boss && !UI->PriorityPopup->IsVisible(),TEXT("one priority choice selects Boss and closes the popover"));
        UI->MoreClicked();TickUI();SmokeAssert(UI->MorePopup->IsVisible() && UI->SellButton->IsVisible() && UI->FocusButton->IsVisible(),TEXT("preparation More groups sell and manual target actions"));PC->CancelBuild();SmokeAssert(!UI->MorePopup->IsVisible(),TEXT("right click closes a popover before cancelling other state"));UI->MoreClicked();UI->FocusClicked();SmokeAssert(PC->bPickingTarget && !UI->MorePopup->IsVisible(),TEXT("manual targeting closes More so the next world click can choose its target"));PC->CancelBuild();
        AActor* View=PC->GetViewTarget();const double Corn=State()->Corn;const int Wave=State()->Wave;
        UI->DetailsClicked();TickUI();SmokeAssert(PC->IsPaused() && PC->bDetailsOpen && PC->GetViewTarget()==View,TEXT("expanded details pause without changing the current camera"));
        SmokeAssert(UI->DetailsText->GetText().ToString().Contains(TEXT("EMPEROR FINISHER")) && !UI->CenterPanel->IsVisible(),TEXT("complete Emperor mechanics appear in the read panel without the ordinary pause menu"));
        PC->Upgrade();PC->SellSelected();PC->RepairSelected();PC->NextWave();PC->SelectBuild(EDefenseKind::CornPatch);
        SmokeAssert(State()->Corn==Corn && State()->Wave==Wave && IsValid(Hive) && Hive->Level==5 && !PC->bBuilding,TEXT("reading details blocks upgrade, sell, repair, build and next-wave inputs"));
        PC->TogglePause();TickUI();SmokeAssert(!PC->IsPaused() && !PC->bDetailsOpen && PC->SelectedDefense.Get()==Hive,TEXT("Esc closes details and restores running state and selection"));
        PC->SetPause(true);PC->OpenDetails(Hive);PC->CloseInspect();SmokeAssert(PC->IsPaused(),TEXT("details opened from a paused state restore that paused state"));PC->SetPause(false);
        PC->OpenDetails(Hive);PC->Inspect(Hive);SmokeAssert(PC->bInspecting && !PC->bDetailsOpen && PC->IsPaused(),TEXT("details can switch to close-up inside the same read session"));PC->CloseInspect();SmokeAssert(!PC->IsPaused(),TEXT("closing close-up restores the original running state after a details switch"));
        PC->Inspect(Hive);AActor* CloseView=PC->GetViewTarget();PC->OpenDetails(Hive);SmokeAssert(PC->GetViewTarget()==CloseView,TEXT("opening details from close-up also keeps the current camera"));PC->CloseInspect();SmokeAssert(!PC->IsPaused(),TEXT("the reverse close-up to details transition also preserves original pause ownership"));
        PC->OpenDetails(Hive);UI->Frontend->Open(EPigstyPage::Defenses);UI->Frontend->HidePage();SmokeAssert(!PC->IsPaused() && !PC->bDetailsOpen,TEXT("entering and leaving a catalog from details does not leak a pause"));
        UI->WaveDetailsClicked();TickUI();SmokeAssert(PC->IsPaused() && !PC->bDetailsHasTarget && UI->DetailsText->GetText().ToString().Contains(TEXT("ENEMIES")),TEXT("wave info opens full formations in the same paused read panel"));PC->CloseInspect();
        const int Badges=PigstyStatusUI::Collect(Priest).Num();PC->SelectedDefense.Reset();PC->SelectedInvader=Priest;TickUI();SmokeAssert(Badges>=7 && PigstyStatusUI::Collect(Priest).Num()==Badges,TEXT("all active priest statuses remain available after compact selection"));
        bool Summaries=true,Descriptions=true;for(const auto& S:Balance->Defenses)for(int T=1;T<=3;++T)for(int B=1;B<=2;++B){Summaries&=PigstyInfo::Defense(S,T,B).Metrics.Num()<=3;Descriptions&=!PigstyInfo::DefenseDetails(S,T,B).IsEmpty();}
        SmokeAssert(Summaries && Descriptions,TEXT("all defense summaries are bounded and full details remain accessible across both specialties"));
        UI->Frontend->Open(EPigstyPage::Defenses);UI->Frontend->Choose(TEXT("Entry"),5);UI->Frontend->Choose(TEXT("Tier"),5);
        bool FlavorVisible=false,FullVisible=false;UI->Frontend->WidgetTree->ForEachWidget([&](UWidget* W){if(auto* Text=Cast<UTextBlock>(W)){const FString Value=Text->GetText().ToString();FlavorVisible|=Value==PigstyInfo::Flavor(EDefenseKind::Beehive,5,2);FullVisible|=Value.Contains(TEXT("EMPEROR FINISHER"));}});
        SmokeAssert(FlavorVisible && !FullVisible,TEXT("catalog default shows the tier-specific plain-language flavor without full mechanism paragraphs"));
        UI->Frontend->Choose(TEXT("Details"));UI->Frontend->WidgetTree->ForEachWidget([&](UWidget* W){if(auto* Text=Cast<UTextBlock>(W))FullVisible|=Text->GetText().ToString().Contains(TEXT("EMPEROR FINISHER"));});SmokeAssert(FullVisible,TEXT("expanded catalog keeps the complete Emperor mechanism accessible"));UI->Frontend->HidePage();
        State()->SetPhase(EPigstyPhase::WaveActive);SpawnEntries.Empty();FPigstySpawn Entry;Entry.Kind=EInvaderKind::Priest;Entry.Tier=5;Entry.Lane=0;Entry.AtTime=0;Entry.AfterBossDefeats=1;SpawnEntries.Add(Entry);Spawned.Init(false,1);LaneShift.Init(0,Routes.Num());BossDeathsThisWave=0;
        TickUI();SmokeAssert(NextWaveCue().BossBlocked && UI->BeatHint->GetText().ToString().Contains(TEXT("Boss relay")) && !UI->BeatHint->GetText().ToString().Contains(TEXT("0s")),TEXT("conditional boss arrivals show a relay condition rather than a stuck zero-second countdown"));
        PC->SelectedInvader=Priest;PC->OpenDetails(Priest);Priest->Health->ApplyDamage(1000000);PC->PlayerTick(.016f);SmokeAssert(!PC->bDetailsOpen && !PC->IsPaused(),TEXT("a removed read target releases the read session safely"));
        FinishSmoke();return true;
    }
    auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);int X=1600,Y=1000;FParse::Value(FCommandLine::Get(),TEXT("ResX="),X);FParse::Value(FCommandLine::Get(),TEXT("ResY="),Y);const FString Suffix=X==1600 && Y==1000 ? FString() : FString::Printf(TEXT("-%dx%d"),X,Y);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+Suffix+TEXT(".png")),true,false);};
    static bool CapturePending=false;
    if(SmokeAge-SmokeInspectProgress<.8f)return true;SmokeInspectProgress=SmokeAge;TickUI();
    if(!CapturePending){const TCHAR* Names[]={TEXT(""),TEXT("UI_Prepare"),TEXT("UI_Combat_Queen"),TEXT("UI_More"),TEXT("UI_Details"),TEXT("UI_Scarecrow"),TEXT("UI_Locked"),TEXT("UI_Home"),TEXT("UI_Levels"),TEXT("UI_Book_Queen"),TEXT("UI_Book_Details"),TEXT("UI_Book_Priest"),TEXT("UI_Priest_Details"),TEXT("UI_Unlock")};
        const TCHAR* Name=SmokeStep==20 ? TEXT("UI_Layout_Details") : SmokeStep<14 ? Names[SmokeStep] : nullptr;
        if(Name){Capture(Name);CapturePending=true;return true;}}
    CapturePending=false;
    auto CheckRects=[&](){UE_LOG(LogTemp,Display,TEXT("UI_GEOMETRY %s desired=%s"),*GetNameSafe(PC->InspectTarget()),*UI->ContextPanel->GetDesiredSize().ToString());const auto& A=UI->Toolbar->GetCachedGeometry();const auto& B=UI->ContextPanel->GetCachedGeometry();const FVector2D AE=A.GetAbsolutePosition()+A.GetAbsoluteSize(),BP=B.GetAbsolutePosition();SmokeAssert(AE.X+8<=BP.X,TEXT("toolbar and selected panel retain a gap at the actual viewport scale"));SmokeAssert(UI->ContextPanel->GetDesiredSize().Y<=260,TEXT("selected summary stays below 260 logical pixels high"));};
    switch(SmokeStep++){
    case 1:PC->SelectedDefense=Hive;State()->SetPhase(EPigstyPhase::WaveActive);State()->Wave=8;break;
    case 2:CheckRects();if(Layout){UI->DetailsClicked();SmokeStep=20;}else UI->MoreClicked();break;
    case 3:{const auto& Popup=UI->MorePopup->GetCachedGeometry();SmokeAssert(FMath::Abs(Popup.GetAbsolutePosition().Y+Popup.GetAbsoluteSize().Y-UI->MoreButton->GetCachedGeometry().GetAbsolutePosition().Y)<12,TEXT("More popover stays beside its trigger instead of floating far above the card"));UI->DetailsClicked();break;}
    case 4:PC->CloseInspect();PC->SelectedDefense=FindTower(EDefenseKind::Scarecrow);break;
    case 5:CheckRects();PC->SelectedDefense=FindTower(EDefenseKind::PumpkinMortar);State()->CurrentLevel=3;State()->Wave=2;State()->SetPhase(EPigstyPhase::Preparing);bTestUnlocks=false;ProgressSave->HighestUnlocked=3;Pig->SetActorLocation(PC->SelectedDefense->GetActorLocation()+FVector(100,0,50));break;
    case 6:CheckRects();SmokeAssert(UI->UpgradeHint->GetText().ToString()==TEXT("Clear L4"),TEXT("locked mortar specialties have an explicit short unlock reason"));State()->CurrentLevel=15;bTestUnlocks=true;ProgressSave->HighestUnlocked=15;UI->Frontend->Open(EPigstyPage::Home);break;
    case 7:UI->Frontend->Open(EPigstyPage::Levels);UI->Frontend->Choose(TEXT("Level"),6);break;
    case 8:UI->Frontend->Open(EPigstyPage::Defenses);UI->Frontend->Choose(TEXT("Entry"),5);UI->Frontend->Choose(TEXT("Tier"),5);break;
    case 9:UI->Frontend->Choose(TEXT("Details"));break;
    case 10:UI->Frontend->Open(EPigstyPage::Characters);UI->Frontend->Choose(TEXT("Entry"),5);UI->Frontend->Choose(TEXT("Tier"),5);break;
    case 11:UI->Frontend->HidePage();PC->SelectedDefense.Reset();PC->SelectedInvader=Priest;UI->DetailsClicked();break;
    case 12:PC->CloseInspect();State()->SetPhase(EPigstyPhase::Won);ProgressSave->Completed.AddUnique(4);ProgressSave->PendingUnlocks={4};break;
    case 13:SmokeAssert(UI->HasUnlockPrompt(),TEXT("new unlocks retain a prominent blocking reward popup"));break;
    case 14:FinishSmoke();break;
    case 20:SmokeAssert(PC->bDetailsOpen && UI->DetailsShade->IsVisible(),TEXT("read panel remains usable at this viewport size"));break;
    case 21:PC->CloseInspect();FinishSmoke();break;
    }
    return true;
}

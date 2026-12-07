#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "PigstyEffects.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunUnlockChecks()
{
    const bool HealingPreview=SmokeScenario==TEXT("frontend-healing-preview");
    const bool Preview=HealingPreview || SmokeScenario==TEXT("frontend-unlock-preview");
    if(!Preview && SmokeScenario!=TEXT("unlock-rules"))return false;
    if(!Pig || SmokeAge<.3f)return true;
    auto* PC=Cast<APigstyController>(Pig->GetController());auto* HUD=PC ? PC->Interface.Get() : nullptr;auto* UI=HUD ? HUD->Frontend.Get() : nullptr;
    if(!UI){SmokeAssert(false,TEXT("unlock UI is attached"));FinishSmoke();return true;}
    FString Error;auto Build=[&](EDefenseKind K,FIntPoint C){return Grid->TryBuild(K,C,PigstyRules::CellToWorld(C,200)+FVector(220,0,0),Error);};
    if(HealingPreview){
        auto Capture=[&](const TCHAR* Name){FString Requested;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Requested);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Requested)/(FString(Name)+TEXT(".png")),true,false);};
        if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->Corn=5000;
            auto* Field=Build(EDefenseKind::CornPatch,{11,11});auto* Wall=Build(EDefenseKind::HayBarricade,{8,10});Field->TryUpgrade(Field->GetActorLocation(),Error);Field->Specialize(1,Field->GetActorLocation(),Error);Field->SetActorTickEnabled(false);Wall->SetActorTickEnabled(false);Wall->Health->ApplyDamage(150);
            Pig->SetActorLocation({-200,200,50});Pig->CameraBoom->TargetArmLength=1800;PC->SelectedDefense.Reset();StartNextWave();SpawnClock=MAX_flt;
            const EInvaderKind Kinds[]={EInvaderKind::Priest,EInvaderKind::Farmhand,EInvaderKind::Heavy};const FVector Places[]={{150,300,0},{400,200,0},{450,500,0}};
            for(int I=0;I<3;++I){auto* E=SpawnInvader(Kinds[I],1);E->SetActorLocation(Places[I]);E->SetActorTickEnabled(false);if(I>0)E->Health->ApplyDamage(100);}
        }
        else if(SmokeStep==1 && SmokeAge>1.5f){for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::CornPatch)D->UpdateHealing(6);for(APigstyInvader* E:Invaders)if(E->Kind==EInvaderKind::Priest)HealAllies(E);++SmokeStep;}
        else if(SmokeStep==2 && SmokeAge>1.7f){Capture(TEXT("HealingFlowEarly"));++SmokeStep;}
        else if(SmokeStep==3 && SmokeAge>2.f){Capture(TEXT("HealingFlowLate"));SmokeAssert(Effects && Effects->ActiveCount()>0 && Effects->ActiveCount()<=64,TEXT("directional translucent healing renders inside bounded pool"));++SmokeStep;}
        else if(SmokeStep==4 && SmokeAge>2.4f)FinishSmoke();return true;
    }
    if(!Preview)
    {
        if(SmokeStep++)return true;
        ProgressSave->HighestUnlocked=3;ProgressSave->Completed={1,2};State()->Corn=5000;
        auto* Mortar=Build(EDefenseKind::PumpkinMortar,{11,11});
        SmokeAssert(Mortar && Mortar->TryUpgrade(Mortar->GetActorLocation(),Error),TEXT("unlocked mortar reaches level two"));if(!Mortar){FinishSmoke();return true;}
        const double Wallet=State()->Corn;
        SmokeAssert(!Mortar->Specialize(1,Mortar->GetActorLocation(),Error) && Error.Contains(TEXT("4")) && State()->Corn==Wallet,TEXT("mortar level three still requires clearing level four without charging locked attempts"));
        UI->Open(EPigstyPage::Defenses);UI->Choose(TEXT("Entry"),3);UI->Choose(TEXT("Tier"),3);
        int32 Tiers=0,Branches=0;UI->WidgetTree->ForEachWidget([&](UWidget* W){if(auto* B=Cast<UPigstyNavButton>(W))if(B->GetIsEnabled()){Tiers+=B->Action==TEXT("Tier");Branches+=B->Action==TEXT("Branch");}});
        SmokeAssert(Tiers==3 && Branches==2 && !SpecialtyUnlocked(EDefenseKind::PumpkinMortar),TEXT("unlocked almanac entry exposes every tier and both specialties independently of battle gates"));UI->HidePage();
        const auto Rewards=Balance->UnlocksAfterLevel(3);
        SmokeAssert(Rewards.Num()==2 && Rewards.ContainsByPredicate([](const FPigstyUnlock& U){return !U.bSpecialty && U.Kind==EDefenseKind::MudSprinkler;}) && Rewards.ContainsByPredicate([](const FPigstyUnlock& U){return U.bSpecialty && U.Kind==EDefenseKind::CornPatch;}),TEXT("level three advertises mud blueprint and both crop specialties from actual unlock rules"));
        State()->CurrentLevel=3;RecordVictory();RecordVictory();
        SmokeAssert(PendingUnlockLevel()==3 && ProgressSave->PendingUnlocks.Num()==1,TEXT("first clear queues one obvious unlock prompt and replay cannot duplicate it"));
        TArray<uint8> Bytes;UGameplayStatics::SaveGameToMemory(ProgressSave,Bytes);auto* Loaded=Cast<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
        SmokeAssert(Loaded && Loaded->PendingUnlocks==ProgressSave->PendingUnlocks,TEXT("unacknowledged unlock popup survives save serialization"));
        State()->SetPhase(EPigstyPhase::Won);HUD->NativeTick(HUD->GetCachedGeometry(),.016f);
        SmokeAssert(HUD->HasUnlockPrompt(),TEXT("victory immediately presents the unlock modal"));HUD->UnlockDismissed();
        SmokeAssert(!HUD->HasUnlockPrompt() && PendingUnlockLevel()==0,TEXT("acknowledging unlock clears the persisted prompt"));State()->SetPhase(EPigstyPhase::Preparing);
        ProgressSave->HighestUnlocked=5;Mortar->Health->ApplyDamage(80);Mortar->RepairCooldown=7;
        SmokeAssert(Mortar->Specialize(1,Mortar->GetActorLocation(),Error) && Mortar->Health->Current==Mortar->Health->Maximum && Mortar->RepairCooldown==0 && Mortar->StylePartCount()>4,TEXT("unlocked specialty fully heals, clears repair cooldown and adds distinctive geometry"));
        auto* Wall=Build(EDefenseKind::HayBarricade,{5,13});if(!Wall){SmokeAssert(false,TEXT("repair fixture builds"));FinishSmoke();return true;}const FVector Near=Wall->GetActorLocation();Wall->Health->ApplyDamage(130);const double Before=State()->Corn;
        SmokeAssert(Wall->RepairCost()==14 && Wall->Repair(Near,Error) && State()->Corn==Before-14 && Wall->RepairCooldown==12,TEXT("level one half-health repair costs fourteen corn and starts twelve-second cooldown"));
        Wall->Health->ApplyDamage(100);const double Paid=State()->Corn;
        SmokeAssert(!Wall->Repair(Near,Error) && State()->Corn==Paid && Wall->Health->Current==160,TEXT("cooldown prevents repeated full heals without spending currency"));
        PC->SetPause(true);Wall->UpdateRepair(5);SmokeAssert(Wall->RepairCooldown==12,TEXT("repair cooldown freezes during pause"));PC->SetPause(false);Wall->UpdateRepair(2);
        SmokeAssert(Wall->RepairCooldown==10 && Wall->TryUpgrade(Near,Error) && Wall->RepairCooldown==0 && Wall->Health->Current==450,TEXT("level two upgrade clears running cooldown and restores new maximum health"));
        Wall->Health->ApplyDamage(225);SmokeAssert(Wall->RepairCost()==28 && Wall->Repair(Near,Error),TEXT("level two half-health repair uses eighty-five percent of accumulated investment"));Wall->Health->ApplyDamage(100);
        SmokeAssert(Wall->Specialize(1,Near,Error) && Wall->RepairCooldown==0 && Wall->Health->Current==900,TEXT("level three upgrade also fully heals and resets repair cooldown"));
        Wall->Health->ApplyDamage(450);SmokeAssert(Wall->RepairCost()==49,TEXT("level three half-health repair uses seventy-five percent of accumulated investment"));Wall->UpdateRepair(5);
        SmokeAssert(Wall->Health->Current==465 && Balance->Defense(EDefenseKind::HayBarricade).Stats(3,2).SelfRepair==3,TEXT("both max-level hay branches regenerate three HP per second"));
        auto* Patch=Build(EDefenseKind::CornPatch,{12,11});StartNextWave();SpawnClock=MAX_flt;Patch->TryUpgrade(Patch->GetActorLocation(),Error);Patch->UpdateProduction(10);
        SmokeAssert(Patch->HarvestPile.IsValid() && Patch->HarvestPile->Value==9 && Patch->Production()==9 && Balance->Defense(EDefenseKind::CornPatch).Stats(3,1).Production==13,TEXT("crop upgrades use integer production: five, nine, thirteen"));
        FinishSmoke();return true;
    }
    auto Capture=[&](const TCHAR* Name){FString Requested;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Requested);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Requested)/(FString(TEXT("Unlock"))+Name+TEXT(".png")),true,false);};
    if(SmokeStep==0){++SmokeStep;ProgressSave->HighestUnlocked=3;ProgressSave->Completed={1,2};State()->CurrentLevel=3;UI->Open(EPigstyPage::Levels);UI->Choose(TEXT("Level"),3);}
    else if(SmokeStep==1 && SmokeAge>2){Capture(TEXT("LevelRewards"));++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>2.4f){UI->Open(EPigstyPage::Defenses);UI->Choose(TEXT("Entry"),3);UI->Choose(TEXT("Branch"),2);++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>4){Capture(TEXT("Catalog"));++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>4.4f){UI->HidePage();State()->Corn=5000;auto* M=Build(EDefenseKind::PumpkinMortar,{11,11});M->TryUpgrade(M->GetActorLocation(),Error);PC->SelectedDefense=M;Pig->SetActorLocation(M->GetActorLocation()+FVector(200,-150,50));++SmokeStep;}
    else if(SmokeStep==5 && SmokeAge>6){Capture(TEXT("LockedUpgrade"));++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>6.4f){RecordVictory();State()->SetPhase(EPigstyPhase::Won);++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>8){Capture(TEXT("Popup"));SmokeAssert(HUD->HasUnlockPrompt(),TEXT("rendered unlock overlay is visible"));++SmokeStep;}
    else if(SmokeStep==8 && SmokeAge>8.4f){HUD->UnlockDismissed();State()->SetPhase(EPigstyPhase::Preparing);bTestUnlocks=true;
        for(int I=0;I<6;++I){auto* D=Build(static_cast<EDefenseKind>(I),I==2 ? FIntPoint(5,13) : FIntPoint(9+I,12));if(D){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(I%2+1,D->GetActorLocation(),Error);}}
        Pig->SetActorLocation({-650,0,50});Pig->CameraBoom->TargetArmLength=3000;PC->SelectedDefense.Reset();State()->Wave=1;State()->SetPhase(EPigstyPhase::WaveActive);SpawnClock=MAX_flt;SpawnIndex=0;State()->RemainingToSpawn=1;
        const EInvaderKind Formation[]={EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Captain,EInvaderKind::Runner,EInvaderKind::Priest,EInvaderKind::Slinger};
        for(int I=0;I<6;++I){auto* E=SpawnInvader(Formation[I],0);E->Progress=2300-(I/2)*150;E->SetActorLocation(Routes[0]->ColumnPosition(E->Progress,E->Column));E->SetActorTickEnabled(false);if(I!=4)E->Health->ApplyDamage(100);}
        ++SmokeStep;}
    else if(SmokeStep==9 && SmokeAge>10){for(APigstyInvader* E:Invaders)if(E && E->Kind==EInvaderKind::Priest)HealAllies(E);for(APigstyDefense* D:Defenses)if(D->IsBarricade()){D->Health->ApplyDamage(80);D->Repair(D->GetActorLocation(),Error);}++SmokeStep;}
    else if(SmokeStep==10 && SmokeAge>10.25f){Capture(TEXT("Effects"));SmokeAssert(Effects && Effects->ActiveCount()>0 && Effects->ActiveCount()<=64,TEXT("layered healing and combat effects remain inside bounded pool"));++SmokeStep;}
    else if(SmokeStep==11 && SmokeAge>10.7f)FinishSmoke();
    return true;
}

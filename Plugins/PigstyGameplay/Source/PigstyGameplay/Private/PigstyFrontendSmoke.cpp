#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunFrontendChecks()
{
    if(!SmokeScenario.StartsWith(TEXT("frontend")) && SmokeScenario!=TEXT("maintenance") && SmokeScenario!=TEXT("campaign-rules") && SmokeScenario!=TEXT("rules"))return false;if(!Pig || SmokeAge<.3f)return true;
    auto* PC=Cast<APigstyController>(Pig->GetController());auto* UI=PC && PC->Interface ? PC->Interface->Frontend.Get() : nullptr;
    FString Error;auto Build=[&](EDefenseKind K,FIntPoint C){FVector P=PigstyRules::CellToWorld(C,200);return Grid->TryBuild(K,C,P+FVector(220,0,0),Error);};
    if(SmokeScenario==TEXT("maintenance"))
    {
        if(SmokeStep++)return true;bTestUnlocks=true;State()->Corn=1000;auto* Wall=Build(EDefenseKind::HayBarricade,{5,13});
        SmokeAssert(Wall!=nullptr,TEXT("hay repair fixture builds on a legal path"));if(!Wall){FinishSmoke();return true;}
        const FVector Near=Wall->GetActorLocation();Wall->Health->ApplyDamage(130);const int Cost=Wall->RepairCost(),Investment=Wall->Investment;const double Before=State()->Corn;
        SmokeAssert(Cost==14 && Wall->Repair(Near,Error) && Wall->Health->Current==Wall->Health->Maximum && State()->Corn==Before-Cost,TEXT("paid repair charges by missing health and fully restores the wall"));
        SmokeAssert(Wall->Investment==Investment && !Wall->Repair(Near,Error) && State()->Corn==Before-Cost,TEXT("repair does not increase sale investment or charge a full-health wall"));
        Wall->UpdateRepair(12);Wall->Health->ApplyDamage(80);State()->Corn=0;SmokeAssert(!Wall->Repair(Near,Error) && Wall->Health->Current==180,TEXT("unaffordable repair does not restore health"));
        State()->Corn=1000;SmokeAssert(!Wall->Repair(Near+FVector(2000,0,0),Error),TEXT("repair requires the pig to be in build range"));
        PC->SetPause(true);SmokeAssert(!Wall->Repair(Near,Error),TEXT("paused and close-up states cannot purchase repairs"));PC->SetPause(false);
        Wall->UpdateRepair(10);SmokeAssert(Wall->Health->Current==180,TEXT("lower-tier hay has no passive regeneration"));
        Wall->TryUpgrade(Near,Error);Wall->Specialize(1,Near,Error);Wall->Health->ApplyDamage(100);const float HP=Wall->Health->Current;const double Wallet=State()->Corn;Wall->UpdateRepair(5);
        SmokeAssert(Wall->Level==3 && FMath::IsNearlyEqual(Wall->Health->Current,HP+15) && State()->Corn==Wallet,TEXT("max-tier hay regenerates three HP per game second without corn cost"));
        PC->SetPause(true);Wall->UpdateRepair(10);SmokeAssert(Wall->Health->Current==HP+15,TEXT("passive regeneration freezes while paused"));PC->SetPause(false);
        StartNextWave();SpawnClock=MAX_flt;Wall->Health->ApplyDamage(10);const int BattleCost=Wall->RepairCost();const double BattleWallet=State()->Corn;
        SmokeAssert(Wall->Repair(Near,Error) && Wall->Health->Current==Wall->Health->Maximum && State()->Corn==BattleWallet-BattleCost,TEXT("paid repair also works during active combat"));
        Wall->UpdateRepair(100);SmokeAssert(Wall->Health->Current==Wall->Health->Maximum && Balance->Defense(EDefenseKind::HayBarricade).Stats(3,2).SelfRepair==3,TEXT("both specialties regenerate without overhealing"));
        SmokeAssert(Balance->Levels[0].StartingCorn==260 && Balance->Levels[1].StartingCorn==280 && Balance->Levels[2].StartingCorn==300 && Balance->Levels[0].Waves[0].Total()==4 && Balance->Levels[2].Waves[1].Heavies==0,TEXT("first three levels grant an extra cannon budget and delay fast or shielded pressure"));
        bool Stable=true;float Largest=0;
        for(int K=0;K<6;++K){auto* Unit=SpawnInvader(static_cast<EInvaderKind>(K),1);TArray<USkeletalMeshComponent*> Skins;Unit->GetComponents(Skins);if(Skins.IsEmpty()){Stable=false;continue;}auto* Skin=Skins[0];const FName Feet[2]={Skin->GetBoneIndex(TEXT("foot.L"))!=INDEX_NONE ? TEXT("foot.L") : Skin->GetBoneIndex(TEXT("foot_L"))!=INDEX_NONE ? TEXT("foot_L") : TEXT("LeftFoot"),Skin->GetBoneIndex(TEXT("foot.R"))!=INDEX_NONE ? TEXT("foot.R") : Skin->GetBoneIndex(TEXT("foot_R"))!=INDEX_NONE ? TEXT("foot_R") : TEXT("RightFoot")};Stable&=Skin->GetBoneIndex(Feet[0])!=INDEX_NONE && Skin->GetBoneIndex(Feet[1])!=INDEX_NONE && !Unit->Spec().Run.IsNull();Skin->SetAnimationMode(EAnimationMode::AnimationSingleNode);Skin->PlayAnimation(Unit->Spec().Run.LoadSynchronous(),false);
            FQuat Previous[2];for(int Frame=0;Frame<20;++Frame){Skin->SetPosition(Frame/30.f,false);Skin->TickAnimation(0,false);Skin->RefreshBoneTransforms();for(int Side=0;Side<2;++Side){const FQuat Q=Skin->GetBoneQuaternion(Feet[Side],EBoneSpaces::ComponentSpace);if(Frame>0)Largest=FMath::Max(Largest,FMath::RadiansToDegrees(Previous[Side].AngularDistance(Q)));Previous[Side]=Q;}}
        }
        SmokeAssert(Stable && Largest>5 && Largest<75,TEXT("all six imported running clips avoid abrupt left or right foot flips"));
        UE_LOG(LogTemp,Display,TEXT("PIGSTY_LEG_MAX_FRAME_TURN %.2f deg"),Largest);
        FinishSmoke();return true;
    }
    if(SmokeScenario==TEXT("frontend-rules") || SmokeScenario==TEXT("campaign-rules") || SmokeScenario==TEXT("rules"))
    {
        if(SmokeStep++)return true;
        SmokeAssert(UI!=nullptr,TEXT("independent frontend is attached"));
        bool Clips=true;for(const auto& Spec:Balance->Invaders)Clips&=!Spec.Walk.IsNull() && !Spec.Run.IsNull() && !Spec.Attack.IsNull() && !Spec.Block.IsNull() && !Spec.BlockAlt.IsNull();
        SmokeAssert(Clips,TEXT("all six preserved humanoids bind walk, run, attack and both block clips"));
        bTestUnlocks=true;State()->Corn=200;State()->AddCorn(6);SmokeAssert(State()->TrySpendCorn(5) && State()->Corn==201,TEXT("corn earnings and spending use integer currency"));
        SmokeAssert(!State()->TrySpendCorn(-1),TEXT("negative costs cannot mint currency"));
        Pig->SetActorLocation({1900,1500,50});State()->AddCorn(1000);auto* P=Build(EDefenseKind::CornPatch,{11,11});
        SmokeAssert(P && P->Production()==5,TEXT("base patch produces five per cycle"));if(!P){FinishSmoke();return true;}
        P->UpdateProduction(100);SmokeAssert(P->ProductionProgress==0 && Pickups.IsEmpty(),TEXT("preparation cannot farm free corn"));
        StartNextWave();SpawnClock=MAX_flt;P->UpdateProduction(5);SmokeAssert(FMath::IsNearlyEqual(P->ProductionProgress,.5f),TEXT("battle time advances an independent half cycle"));
        P->TryUpgrade(P->GetActorLocation(),Error);SmokeAssert(P->Level==2 && P->Production()==9 && FMath::IsNearlyEqual(P->ProductionProgress,.5f),TEXT("upgrade raises yield and preserves cycle progress"));
        const double Wallet=State()->Corn;P->UpdateProduction(5);auto* Pile=P->HarvestPile.Get();SmokeAssert(Pile && Pile->Value==9 && State()->Corn==Wallet,TEXT("production creates integer pickup without paying wallet"));
        P->UpdateProduction(20);SmokeAssert(P->HarvestPile.Get()==Pile && Pickups.Num()==1 && Pile->Value==27,TEXT("uncollected harvest merges into one pile"));
        PC->SetPause(true);P->UpdateProduction(50);SmokeAssert(Pile->Value==27,TEXT("paused production does not advance"));PC->SetPause(false);
        State()->SetPhase(EPigstyPhase::Preparing);P->UpdateProduction(50);SmokeAssert(Pile->Value==27,TEXT("between-wave production freezes"));State()->SetPhase(EPigstyPhase::WaveActive);
        Pile->Collect();Pile->Collect();SmokeAssert(State()->Corn==Wallet+27 && Pickups.IsEmpty(),TEXT("pickup pays once with integer corn"));
        P->UpdateProduction(10);auto* Kept=P->HarvestPile.Get();P->Specialize(2,P->GetActorLocation(),Error);P->Tick(.01f);SmokeAssert(P->Level==3 && Kept && Kept->IsCollected(),TEXT("gathering specialty automatically collects its own harvest"));
        const auto Snapshot=Balance->Defense(EDefenseKind::CornPatch);SmokeAssert(Snapshot.Stats(3,1).Production==13,TEXT("abundant harvest has a meaningful third-tier yield"));
        P->ProductionProgress=.4f;SpawnIndex=SpawnSchedule.Num();State()->RemainingToSpawn=0;const double Before=State()->Corn;ResolveWave();ResolveWave();SmokeAssert(State()->Corn==Before+Balance->WaveReward && P->ProductionProgress==.4f,TEXT("wave clear pays only reward once and carries partial cycle"));
        auto* Loose=GetWorld()->SpawnActor<APigstyCorn>(P->GetActorLocation(),FRotator::ZeroRotator);Loose->Configure(this,3);Pickups.Add(Loose);P->HarvestPile=Loose;P->Sell(Error);SmokeAssert(IsValid(Loose) && !Loose->IsCollected(),TEXT("selling a patch preserves existing harvest"));
        const auto Base=Balance->Invader(EInvaderKind::Heavy);auto* Guard=SpawnInvader(EInvaderKind::Heavy,0,3);SmokeAssert(Guard && FMath::IsNearlyEqual(Guard->Health->Maximum,Base.MaxHealth*1.6f) && FMath::IsNearlyEqual(Guard->MaxShield,336.f),TEXT("rank-three guard uses ranked health and shield capacity"));
        auto* Priest=SpawnInvader(EInvaderKind::Priest,0,2);SmokeAssert(Priest && FMath::IsNearlyEqual(Priest->HealAmount,41.4f,.01f),TEXT("rank-two priest uses ranked healing"));
        SmokeAssert(Guard->Spec().Speed==Base.Speed && Guard->Spec().AttackInterval==Base.AttackInterval,TEXT("ranks do not silently accelerate movement or attacks"));
        int Upgraded=0,Normal=0;bool Early=true,Valid=true;for(int L=0;L<10;++L)for(const auto& W:Balance->Levels[L].Waves)for(const auto& S:W.Spawns){if(L<3)Early&=S.Tier==1;Valid&=S.Tier>=1 && S.Tier<=3;if(L==9){Upgraded+=S.Tier>1;Normal+=S.Tier==1;}}
        SmokeAssert(Early && Valid && Upgraded>0 && Normal>0,TEXT("early levels stay introductory and hard levels mix ranks"));
        auto* PairA=SpawnInvader(EInvaderKind::Farmhand,1);auto* PairB=SpawnInvader(EInvaderKind::Farmhand,1);PairA->Progress=PairB->Progress=1200;PairA->SetActorLocation(Routes[1]->ColumnPosition(1200,PairA->Column));PairB->SetActorLocation(Routes[1]->ColumnPosition(1200,PairB->Column));
        SmokeAssert(PairA->Column!=PairB->Column && FVector::Dist2D(PairA->GetActorLocation(),PairB->GetActorLocation())>0 && FVector::Dist2D(PairA->GetActorLocation(),Routes[1]->Position(1200))+PairA->CollisionRadius()<=Balance->CellSize*.5f,TEXT("staggered column targets stay inside the single-cell road"));
        ApplySplash(Routes[1]->Position(1200),Balance->Defense(EDefenseKind::PumpkinMortar).SplashRadius,30);SmokeAssert(PairA->Health->Current<150 && PairB->Health->Current<150 && PairA->Health->IsAlive() && PairB->Health->IsAlive(),TEXT("one ordinary mortar blast reaches both columns without clearing healthy enemies"));
        bTestUnlocks=false;MarkSeen(EInvaderKind::Priest,2);SmokeAssert(SeenTier(EInvaderKind::Priest)==2 && SeenTier(EInvaderKind::Slinger)==0,TEXT("encounters reveal only actually seen roles and ranks"));
        ProgressSave->Version=1;ProgressSave->HighestUnlocked=4;ProgressSave->Completed={1,2,3};ProgressSave->BestHealth[0]=123;LoadProgress();SmokeAssert(ProgressSave->Version==2 && UnlockedLevel()==4 && ProgressSave->BestHealth[0]==123 && SeenTier(EInvaderKind::Heavy)>=1,TEXT("version-one migration preserves progress and derives encountered roles"));
        PC->SetPause(false);if(UI){UI->Open(EPigstyPage::Defenses);SmokeAssert(PC->IsPaused() && UI->IsOpen(),TEXT("opening catalog pauses the current run"));UI->Open(EPigstyPage::Characters);UI->Back();SmokeAssert(UI->CurrentPage()==EPigstyPage::Defenses,TEXT("back navigation restores prior independent page"));UI->Back();SmokeAssert(!UI->IsOpen() && !PC->IsPaused(),TEXT("closing catalog restores the running state"));PC->SetPause(true);UI->Open(EPigstyPage::Characters);UI->Back();SmokeAssert(PC->IsPaused(),TEXT("catalog opened from pause preserves manual pause"));PC->SetPause(false);}
        FinishSmoke();return true;
    }
    if(SmokeScenario==TEXT("frontend-preview") || SmokeScenario==TEXT("frontend-maintenance-preview"))
    {
        const bool Maintenance=SmokeScenario==TEXT("frontend-maintenance-preview");
        if(SmokeStep==0){++SmokeStep;UI->Open(EPigstyPage::Home);return true;}
        auto Capture=[&](const TCHAR* Name){FString Requested;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Requested);const FString Directory=FPaths::GetPath(Requested);FScreenshotRequest::RequestScreenshot(Directory/((Maintenance ? FString(TEXT("Update")) : FString())+Name+TEXT(".png")),true,false);};
        if(SmokeStep==1 && SmokeAge>2){Capture(TEXT("Home"));++SmokeStep;}
        else if(SmokeStep==2 && SmokeAge>2.35f){bTestUnlocks=true;UI->Open(EPigstyPage::Levels);++SmokeStep;}
        else if(SmokeStep==3 && SmokeAge>4){Capture(TEXT("LevelSelect"));++SmokeStep;}
        else if(SmokeStep==4 && SmokeAge>4.35f){UI->Open(EPigstyPage::Defenses);UI->Choose(TEXT("Entry"),3);UI->Choose(TEXT("Branch"),1);++SmokeStep;}
        else if(SmokeStep==5 && SmokeAge>6){Capture(TEXT("DefenseCatalog"));SmokeAssert(UI->ModelView && UI->ModelView->Showcase && UI->ModelView->Showcase->Target,TEXT("tower catalog uses a live render target"));++SmokeStep;}
        else if(SmokeStep==6 && SmokeAge>6.35f){UI->Open(EPigstyPage::Characters);UI->Choose(TEXT("Entry"),Maintenance ? 2 : 5);UI->Choose(TEXT("Tier"),2);UI->Choose(TEXT("Pose"),Maintenance ? 4 : 0);++SmokeStep;}
        else if(SmokeStep==7 && SmokeAge>8){Capture(TEXT("CharacterCatalog"));SmokeAssert(UI->ModelView && UI->ModelView->Showcase,TEXT("character catalog uses the supplied low-poly model"));++SmokeStep;}
        else if(SmokeStep==8 && SmokeAge>8.35f){UI->HidePage();State()->AddCorn(5000);
            for(int I=0;I<6;++I){auto* D=Build(static_cast<EDefenseKind>(I),I==2 ? FIntPoint(5,13) : FIntPoint(9+I,11));if(D){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(I%2+1,D->GetActorLocation(),Error);}}
            Pig->SetActorLocation({0,-200,50});Pig->CameraBoom->TargetArmLength=2600;StartNextWave();SpawnClock=MAX_flt;SpawnIndex=SpawnSchedule.Num();State()->RemainingToSpawn=0;
            for(APigstyDefense* D:Defenses)if(D && D->Kind==EDefenseKind::CornPatch){D->UpdateProduction(10.5f);PC->SelectedDefense=D;}
            if(Maintenance)for(APigstyDefense* D:Defenses)if(D && D->IsBarricade()){D->Health->ApplyDamage(120);PC->SelectedDefense=D;Pig->SetActorLocation(D->GetActorLocation()+FVector(-150,-250,50));}
            const EInvaderKind Formation[]={EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Captain,EInvaderKind::Runner,EInvaderKind::Priest,EInvaderKind::Slinger};
            for(int Lane=0;Lane<2;++Lane)for(int I=0;I<6;++I){auto* E=SpawnInvader(Formation[I],Lane,1+I%3);E->Progress=2300-(I/2)*150-(I==1 ? 60 : 0);E->SetActorLocation(Routes[Lane]->ColumnPosition(E->Progress,E->Column));if(I!=4)E->Health->ApplyDamage(45);}
            ++SmokeStep;}
        else if(SmokeStep==9 && SmokeAge>10.3f){Capture(TEXT("GrowthBattle"));++SmokeStep;}
        else if(SmokeStep==10 && SmokeAge>11.5f){SmokeAssert(Effects && Effects->ActiveCount()>0 && Effects->ActiveCount()<=64,TEXT("battle effects respect the bounded pool"));FinishSmoke();}
        return true;
    }
    return false;
}

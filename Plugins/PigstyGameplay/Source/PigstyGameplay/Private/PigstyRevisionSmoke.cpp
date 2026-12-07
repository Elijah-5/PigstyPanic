#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "PigstyFrontend.h"
#include "Misc/Paths.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

bool APigstyGameMode::RunRevisionChecks()
{
    const bool Catalog=SmokeScenario==TEXT("frontend-specialty-preview");
    const bool Rules=SmokeScenario==TEXT("revision-rules"),Crowd=SmokeScenario==TEXT("crowd-basic"),Preview=SmokeScenario==TEXT("revision-preview");
    if(!Rules && !Crowd && !Preview && !Catalog)return false;
    if(!Pig || SmokeAge<.3f)return true;
    if(Catalog){
        auto* PC=Cast<APigstyController>(Pig->GetController());auto* UI=PC && PC->Interface ? PC->Interface->Frontend.Get() : nullptr;if(!UI){SmokeAssert(false,TEXT("frontend exists"));FinishSmoke();return true;}
        auto Capture=[&](const TCHAR* Name){FString Shot;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Shot);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Shot)/(FString(Name)+TEXT(".png")),true,false);};
        if(SmokeStep==0){bTestUnlocks=true;UI->Open(EPigstyPage::Levels);UI->Choose(TEXT("Level"),7);++SmokeStep;}
        else if(SmokeStep==1 && SmokeAge>2){Capture(TEXT("ThreeMapSelect"));++SmokeStep;}
        else if(SmokeStep==2 && SmokeAge>2.5f){UI->Open(EPigstyPage::Defenses);UI->Choose(TEXT("Entry"),5);UI->Choose(TEXT("Tier"),4);++SmokeStep;}
        else if(SmokeStep==3 && SmokeAge>4.5f){Capture(TEXT("RoyalHive"));++SmokeStep;}
        else if(SmokeStep==4 && SmokeAge>5){UI->Choose(TEXT("Entry"),5);UI->Choose(TEXT("Branch"),1);UI->Choose(TEXT("Tier"),4);++SmokeStep;}
        else if(SmokeStep==5 && SmokeAge>7){Capture(TEXT("HealingApiary"));++SmokeStep;}
        else if(SmokeStep==6 && SmokeAge>7.5f){SmokeAssert(UI->ModelView && UI->ModelView->Showcase,TEXT("tier-four accessories render through the live catalog"));FinishSmoke();}return true;
    }
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=20000;FString Error;
        auto Build=[&](EDefenseKind Kind,FVector Near){FIntPoint Best(-1,-1);float Distance=MAX_flt;
            for(int X=1;X<23;++X)for(int Y=2;Y<19;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);if(Grid->ValidatePlacement(Kind,C,P+FVector(220,0,0)).IsEmpty() && FVector::DistSquared2D(P,Near)<Distance){Best=C;Distance=FVector::DistSquared2D(P,Near);}}
            if(Best.X<0)return static_cast<APigstyDefense*>(nullptr);const FVector P=PigstyRules::CellToWorld(Best,Balance->CellSize);return Grid->TryBuild(Kind,Best,P+FVector(220,0,0),Error);};
        if(Rules){
            SmokeAssert(Balance->Validate(Error),TEXT("serialized balance, maps and wave routes validate: ")+Error);
            const TArray<TArray<float>> Targets={{600,850,1200,1800,2700},{600,900,1350,2050,3100},{650,950,1400,2200,3500,5500},{650,1000,1500,2400,3850,6200},{700,1050,1600,2550,4100,6600},{700,1050,1550,2400,3800,6000,9500},{750,1100,1700,2700,4300,6900,11000},{750,1150,1800,2900,4700,7600,12300},{800,1200,1850,2950,4700,7500,12000,19200},{800,1200,1900,3050,4900,7900,12700,20400}};
            bool Openings=true,Gates=true,Timed=true,Budgets=true;int Waves=0;float Worst=0;
            for(int L=0;L<Balance->Levels.Num();++L){const auto& Stage=Balance->Levels[L];for(int W=0;W<Stage.Waves.Num();++W){++Waves;const auto& Wave=Stage.Waves[W];float HP=0,Previous=-1,Last=0;bool Third=false;
                for(const auto& E:Wave.Spawns){const auto S=PigstyRules::Ranked(Balance->Invader(E.Kind),E.Tier);HP+=S.MaxHealth+(E.Kind==EInvaderKind::Heavy ? Balance->GuardShield*PigstyRules::ShieldFactor(E.Tier) : 0);Timed&=E.AtTime>=Previous;Previous=E.AtTime;Last=FMath::Max(Last,E.AtTime);Third|=E.Lane==2;if(W<2)Openings&=E.Tier==1 && (E.Kind==EInvaderKind::Farmhand || E.Kind==EInvaderKind::Runner);}
                Timed&=Last>=28;Gates&=Third==(Stage.MapIndex==2 && W+1>=Stage.ThirdRouteWave);const float Deviation=FMath::Abs(HP-Targets[L][W])/Targets[L][W];Worst=FMath::Max(Worst,Deviation);Budgets&=Deviation<=.1001f;
                UE_LOG(LogTemp,Display,TEXT("PIGSTY_BUDGET L%d W%d: %.1f / %.1f, %.1f%%, %d units"),L+1,W+1,HP,Targets[L][W],Deviation*100,Wave.Spawns.Num());}}
            SmokeAssert(Balance->Maps.Num()==3 && Balance->Levels.Num()==10 && Waves==65,TEXT("three map layouts and ten levels contain sixty-five authored waves"));
            SmokeAssert(Openings,TEXT("every level opens with two basic rank-one waves"));SmokeAssert(Gates,TEXT("third gate activates on its specified wave in every field level"));SmokeAssert(Timed,TEXT("fixed schedules are ordered and contain several arrivals across at least thirty seconds"));SmokeAssert(Budgets,FString::Printf(TEXT("actual HP plus shared shields match wave budgets within ten percent; worst %.2f%%"),Worst*100));
            const auto M=Balance->Defense(EDefenseKind::PumpkinMortar);const auto Mud=Balance->Defense(EDefenseKind::MudSprinkler);const auto Hive=Balance->Defense(EDefenseKind::Beehive);const auto Crop=Balance->Defense(EDefenseKind::CornPatch);
            SmokeAssert(M.Stats(2,0).MidDamage==.6f && M.Stats(2,0).EdgeDamage==.35f && M.Stats(3,1).Damage==80 && M.Stats(3,1).MidDamage==.6f && M.Stats(3,1).EdgeDamage==.35f && M.Stats(3,2).MidDamage==.75f && M.Stats(3,2).EdgeDamage==.5f,TEXT("mortar tiers retain their distinct full / middle / edge profiles"));
            SmokeAssert(Mud.Stats(3,1).Slow==.25f && Mud.Stats(3,2).VortexDuration==3 && Mud.Stats(3,2).VortexInterval==9,TEXT("deep mud slows seventy-five percent; healing apiary vortex roots for three seconds every nine"));
            SmokeAssert(Hive.Stats(2,0).HealCut==.5f && Hive.Stats(3,1).HealCut==.55f && Hive.Stats(3,1).Vulnerability==.15f && Hive.Stats(3,2).HealCut==1 && Hive.Stats(3,2).Vulnerability==.3f,TEXT("bee specialties expose timed healing suppression and damage vulnerability"));
            SmokeAssert(Crop.Cost==40 && Crop.UpgradeCost==45 && Crop.SpecialtyCost==90 && Crop.Stats(1,0).Production==5 && Crop.Stats(2,0).Production==9 && Crop.Stats(3,1).Production==13 && Crop.Stats(3,2).Production==13 && Crop.Stats(3,1).HealFraction==.1f,TEXT("crop prices and integer 5/9/13 yields are preserved; healing is ten percent"));
            StartNextWave();SpawnClock=MAX_flt;
            auto* E=SpawnInvader(EInvaderKind::Farmhand,0);E->SetActorTickEnabled(false);E->SetActorLocation({-2100,-1500,0});E->ApplySlow(.25f,2);E->ApplySlow(.7f,1);E->ApplySlow(.7f,1);
            SmokeAssert(FMath::IsNearlyEqual(E->SlowMultiplier,.175f),TEXT("different slow sources multiply remaining speed; refreshing one source does not compound"));E->AdvanceStatuses(1.1f);SmokeAssert(E->SlowMultiplier==.25f,TEXT("each slow expires independently"));E->RootRemaining=3;E->AdvanceStatuses(.1f);SmokeAssert(E->SlowMultiplier==0,TEXT("vortex temporarily roots its victim"));E->AdvanceStatuses(3);SmokeAssert(E->SlowMultiplier==1,TEXT("root and slows expire to normal speed"));
            E->Health->Initialize(10000);E->ApplySting(5,.55f,4,.15f);E->ApplySting(10,1,1,.3f);E->ReceiveDamage(100);SmokeAssert(E->Health->Current==9870 && E->HealCut==1,TEXT("queen venom amplifies damage by thirty percent and blocks life healing"));E->AdvanceStatuses(1.1f);SmokeAssert(FMath::IsNearlyEqual(E->HealCut,.55f) && FMath::IsNearlyEqual(E->Vulnerability,.15f),TEXT("weaker venom resumes after independently expiring stronger venom"));E->ApplySting(5,.55f,4,.15f);SmokeAssert(E->StingDPS==5 && E->Vulnerability==.15f,TEXT("venom refreshes without stacking damage or extending expired strong effects"));E->AdvanceStatuses(4.1f);SmokeAssert(E->HealCut==0 && E->Vulnerability==0 && E->StingDPS==0,TEXT("all venom modifiers disappear when attacks stop"));
            auto* Guard=SpawnInvader(EInvaderKind::Heavy,1);Guard->SetActorTickEnabled(false);Guard->SetActorLocation({2100,-1400,0});E->Lane=1;E->SetActorLocation({2000,-1400,0});UpdateProtection();E->ApplySting(1,1,1,.3f);E->ReceiveDamage(100);SmokeAssert(Guard->Shield==110,TEXT("vulnerability damage consumes the single shared shield through the common damage entry"));
            auto* Healer=Build(EDefenseKind::Beehive,{0,-800,0});auto* Queen=Build(EDefenseKind::Beehive,{200,-800,0});auto* Hurt=Build(EDefenseKind::CornLauncher,Healer ? Healer->GetActorLocation()+FVector(400,0,0) : FVector::ZeroVector);
            SmokeAssert(Hive.EvolutionPrice(1)==160 && Hive.EvolutionPrice(2)==240 && Mud.EvolutionPrice(1)==0 && Mud.EvolutionPrice(2)==0,TEXT("only the two beehive branches have level-four evolutions; mud stays level three"));
            const bool Fixtures=Healer && Queen && Hurt;SmokeAssert(Fixtures,TEXT("current map has legal tower cells outside reserved marching shoulders"));
            if(Fixtures){for(auto* D:{Healer,Queen}){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(D==Healer ? 1 : 2,D->GetActorLocation(),Error);}const int Wallet=State()->Corn;
                const bool Evolved=Healer->Evolve(Healer->GetActorLocation(),Error) && Queen->Evolve(Queen->GetActorLocation(),Error);SmokeAssert(Evolved && State()->Corn==Wallet-400 && Healer->HealingCharges==1,TEXT("healing apiary and queen evolve for 160 and 240 corn; healing apiary grants one healing charge"));
                Hurt->Health->ApplyDamage(Hurt->Health->Maximum*.8f);Healer->Tick(.01f);for(TActorIterator<APigstyHealingBottle> It(GetWorld());It;++It)It->Tick(1.2f);SmokeAssert(FMath::IsNearlyEqual(Hurt->Health->Current,Hurt->Health->Maximum*.56f,.01f) && Healer->HealingCharges==0,TEXT("healing apiary automatically spends a charge healing the lowest ratio defense by thirty-six percent"));
                Hurt->Health->Heal(10000);State()->SetPhase(EPigstyPhase::Preparing);Healer->Tick(100);SmokeAssert(Healer->HealingCharges==0,TEXT("healing charge recharge freezes in preparation"));State()->SetPhase(EPigstyPhase::WaveActive);UGameplayStatics::SetGamePaused(this,true);Healer->Tick(100);SmokeAssert(Healer->HealingCharges==0,TEXT("healing charge recharge freezes during pause"));UGameplayStatics::SetGamePaused(this,false);Healer->Tick(60);SmokeAssert(Healer->HealingCharges==3,TEXT("three charges are stored after sixty combat seconds without wounded allies"));
                Queen->Tick(8);bool Raging=false;for(APigstyDefense* D:Defenses)Raging|=D->RageRemaining>0;SmokeAssert(Raging && Queen->RoyalChargeRemaining==10,TEXT("king support grants six-second tower rage and one ten-second queen enchantment"));
                TArray<APigstyInvader*> Chain;for(int I=0;I<4;++I){auto* C=SpawnInvader(EInvaderKind::Farmhand,0);C->SetActorTickEnabled(false);C->Health->Initialize(10000);C->SetActorLocation({float(I*150),0,0});Chain.Add(C);}auto* Flight=GetWorld()->SpawnActor<APigstyBee>();Flight->ConfigureChain(this,Queen,Chain,22,1,.3f,4,true);for(int I=0;I<4;++I)Flight->Tick(.46f);bool Four=true;for(auto* C:Chain)Four&=C->StingDPS==22 && C->HealCut==1;SmokeAssert(Four,TEXT("enchanted queen delivers venom to four distinct targets in a real chained flight"));Flight->Tick(.66f);SmokeAssert(Flight->IsActorBeingDestroyed(),TEXT("queen returns after her attack flight"));
                for(auto* C:Chain){C->Venoms.Empty();C->RefreshVenom();}auto* Normal=GetWorld()->SpawnActor<APigstyBee>();Normal->ConfigureChain(this,Queen,{Chain[0],Chain[1]},22,1,.3f,4,false);Normal->Tick(.46f);Normal->Tick(.46f);SmokeAssert(Chain[0]->StingDPS==22 && Chain[1]->StingDPS==22 && Chain[2]->StingDPS==0 && Chain[3]->StingDPS==0,TEXT("ordinary queen sortie affects only two distinct targets"));
                auto* PC=Cast<APigstyController>(Pig->GetController());PC->SelectedDefense=Queen;Queen->FocusTarget=Chain[3];const auto Before=Queen->Priority;PC->CyclePriority();SmokeAssert(!Queen->FocusTarget.IsValid() && Queen->Priority!=Before,TEXT("changing priority clears the manual target so the new policy takes effect"));
                const int Charges=Healer->HealingCharges;auto* Bottle=GetWorld()->SpawnActor<APigstyHealingBottle>();Bottle->Configure(this,Healer,Hurt,.36f);UGameplayStatics::SetGamePaused(this,true);Hurt->Health->ApplyDamage(100);const float HP=Hurt->Health->Current;Bottle->Tick(2);SmokeAssert(Hurt->Health->Current==HP,TEXT("healing bottle flight and impact freeze while paused"));UGameplayStatics::SetGamePaused(this,false);Bottle->Tick(2);SmokeAssert(Hurt->Health->Current>HP && Healer->HealingCharges==Charges,TEXT("launched healing bottle restores life only on impact"));
            }
            FinishSmoke();return true;
        }
        StartNextWave();SpawnClock=MAX_flt;auto* Wall=Build(EDefenseKind::HayBarricade,Routes[0]->Position(1600));SmokeAssert(Wall!=nullptr,TEXT("crowd fixture builds a wall on the active map"));if(!Wall){FinishSmoke();return true;}Wall->Health->Initialize(100000);SmokeStartPosition=Wall->GetActorLocation();
        for(int I=0;I<18;++I){auto* E=SpawnInvader(I==16 ? EInvaderKind::Priest : I==17 ? EInvaderKind::Captain : EInvaderKind::Farmhand,0);E->Column=I%3;E->Progress=Wall->RouteDistance-420-(I/3)*125;E->SetActorLocation(Routes[0]->ColumnPosition(E->Progress,E->Column));}
        auto* Other=SpawnInvader(EInvaderKind::Runner,1);Other->Progress=600;Other->SetActorLocation(Routes[1]->ColumnPosition(600,Other->Column));
        if(Preview){
            auto* Queen=Build(EDefenseKind::Beehive,Wall->GetActorLocation()+FVector(440,0,0));auto* Healer=Build(EDefenseKind::Beehive,Wall->GetActorLocation()+FVector(-440,0,0));
            for(auto* D:{Queen,Healer})if(D){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(D==Healer ? 1 : 2,D->GetActorLocation(),Error);D->Evolve(D->GetActorLocation(),Error);}if(auto* PC=Cast<APigstyController>(Pig->GetController())){PC->SelectedDefense=Queen;}Pig->SetActorLocation(Wall->GetActorLocation()+FVector(100,220,50));Pig->CameraBoom->TargetArmLength=1650;
        }
        return true;
    }
    if(Crowd || Preview){int Attackers=0;APigstyDefense* Wall=nullptr;for(APigstyDefense* D:Defenses)if(D->IsBarricade())Wall=D;
        if(Wall){for(APigstyInvader* E:Invaders)if(E->Lane==0 && E->CanStrike(Wall))++Attackers;SmokeDeaths=FMath::Max(SmokeDeaths,Attackers);}
        if(Preview && SmokeStep==1 && SmokeAge>10.5f && !bSmokeRecoil){for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::Beehive && D->Branch==1)D->HealingCharges=1;if(Wall)Wall->Health->ApplyDamage(2000);bSmokeRecoil=true;}
        if(Preview && SmokeStep==1 && SmokeAge>11){
            SmokeAssert(Balance->QueenAccessory.LoadSynchronous()!=nullptr,TEXT("reduced bee accessory is bound to the flying queen"));
            SmokeAssert(Balance->Defense(EDefenseKind::Beehive).TierFourAAccessory.LoadSynchronous()!=nullptr,TEXT("reduced lotus accessory is bound to healing apiary tier four"));
            SmokeAssert(Effects && Effects->ActiveCount()>0 && Effects->ActiveCount()<=64,TEXT("specialty effects remain within their bounded translucent pool"));
            FString Shot;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Shot);if(FApp::CanEverRender() && !Shot.IsEmpty())FScreenshotRequest::RequestScreenshot(Shot,true,false);SmokeStep=2;
        }
        if(Crowd && SmokeStep==1 && SmokeAge>25){for(APigstyInvader* E:Invaders)if(E->Lane==0)UE_LOG(LogTemp,Display,TEXT("PIGSTY_CONTACT slot=%d speed=%.1f goal=%.1f pos=%s"),E->ContactSlot,E->MoveVelocity.Size2D(),FVector::Dist2D(E->GetActorLocation(),E->ContactGoal),*E->GetActorLocation().ToCompactString());SmokeAssert(SmokeDeaths>=8,FString::Printf(TEXT("crowd produces at least eight real melee attackers instead of a two-person queue; peak %d"),SmokeDeaths));SmokeAssert(SmokeDeaths<=10,TEXT("wall melee capacity never exceeds ten actual attackers"));bool Contained=true;for(APigstyInvader* E:Invaders)if(E->Lane==0 && Wall)Contained&=E->Progress<=Wall->RouteDistance;SmokeAssert(Contained && Wall && Wall->Health->Current<100000,TEXT("wall receives real attacks and prevents route bypass"));
            if(Preview && FApp::CanEverRender()){FString Shot;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Shot);if(!Shot.IsEmpty())FScreenshotRequest::RequestScreenshot(Shot,false,false);SmokeStep=2;}else {FinishSmoke();return true;}}
        if(SmokeStep==2 && SmokeAge>12)FinishSmoke();
    }
    return true;
}

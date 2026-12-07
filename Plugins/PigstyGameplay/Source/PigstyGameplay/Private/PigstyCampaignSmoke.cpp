#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyAnim.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"
#include "Framework/Application/SlateApplication.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/PlatformProcess.h"

bool APigstyGameMode::RunCampaignChecks()
{
    const bool Preview=SmokeScenario.StartsWith(TEXT("inspect-")) || SmokeScenario==TEXT("specialties") || SmokeScenario==TEXT("supports");
    const bool Known=Preview || (SmokeScenario==TEXT("campaign-rules") || SmokeScenario==TEXT("rules")) || SmokeScenario==TEXT("guard") || SmokeScenario==TEXT("priest") || SmokeScenario==TEXT("tiers") || SmokeScenario==TEXT("progress") || (SmokeScenario==TEXT("queue") || SmokeScenario==TEXT("motion")) || SmokeScenario==TEXT("inspect") || (SmokeScenario==TEXT("campaign") || SmokeScenario==TEXT("budget")) || SmokeScenario==TEXT("mortar-only");
    if(!Known)return false;if(!Pig || SmokeAge<.2f)return true;
    auto* PC=Cast<APigstyController>(Pig->GetController());FString Error;
    auto SpawnAt=[&](EInvaderKind Kind,FVector P,int Lane=0){auto* E=SpawnInvader(Kind,Lane);E->SetActorLocation(P);return E;};
    auto Build=[&](EDefenseKind Kind,FIntPoint C){const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);return Grid->TryBuild(Kind,C,P+FVector(220,0,0),Error);};
    if(SmokeStep==0)
    {
        ++SmokeStep;SmokeAssert(Balance->Validate(Error),TEXT("six-role campaign balance validates"));SmokeAssert(PC && PC->Interface && PC->Interface->GetRootWidget(),TEXT("native campaign UI exists"));
        if(Preview)
        {
            bTestUnlocks=true;State()->AddCorn(2000);Pig->SetActorLocation(PigstyRules::CellToWorld({12,10},200)+FVector(0,0,50));
            if(SmokeScenario.StartsWith(TEXT("inspect-")))
            {
                auto* E=SpawnAt(SmokeScenario==TEXT("inspect-guard") ? EInvaderKind::Heavy : SmokeScenario==TEXT("inspect-slinger") ? EInvaderKind::Slinger : EInvaderKind::Priest,{0,-400,0});
                E->SetActorRotation({0,90,0});PC->SelectedInvader=E;PC->Inspect(E);
            }
            else if(SmokeScenario==TEXT("specialties"))
            {
                auto* D=Build(EDefenseKind::CornLauncher,{11,9});D->TryUpgrade(D->GetActorLocation()+FVector(220,0,0),Error);PC->SelectedDefense=D;
                Build(EDefenseKind::CornPatch,{11,11});Build(EDefenseKind::CornPatch,{12,12});
            }
            else
            {
                auto* A=Build(EDefenseKind::MudSprinkler,{10,9});auto* B=Build(EDefenseKind::Beehive,{13,9});
                A->SetActorLocation({-230,-400,0});B->SetActorLocation({230,-400,0});StartNextWave();SpawnClock=MAX_flt;
                auto* Target=SpawnAt(EInvaderKind::Farmhand,{350,-420,0});Target->Health->Initialize(100000);Target->SetActorTickEnabled(false);Target->SetActorHiddenInGame(true);
                Pig->SetActorHiddenInGame(true);Pig->SetActorLocation({0,0,50});Pig->CameraBoom->TargetArmLength=900;Pig->CameraBoom->SetRelativeRotation({-25,-90,0});Pig->CameraBoom->TargetOffset={0,-400,60};PC->Interface->SetVisibility(ESlateVisibility::Collapsed);
            }
            return true;
        }
        if((SmokeScenario==TEXT("campaign-rules") || SmokeScenario==TEXT("rules")))
        {
            SmokeAssert(Cast<UPigstyGameInstance>(GetGameInstance())!=nullptr,TEXT("campaign session instance is configured"));
            int Waves=0;bool Formations=true;for(const auto& L:Balance->Levels){Waves+=L.Waves.Num();for(const auto& W:L.Waves)Formations&=W.Total()==W.Spawns.Num();}
            SmokeAssert(Balance->Levels.Num()==10 && Waves==65,TEXT("ten independent levels contain sixty-five waves"));SmokeAssert(Formations,TEXT("every formation accounts for all invaders"));
            SmokeAssert(Routes.Num()==2 && Routes[0]->Length()>3000 && Routes[1]->Length()>3000,TEXT("both complete routes are retained"));
            for(const auto& E:Balance->Invaders){auto* M=E.Mesh.LoadSynchronous();SmokeAssert(M && M->GetSkeleton(),E.Name.ToString()+TEXT(" has a persisted low-poly rig"));SmokeAssert(E.Idle.LoadSynchronous() && E.Walk.LoadSynchronous() && E.Attack.LoadSynchronous(),E.Name.ToString()+TEXT(" has all three clips"));}
            SmokeAssert(!Balance->BeeMesh.IsNull() && !Balance->BeeWingLeft.IsNull() && !Balance->BeeWingRight.IsNull(),TEXT("separate bee body and two wings are bound"));
            SmokeAssert(Grid->ValidatePlacement(EDefenseKind::HayBarricade,FIntPoint(11,9),FVector::ZeroVector).Contains(TEXT("path")),TEXT("hay requires a road"));
            SmokeAssert(!DefenseUnlocked(EDefenseKind::PumpkinMortar),TEXT("first-clear loadout cannot buy early mortars"));
            auto* A=Build(EDefenseKind::CornLauncher,{7,12});auto* B=Build(EDefenseKind::CornLauncher,{16,12});auto* C=Build(EDefenseKind::CornPatch,{11,11});auto* D=Build(EDefenseKind::CornPatch,{12,12});
            SmokeAssert(A && B && C && D && State()->Corn==0,TEXT("two launchers and two fields fit the actual 200-corn opening"));
            SmokeAssert(!Build(EDefenseKind::CornLauncher,{7,12}),TEXT("occupied cells reject duplicate construction"));
            SmokeAssert(!State()->TrySpendCorn(-1) && !State()->TrySpendCorn(1),TEXT("invalid and unaffordable spending cannot change balance"));
            StartNextWave();SpawnClock=MAX_flt;SmokeAssert(HarvestForecast().ThisWave==50,TEXT("opening field income uses the wave-start snapshot"));
            State()->AddCorn(100);C->TryUpgrade(C->GetActorLocation()+FVector(220,0,0),Error);auto* Late=Build(EDefenseKind::CornPatch,{11,12});
            SmokeAssert(Late && HarvestForecast().ThisWave==50 && HarvestForecast().NextWave==90,TEXT("upgrades and late fields affect only future harvest"));
            SpawnIndex=SpawnSchedule.Num();State()->RemainingToSpawn=0;const int Before=State()->Corn;ResolveWave();const int After=State()->Corn;ResolveWave();
            SmokeAssert(After==Before+50+Balance->WaveReward && State()->Corn==After,TEXT("harvest and clear reward pay exactly once"));FinishSmoke();return true;
        }
        if(SmokeScenario==TEXT("guard"))
        {
            StartNextWave();SpawnClock=MAX_flt;auto* G=SpawnAt(EInvaderKind::Heavy,{0,0,0});auto* A=SpawnAt(EInvaderKind::Farmhand,{80,0,0});auto* B=SpawnAt(EInvaderKind::Runner,{150,0,0});auto* C=SpawnAt(EInvaderKind::Captain,{210,0,0});auto* Out=SpawnAt(EInvaderKind::Farmhand,{300,0,0});
            UpdateProtection();SmokeAssert(G->ProtectedCount==3 && A->Protector.Get()==G && !Out->IsProtected(),TEXT("one guard protects itself plus only three nearest allies"));
            A->ReceiveDamage(60);B->ReceiveDamage(100);SmokeAssert(A->Health->Current==150 && B->Health->Current==110 && G->Shield==80,TEXT("all protected hits consume one shared pool"));
            G->ReceiveDamage(100);SmokeAssert(G->Shield==0 && FMath::IsNearlyEqual(G->Health->Current,506.f) && G->ShieldCooldown==12,TEXT("shield overflow applies armor and starts a twelve-second window"));
            auto* G2=SpawnAt(EInvaderKind::Heavy,{350,0,0});UpdateProtection();A->ReceiveDamage(20);SmokeAssert(A->Health->Current==130 && G2->Shield==240,TEXT("a broken nearest shield cannot hop to another guard"));
            G->Tick(11);SmokeAssert(G->Shield==0,TEXT("shield remains broken before cooldown ends"));G->Tick(1);SmokeAssert(G->Shield==240,TEXT("living guard restores its finite shield after cooldown"));
            A->SetActorLocation({1000,0,0});SmokeAssert(!A->IsProtected(),TEXT("leaving the radius immediately removes protection"));A->SetActorLocation({80,0,0});UpdateProtection();
            const float Before=G->Shield;A->ApplySting(10,.65f);A->Tick(.5f);SmokeAssert(FMath::IsNearlyEqual(G->Shield,Before-5) && A->HealCut==.65f,TEXT("sting damage consumes shield while healing suppression remains active"));
            G->Health->ApplyDamage(10000);G2->SetActorLocation({2000,0,0});SmokeAssert(!A->IsProtected(),TEXT("dead or distant guards cannot retain protection"));FinishSmoke();return true;
        }
        if(SmokeScenario==TEXT("priest"))
        {
            StartNextWave();SpawnClock=MAX_flt;auto* P=SpawnAt(EInvaderKind::Priest,{0,0,0});P->Health->ApplyDamage(60);
            TArray<APigstyInvader*> Allies;for(int I=0;I<4;++I){auto* E=SpawnAt(EInvaderKind::Farmhand,{float(70+I*70),0,0});E->Health->ApplyDamage(100-I*10);Allies.Add(E);}
            SmokeAssert(HealAllies(P)==3,TEXT("priest heals at most three wounded allies"));SmokeAssert(P->Health->Current==180 && Allies[3]->Health->Current==80,TEXT("priest excludes self and prioritizes the lowest health ratios"));SmokeAssert(HealAllies(P)==1 && HealAllies(P)==0,TEXT("same targets cannot receive repeated same-frame heals"));
            for(auto* E:Allies)E->Health->Heal(10000);auto* A=Allies[0];A->Health->ApplyDamage(100);A->LastHealed=-100;A->ApplySting(15,.65f);A->ApplySting(5,.25f);const float HP=A->Health->Current;HealAllies(P);
            SmokeAssert(FMath::IsNearlyEqual(A->Health->Current-HP,12.6f,.01f),TEXT("queen sting reduces priest healing by sixty-five percent"));SmokeAssert(A->StingDPS==15 && A->HealCut==.65f,TEXT("weaker hive reapplication cannot stack or replace stronger venom"));
            auto* G=SpawnAt(EInvaderKind::Heavy,{0,200,0});G->Shield=0;G->ShieldCooldown=12;G->Health->ApplyDamage(100);G->LastHealed=-100;HealAllies(P);SmokeAssert(G->Shield==0 && G->Health->Current>420,TEXT("priest restores guard health but never its shield"));
            auto* Dead=SpawnAt(EInvaderKind::Farmhand,{0,300,0});Dead->Health->ApplyDamage(10000);SmokeAssert(Dead->Health->Heal(100)==0,TEXT("healing cannot resurrect a defeated unit"));FinishSmoke();return true;
        }
        if(SmokeScenario==TEXT("tiers"))
        {
            bTestUnlocks=true;State()->AddCorn(10000);
            for(int K=0;K<6;++K)for(int Branch=1;Branch<=2;++Branch)
            {
                FIntPoint Cell(10+K%3,7+K/3+Branch*3);if(K==2)Cell=FIntPoint(Branch==1 ? 5 : 18,13);
                auto* D=Build(static_cast<EDefenseKind>(K),Cell);SmokeAssert(D!=nullptr,FString::Printf(TEXT("defense %d branch %d builds"),K,Branch));if(!D)continue;
                const FVector Builder=D->GetActorLocation()+FVector(220,0,0);const int Before=State()->Corn;
                SmokeAssert(D->TryUpgrade(Builder,Error) && D->Specialize(Branch,Builder,Error) && D->Level==3 && D->Branch==Branch,TEXT("second tier and chosen third-tier specialty apply"));
                SmokeAssert(D->Investment==D->Spec().Cost+D->Spec().UpgradeCost+D->Spec().SpecialtyCost && Before-State()->Corn==D->Spec().UpgradeCost+D->Spec().SpecialtyCost,TEXT("investment tracks the exact paid costs"));
                const int Money=State()->Corn;SmokeAssert(!D->Specialize(3-Branch,Builder,Error) && State()->Corn==Money,TEXT("specialty cannot be switched or purchased twice"));
                const int Refund=FMath::FloorToInt(D->Investment*.6f);SmokeAssert(D->Sell(Error) && State()->Corn==Money+Refund,TEXT("preparation sale refunds sixty percent of actual investment"));SmokeAssert(!D->Sell(Error),TEXT("a sold building cannot refund twice"));
            }
            auto* Field=Build(EDefenseKind::CornPatch,{11,11});const FVector Builder=Field->GetActorLocation()+FVector(220,0,0);Field->TryUpgrade(Builder,Error);Field->Specialize(2,Builder,Error);
            auto* Drop=GetWorld()->SpawnActor<APigstyCorn>(Field->GetActorLocation()+FVector(300,0,0),FRotator::ZeroRotator);Drop->Configure(this,7);Pickups.Add(Drop);const int Before=State()->Corn;Field->Tick(.1f);SmokeAssert(State()->Corn==Before+7,TEXT("gathering station collects the normal corn pickup exactly once"));
            StartNextWave();SpawnClock=MAX_flt;SmokeAssert(!Field->Sell(Error),TEXT("selling is forbidden during battle"));
            auto* A=SpawnAt(EInvaderKind::Farmhand,{0,0,0});auto* H=SpawnAt(EInvaderKind::Heavy,{30,0,0});auto* P=SpawnAt(EInvaderKind::Priest,{60,0,0});A->Progress=1000;P->Progress=900;H->Progress=800;
            SmokeAssert(FindTarget({0,0,0},500,EPigstyPriority::First)==A && FindTarget({0,0,0},500,EPigstyPriority::Heavy)==H && FindTarget({0,0,0},500,EPigstyPriority::Support)==P,TEXT("first, heavy and support targeting choose different roles"));
            H->Protector.Reset();H->ReceiveDamage(24);const float ArmorLoss=520-H->Health->Current;H->ReceiveDamage(24,EPigstyDamage::Direct,true);SmokeAssert(ArmorLoss==18 && H->Health->Current==478,TEXT("armor piercer bypasses direct armor"));
            auto* Edge=SpawnAt(EInvaderKind::Farmhand,{220,0,0});auto* Center=SpawnAt(EInvaderKind::Farmhand,{0,0,0});ApplySplash({0,0,0},220,30);ApplySplash({0,0,0},220,30);
            SmokeAssert(Center->Health->Current==90 && Edge->Health->Current==135,TEXT("two mortar hits leave ordinary humans alive and edge damage falls to one quarter"));FinishSmoke();return true;
        }
        if(SmokeScenario==TEXT("progress"))
        {
            SmokeAssert(UnlockedLevel()==1 && !DefenseUnlocked(EDefenseKind::PumpkinMortar) && !SpecialtyUnlocked(EDefenseKind::CornLauncher),TEXT("fresh campaign starts with only the initial blueprints"));
            RecordVictory();SmokeAssert(UnlockedLevel()==2 && DefenseUnlocked(EDefenseKind::PumpkinMortar),TEXT("first victory unlocks the second level and mortar"));State()->CurrentLevel=2;RecordVictory();SmokeAssert(SpecialtyUnlocked(EDefenseKind::CornLauncher),TEXT("second victory unlocks launcher specialties"));
            const FString Slot=FString::Printf(TEXT("PigstyTest_%u"),FPlatformProcess::GetCurrentProcessId());const bool Saved=UGameplayStatics::SaveGameToSlot(ProgressSave,Slot,0);auto* Loaded=Cast<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));SmokeAssert(Saved && Loaded && Loaded->HighestUnlocked==3 && Loaded->Completed.Contains(1) && Loaded->Completed.Contains(2),TEXT("local SaveGame roundtrip preserves completed levels and unlocks"));UGameplayStatics::DeleteGameInSlot(Slot,0);
            if(auto* Session=Cast<UPigstyGameInstance>(GetGameInstance())){Session->SessionProgress=ProgressSave;ProgressSave=nullptr;bSmoke=false;LoadProgress();bSmoke=true;SmokeAssert(ProgressSave==Session->SessionProgress && UnlockedLevel()==3,TEXT("in-session progress survives level reload even before disk retry"));Session->SessionProgress=nullptr;}
            FinishSmoke();return true;
        }
    if((SmokeScenario==TEXT("queue") || SmokeScenario==TEXT("motion")))
        {
            StartNextWave();SpawnClock=MAX_flt;bTestUnlocks=true;State()->AddCorn(1000);auto* B=Build(EDefenseKind::HayBarricade,{5,13});B->Health->Initialize(100000);
            for(int I=0;I<7;++I){auto* E=SpawnInvader(static_cast<EInvaderKind>(I%6),I==6 ? 1 : 0);E->Progress=I==6 ? 1600 : B->RouteDistance-105-I*180;E->SetActorLocation(Routes[E->Lane]->Position(E->Progress));E->Health->Initialize(100000);auto* Mesh=E->FindComponentByClass<USkeletalMeshComponent>();SmokeAssert(Mesh && Cast<UPigstyHumanoidAnim>(Mesh->GetAnimInstance()),TEXT("native blended animation graph is active"));const FName Foot=Mesh->GetBoneIndex(TEXT("foot.L"))>=0 ? TEXT("foot.L") : Mesh->GetBoneIndex(TEXT("foot_L"))>=0 ? TEXT("foot_L") : TEXT("LeftFoot");SmokeBonePositions.Add(Mesh->GetBoneLocation(Foot,EBoneSpaces::ComponentSpace));SmokeBoneMotion.Add(0);}
            return true;
        }
        if(SmokeScenario==TEXT("inspect"))
        {
            StartNextWave();SpawnClock=MAX_flt;auto* E=SpawnInvader(EInvaderKind::Heavy,0);E->Progress=1500;E->SetActorLocation(Routes[0]->Position(1500));E->Shield=0;E->ShieldCooldown=9;SmokeInspectProgress=E->Progress;SmokeInspectCooldown=E->ShieldCooldown;PC->SelectedInvader=E;PC->Inspect(E);return true;
        }
        if((SmokeScenario==TEXT("campaign") || SmokeScenario==TEXT("budget")) || SmokeScenario==TEXT("mortar-only"))
        {
            FParse::Value(FCommandLine::Get(),TEXT("PigstyStrategy="),SmokeStrategy);ProgressSave->HighestUnlocked=State()->CurrentLevel;
            if(SmokeScenario==TEXT("mortar-only")){bTestUnlocks=true;State()->AddCorn(50);Build(EDefenseKind::PumpkinMortar,{4,13});Build(EDefenseKind::PumpkinMortar,{19,13});StartNextWave();}
        }
    }
    if(Preview)
    {
        if(SmokeAge>9 && SmokeStep==1){++SmokeStep;FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(File,true,false);}
        else if(SmokeAge>11 && SmokeStep==2){SmokeAssert(true,TEXT("campaign feature capture requested"));FinishSmoke();}return true;
    }
    if((SmokeScenario==TEXT("queue") || SmokeScenario==TEXT("motion")))
    {
        for(int I=0;I<Invaders.Num();++I)if(auto* Mesh=Invaders[I]->FindComponentByClass<USkeletalMeshComponent>()){const FName Foot=Mesh->GetBoneIndex(TEXT("foot.L"))>=0 ? TEXT("foot.L") : Mesh->GetBoneIndex(TEXT("foot_L"))>=0 ? TEXT("foot_L") : TEXT("LeftFoot");SmokeBoneMotion[I]=FMath::Max(SmokeBoneMotion[I],FVector::Dist(Mesh->GetBoneLocation(Foot,EBoneSpaces::ComponentSpace),SmokeBonePositions[I]));}
        if(SmokeAge>7){bool Stable=true;for(APigstyInvader* E:Invaders)Stable&=E->AnimationSwitches<12;SmokeAssert(Stable,TEXT("queue congestion does not restart animations every frame"));SmokeAssert(SmokeBoneMotion.Last()>3,TEXT("unblocked lane retains actual skeletal foot movement"));bool Separated=true;for(int I=0;I<6;++I)for(int J=I+1;J<6;++J)Separated&=FVector::Dist2D(Invaders[I]->GetActorLocation(),Invaders[J]->GetActorLocation())>100;SmokeAssert(Separated,TEXT("mixed bodies remain separated in a blocked queue"));FinishSmoke();}return true;
    }
    if(SmokeScenario==TEXT("inspect"))
    {
        auto* E=Invaders[0].Get();if(SmokeStep==1 && SmokeAge>1){SmokeAssert(PC->IsPaused() && E->Progress==SmokeInspectProgress && E->ShieldCooldown==SmokeInspectCooldown,TEXT("inspection freezes movement and shield cooldown"));SmokeAssert(PC->Interface->IsContextVisible() && PC->GetViewTarget()!=Pig,TEXT("inspection retains details and switches to a close camera"));PC->CloseInspect();++SmokeStep;}
        else if(SmokeStep==2 && SmokeAge>2){SmokeAssert(!PC->IsPaused() && E->Progress>SmokeInspectProgress,TEXT("leaving inspection resumes the previous running state"));PC->SetPause(true);PC->Inspect(E);PC->CloseInspect();SmokeAssert(PC->IsPaused(),TEXT("inspection opened from manual pause restores manual pause"));PC->SetPause(false);FinishSmoke();}return true;
    }
    if((SmokeScenario==TEXT("campaign") || SmokeScenario==TEXT("budget")))
    {
        if(State()->Phase==EPigstyPhase::Preparing)
        {
            for(APigstyCorn* Drop:TArray<TObjectPtr<APigstyCorn>>(Pickups))Drop->Collect();
            const FIntPoint Fields[]={{11,11},{12,12},{11,12},{12,11}};const FIntPoint Cannons[]={{11,5},{12,5},{7,12},{16,12},{7,8},{16,8}};
            // Opening is always paid from the real stage budget; no bonus money or health.
            for(int I=0;I<2;++I)if(!Grid->DefenseAt(Cannons[I]))Build(EDefenseKind::CornLauncher,Cannons[I]);
            const int WantFields=State()->CurrentLevel==1 ? 2 : 1;for(int I=0;I<WantFields;++I)if(!Grid->DefenseAt(Fields[I]))Build(EDefenseKind::CornPatch,Fields[I]);
            if(State()->CurrentLevel>1 && State()->Wave==0 && !Grid->DefenseAt(Cannons[2]))Build(EDefenseKind::CornLauncher,Cannons[2]);
            if(State()->Wave>=3 && DefenseUnlocked(EDefenseKind::Beehive))for(auto C:{FIntPoint(6,12),FIntPoint(17,12)})if(!Grid->DefenseAt(C)){auto* D=Build(EDefenseKind::Beehive,C);if(D)D->Priority=EPigstyPriority::Heavy;}
            for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::CornLauncher && D->Level==1)D->TryUpgrade(D->GetActorLocation()+FVector(220,0,0),Error);
            for(int I=2;I<(SmokeStrategy==1 ? 4 : 6);++I)if(!Grid->DefenseAt(Cannons[I])){auto* D=Build(EDefenseKind::CornLauncher,Cannons[I]);if(D && SmokeStrategy==1)D->Priority=EPigstyPriority::Support;}
            if(State()->Wave>=2){for(int I=0;I<4;++I)if(!Grid->DefenseAt(Fields[I]))Build(EDefenseKind::CornPatch,Fields[I]);}
            const FIntPoint Hays[]={{5,13},{18,13}};for(auto C:Hays)if(State()->Wave>0 && !Grid->DefenseAt(C))Build(EDefenseKind::HayBarricade,C);
            if(DefenseUnlocked(EDefenseKind::MudSprinkler))for(auto C:{FIntPoint(6,13),FIntPoint(17,13)})if(!Grid->DefenseAt(C))Build(EDefenseKind::MudSprinkler,C);
            if(DefenseUnlocked(EDefenseKind::Beehive))for(auto C:{FIntPoint(6,12),FIntPoint(17,12)})if(!Grid->DefenseAt(C)){auto* D=Build(EDefenseKind::Beehive,C);if(D)D->Priority=EPigstyPriority::Heavy;}
            if(DefenseUnlocked(EDefenseKind::PumpkinMortar))for(auto C:{FIntPoint(4,13),FIntPoint(19,13)})if(!Grid->DefenseAt(C)){auto* D=Build(EDefenseKind::PumpkinMortar,C);if(D)D->Priority=EPigstyPriority::Support;}
            for(APigstyDefense* D:Defenses){const FVector P=D->GetActorLocation()+FVector(220,0,0);if(D->Level==1)D->TryUpgrade(P,Error);if(D->Level==2 && SpecialtyUnlocked(D->Kind))D->Specialize(D->Kind==EDefenseKind::CornLauncher ? (SmokeStrategy==0 ? 1 : 2) : D->Kind==EDefenseKind::Beehive ? (SmokeStrategy==0 ? 2 : 1) : SmokeStrategy+1,P,Error);}
            UE_LOG(LogTemp,Display,TEXT("PIGSTY_CAMPAIGN wave=%d corn=%s towers=%d HP=%.0f"),State()->Wave,*PigstyRules::CornText(State()->Corn),Defenses.Num(),Sty->Health->Current);StartNextWave();
        }
        if(State()->Phase==EPigstyPhase::Won || State()->Phase==EPigstyPhase::Lost){SmokeAssert(State()->Phase==EPigstyPhase::Won && State()->Wave==LevelWaves().Num() && Sty->Health->IsAlive(),TEXT("real budget and real projectiles complete this independent level"));FinishSmoke();}else if(SmokeAge>1800){SmokeAssert(false,TEXT("campaign level exceeded thirty simulated minutes"));FinishSmoke();}return true;
    }
    if(SmokeScenario==TEXT("mortar-only")){if(State()->Phase==EPigstyPhase::Preparing)StartNextWave();if(State()->Phase==EPigstyPhase::Lost || State()->Phase==EPigstyPhase::Won){SmokeAssert(State()->Phase==EPigstyPhase::Lost,TEXT("two fixed first-tier mortars cannot solve the level alone"));FinishSmoke();}else if(SmokeAge>1200){SmokeAssert(false,TEXT("mortar-only fixture timed out"));FinishSmoke();}return true;}
    return true;
}

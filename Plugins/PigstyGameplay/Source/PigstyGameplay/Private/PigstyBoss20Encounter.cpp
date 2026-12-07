#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"

bool APigstyGameMode::RunBoss20Encounter()
{
    const bool A=SmokeScenario==TEXT("boss20-budget-a"),B=SmokeScenario==TEXT("boss20-budget-b");
    const bool Preview=SmokeScenario.StartsWith(TEXT("boss20-preview-"));
    if(!A && !B && !Preview)return false;if(SmokeAge<.5f)return true;
    if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->Corn=4500;State()->Wave=8;State()->SetPhase(EPigstyPhase::WaveActive);SpawnSchedule.Empty();SpawnEntries.Empty();Spawned.Empty();SpawnIndex=0;
        auto Buy=[&](EDefenseKind K,int T,int Branch,FIntPoint Cell){FString Error;const FVector P=PigstyRules::CellToWorld(Cell,200);auto* D=Grid->TryBuild(K,Cell,P+FVector(100,0,0),Error);if(!D)return static_cast<APigstyDefense*>(nullptr);bool OK=true;if(T>=2)OK&=D->TryUpgrade(P,Error);if(T>=3)OK&=D->Specialize(Branch,P,Error);while(D->Level<T && OK)OK&=D->Evolve(P,Error);SmokeAssert(OK,TEXT("short encounter purchases valid paid upgrades"));return D;};
        int Walls=0;for(int L=0;L<2;++L){const auto& P=MapSpec().Routes[L].Corners;Walls+=Buy(EDefenseKind::HayBarricade,4,1,P.Last())!=nullptr;}
        struct FTower {EDefenseKind Kind;int Tier,Branch;};
        const TArray<FTower> TeamA={{EDefenseKind::CornLauncher,4,2},{EDefenseKind::CornLauncher,4,2},{EDefenseKind::CornLauncher,4,1},{EDefenseKind::PumpkinMortar,4,1},{EDefenseKind::PumpkinMortar,4,2},{EDefenseKind::Beehive,4,1},{EDefenseKind::MudSprinkler,3,2},{EDefenseKind::Scarecrow,4,2}};
        const TArray<FTower> TeamB={{EDefenseKind::CornLauncher,5,1},{EDefenseKind::CornLauncher,4,2},{EDefenseKind::PumpkinMortar,5,2},{EDefenseKind::Beehive,4,1},{EDefenseKind::MudSprinkler,3,1},{EDefenseKind::Scarecrow,4,2}};
        TArray<FIntPoint> Sites;for(const auto& Z:MapSpec().StrategyZones)if(Z.Label==TEXT("rear"))Sites.Append(Z.Sites);for(const auto& Z:MapSpec().StrategyZones)if(Z.Label==TEXT("middle"))Sites.Append(Z.Sites);
        for(int Y=4;Y<=10;++Y)for(int X=8;X<=16;++X)Sites.AddUnique({X,Y});
        const FVector Centre=(Routes[0]->Position(Routes[0]->Length())+Routes[1]->Position(Routes[1]->Length()))*.5f+FVector(0,500,0);
        Sites.StableSort([&](FIntPoint A,FIntPoint B){return FVector::DistSquared2D(PigstyRules::CellToWorld(A,200),Centre)<FVector::DistSquared2D(PigstyRules::CellToWorld(B,200),Centre);});
        int Made=0;for(const auto& S:B ? TeamB : TeamA){bool Built=false;for(auto C:Sites)if(!Grid->DefenseAt(C))if(Buy(S.Kind,S.Tier,S.Branch,C)){Built=true;break;}Made+=Built;}
        SmokeAssert(Walls==2 && Made==(B ? TeamB.Num() : TeamA.Num()) && State()->Corn==(B ? 40 : 265),TEXT("4500-corn encounter uses actual legal map sites and exact 4460/4235 investments"));
        auto Spawn=[&](EInvaderKind K,int Lane,int Tier){auto* E=SpawnInvader(K,Lane,Tier);PlaceArrival(E,FMath::Max(0.f,Routes[Lane]->Length()-1400),0);E->bBossEngaged=true;return E;};
        auto* First=Spawn(B ? EInvaderKind::Farmhand : EInvaderKind::Heavy,0,5);auto* Second=Spawn(B ? EInvaderKind::Saboteur : EInvaderKind::Priest,1,5);
        for(auto* Boss:{First,Second})for(EInvaderKind K:{EInvaderKind::Farmhand,EInvaderKind::Heavy,EInvaderKind::Slinger})SpawnReinforcement(Boss,K,PigstyRules::MaxInvaderTier(K)>=4 ? 4 : 3);
        Pig->SetActorLocation(PigstyRules::CellToWorld({12,7},200)+FVector(0,0,100));Pig->CameraBoom->TargetArmLength=1800;SmokeInspectCooldown=SmokeAge;
        if(Preview){for(APigstyDefense* D:Defenses){D->SetActorTickEnabled(false);if(D->Kind==EDefenseKind::Beehive){D->HealingCharges=D->NectarCharges=0;D->StoredHealClock=D->NectarScanClock=100;}}int Offset[3]={0,0,0};for(APigstyInvader* E:Invaders){PlaceArrival(E,FMath::Max(0.f,Routes[E->Lane]->Length()-650-Offset[E->Lane]),0);Offset[E->Lane]+=130;E->SetActorTickEnabled(false);}
            Pig->SetActorLocation((First->GetActorLocation()+Second->GetActorLocation())*.5f+FVector(0,250,100));Pig->CameraBoom->TargetArmLength=2300;
            if(SmokeScenario.EndsWith(TEXT("dome"))){First->ChargeWall=Grid->DefenseAt(MapSpec().Routes[0].Corners.Last());First->OpenDome();}
            else{for(APigstyDefense* D:Defenses)if(D->IsAttackTower()){D->ApplyHolyControl(Second,true);if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedDefense=D;break;}}
        }
        return true;
    }
    if(Preview){
        auto* PC=Cast<APigstyController>(Pig->GetController());if(PC && PC->Interface){PC->Interface->TaskPendingNotice.Empty();PC->Interface->TaskBannerUntil=0;PC->Interface->TaskSeenState=int(FieldTaskView().State);}
        if(SmokeStep==1 && SmokeAge>2.5f){++SmokeStep;if(!SmokeScenario.EndsWith(TEXT("dome"))){APigstyDefense* Hive=nullptr;auto* Target=PC ? PC->SelectedDefense.Get() : nullptr;APigstyInvader* Priest=nullptr;for(APigstyInvader* E:Invaders)if(E->Kind==EInvaderKind::Priest)Priest=E;for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::Beehive && D->Branch==1)Hive=D;
                if(Target && Priest)Target->ApplyHolyControl(Priest,true);SmokeAssert(Target && Target->HasHolyControl(true),TEXT("rendered holy preview has a real active paralysis state"));
                if(SmokeScenario.EndsWith(TEXT("cleanse")) && Hive && Target){ResolveHiveBottle(Hive,Target,Hive->Stats().HealFraction,Hive->Stats().HealFlat);SmokeAssert(!Target->HasHolyControl() && Target->HolyImmunity==6,TEXT("rendered cleanse preview shows actual removal and six-second immunity"));}}
            return true;}
        if(SmokeStep==2 && SmokeAge>2.65f){++SmokeStep;FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(File,true,false);}
        if(SmokeAge>3.2f)FinishSmoke();return true;
    }
    if(SmokeAge-SmokeInspectCooldown>=120 || State()->Phase==EPigstyPhase::Lost || State()->Phase==EPigstyPhase::Won){
        SmokeAssert(SmokeAge-SmokeInspectCooldown>1,TEXT("paid short encounter advances normally without an immediate setup failure"));
        UE_LOG(LogTemp,Display,TEXT("BOSS20_ENCOUNTER_RESULT %s elapsed=%.1f sty=%.1f deaths=%d shield_spent=%.1f protected=%.1f breaker=%.1f"),*SmokeScenario,SmokeAge-SmokeInspectCooldown,Sty->Health->Current,State()->Defeated,DomeSpentTotal,DomeProtectedTotal,DomeBonusTotal);
        FinishSmoke();
    }
    return true;
}

#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/PlatformTime.h"
#include "GameFramework/CharacterMovementComponent.h"

bool APigstyGameMode::RunTelemetryChecks()
{
    if(!SmokeScenario.StartsWith(TEXT("telemetry")))return false;if(SmokeAge<.3f || !Pig)return true;
    auto* PC=Cast<APigstyController>(Pig->GetController());if(!PC || !Recorder)return true;
    if(SmokeScenario==TEXT("telemetry-stress")){
        if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->Corn=100000;StartNextWave();SpawnClock=MAX_flt;Recorder->Detailed=false;Recorder->ShowNumbers=true;
            const FVector Center=PigstyRules::CellToWorld({12,9},Balance->CellSize);TArray<FIntPoint> Cells;for(int X=1;X<23;++X)for(int Y=4;Y<19;++Y)if(Grid->CellKind({X,Y})==EFarmCellKind::Ground)Cells.Add({X,Y});Cells.StableSort([&](const FIntPoint& A,const FIntPoint& B){return FVector::DistSquared2D(Center,PigstyRules::CellToWorld(A,Balance->CellSize))<FVector::DistSquared2D(Center,PigstyRules::CellToWorld(B,Balance->CellSize));});
            FString Error;const EDefenseKind Kinds[]={EDefenseKind::CornLauncher,EDefenseKind::PumpkinMortar,EDefenseKind::Beehive,EDefenseKind::CornLauncher,EDefenseKind::Beehive};
            for(int I=0;I<20 && I<Cells.Num();++I){const auto Pos=PigstyRules::CellToWorld(Cells[I],Balance->CellSize);auto* D=Grid->TryBuild(Kinds[I%5],Cells[I],Pos+FVector(220,0,0),Error);if(!D)continue;D->TryUpgrade(Pos,Error);D->Specialize(I%2+1,Pos,Error);D->Evolve(Pos,Error);}
            for(int I=0;I<36;++I){auto* E=SpawnInvader(EInvaderKind::Farmhand,I%2);E->SetActorLocation(Center+FVector((I%9-4)*110,(I/9-2)*110,0));E->SetActorTickEnabled(false);E->Health->Initialize(1000000);}
            Pig->SetActorLocation(Center+FVector(0,-600,180));if(auto* M=Pig->GetCharacterMovement())M->DisableMovement();PC->Interface->StatsVisible=true;SmokeFrameTimes.Empty();SmokeInspectProgress=SmokeAge;
        }else{const float Age=SmokeAge-SmokeInspectProgress;if(Age>1 && Age<8)SmokeFrameTimes.Add(FApp::GetDeltaTime());if(Age>8){double Sum=0;for(double F:SmokeFrameTimes)Sum+=F;const double FPS=Sum>0 ? SmokeFrameTimes.Num()/Sum : 0;SmokeAssert(Defenses.Num()==20,TEXT("statistics stress uses twenty normally purchased mixed defenses"));SmokeAssert(Recorder->DamageEvents>50 && Recorder->Numbers.Num()<=128,TEXT("stress observes independent hits while floating display stays bounded"));SmokeAssert(SmokeFrameTimes.Num()>60 && FPS>=30,TEXT("statistics, damage numbers and twenty towers maintain thirty average rendered FPS in the short frozen-crowd fixture"));UE_LOG(LogTemp,Display,TEXT("PIGSTY_STATS_PERF frames=%d fps=%.2f damage_events=%llu floats=%d"),SmokeFrameTimes.Num(),FPS,Recorder->DamageEvents,Recorder->Numbers.Num());Recorder->Flush(true);FinishSmoke();}}
        return true;
    }
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=100000;StartNextWave();SpawnClock=MAX_flt;
        auto Tower=[&](EDefenseKind K,FVector P,int Tier=1,int Branch=0){auto* D=GetWorld()->SpawnActor<APigstyDefense>(P,FRotator::ZeroRotator);D->Configure(this,K,{10+Defenses.Num(),9});D->SetActorTickEnabled(false);Defenses.Add(D);State()->TrySpendCorn(D->Spec().Cost);FString Error;if(Tier>=2)D->TryUpgrade(P,Error);if(Tier>=3)D->Specialize(Branch,P,Error);for(int I=4;I<=Tier;++I)D->Evolve(P,Error);Recorder->Stage(D,TEXT("build"));return D;};
        auto Person=[&](FVector P){auto* E=SpawnInvader(EInvaderKind::Farmhand,0);E->SetActorTickEnabled(false);E->Shield=0;E->Protector.Reset();E->SetActorLocation(P);E->Health->Initialize(10000);return E;};
        auto* A=Tower(EDefenseKind::CornLauncher,{0,0,0},4,1);auto* H=Tower(EDefenseKind::Beehive,{-300,0,0},4,1);auto* W=Tower(EDefenseKind::HayBarricade,{300,0,0},4,1);auto* E=Person({0,-400,0});
        const auto CA=Recorder->Context(A,EPigstyHitStyle::Beam),CH=Recorder->Context(H,EPigstyHitStyle::Queen);const uint32 Aid=CA.Source,Hid=CH.Source;
        const double Before=Recorder->Team(false).Get(EPigstyMetric::Life);E->ReceiveDamage(25,EPigstyDamage::Direct,false,false,0,CA);
        SmokeAssert(FMath::IsNearlyEqual(float(Recorder->Team(false).Get(EPigstyMetric::Life)-Before),25.f),TEXT("actual health damage is recorded exactly once with its originating tower"));
        W->Health->Current-=100;W->Health->HealFrom(40,Hid);W->Health->HealFrom(200,Hid);const auto* HR=Recorder->Rows.Find(Hid);
        SmokeAssert(HR && HR->Total.Get(EPigstyMetric::Heal)==100 && HR->Total.Get(EPigstyMetric::HealRequested)==240,TEXT("effective and overhealing are separated and attributed to the healer"));
        W->Health->Current-=30;W->Health->HealFrom(30,0,TEXT("Repair"));SmokeAssert(Recorder->Rows[Hid].Total.Get(EPigstyMetric::Heal)==100,TEXT("paid repair is excluded from passive allied healing credit"));
        A->ApplyRage(6,.8f,Hid);auto Amplified=Recorder->Context(A);E->ReceiveDamage(135,EPigstyDamage::Direct,false,false,0,Amplified);
        const auto Team=Recorder->Team(false);SmokeAssert(FMath::Abs(Team.Get(EPigstyMetric::AttributedLife)+Team.Get(EPigstyMetric::Amp)-Team.Get(EPigstyMetric::Life))<.01,TEXT("estimated amplification partitions contribution without inflating actual team damage"));
        const int CountBefore=Recorder->DamageEvents;E->ApplyBeeHit(10,.5f,3,.1f,2,0,CH);const double PoisonBefore=Recorder->Rows[Hid].Total.Get(EPigstyMetric::Life);E->AdvanceStatuses(.1f);E->AdvanceStatuses(.1f);
        SmokeAssert(Recorder->DamageEvents==CountBefore+3 && Recorder->Rows[Hid].Total.Get(EPigstyMetric::Life)>PoisonBefore,TEXT("each direct and periodic tick remains an independent recorded event"));
        if(FApp::CanEverRender()){int Floats=0,Ticks=0;for(const auto& N:Recorder->Numbers)if(N.Target==E->GetUniqueID() && N.Periodic){++Floats;Ticks+=N.MergedTicks;}SmokeAssert(Floats==1 && Ticks==2,TEXT("periodic damage merges into one display bucket while two raw ticks remain recorded"));}
        auto* Shot=GetWorld()->SpawnActor<APigstyProjectile>();Shot->CombatContext=CA;Shot->Configure(this,E,false,30,0,false);A->Destroy();Shot->Impact();SmokeAssert(Recorder->Rows.Contains(Aid) && Recorder->Rows[Aid].Total.Get(EPigstyMetric::Life)>25,TEXT("a projectile retains its value source context after its tower is destroyed"));
        Recorder->Rows[Aid].Alive=false;
        const auto Ranked=Recorder->Ranking(false,0);double Sum=0;bool HealerScored=false;for(const auto& X:Ranked){const double V=Recorder->Score(X.Total,Recorder->Team(false),0);Sum+=V;HealerScored|=X.ID==Hid && V>0;}
        bool PartsMatch=true;for(const auto& X:Ranked){const auto Parts=Recorder->ScoreParts(X.Total,Recorder->Team(false),0);PartsMatch&=FMath::Abs(Parts.Key+Parts.Value-Recorder->Score(X.Total,Recorder->Team(false),0))<.001;}SmokeAssert(PartsMatch,TEXT("stacked output and support bar segments equal the sorted combined contribution"));
        SmokeAssert(HealerScored && FMath::Abs(Sum-100)<.01,TEXT("support appears in normalized contribution rankings whose shares sum to one hundred"));
        SmokeAssert(Recorder->UnknownDamageEvents==0,TEXT("the diagnostic damage has complete source attribution"));
        PC->Interface->StatisticsClicked();SmokeAssert(PC->Interface->StatsVisible && !PC->IsPaused(),TEXT("Tab-style compact statistics is realtime and initially opt-in"));
        PC->Interface->StatisticsExpanded();SmokeAssert(PC->bStatsDetails && PC->IsPaused(),TEXT("expanded statistics pauses combat"));PC->Inspect(E);PC->OpenDetails(E);SmokeAssert(!PC->bInspecting && !PC->bDetailsOpen && PC->IsPaused(),TEXT("modal statistics blocks inspection shortcuts and nested pause states"));PC->Interface->StatisticsClosed();SmokeAssert(!PC->bStatsDetails && !PC->IsPaused(),TEXT("closing expanded statistics restores the running state"));
        PC->SetPause(true);PC->Interface->StatisticsExpanded();PC->Interface->StatisticsClosed();SmokeAssert(PC->IsPaused(),TEXT("statistics also preserves a pre-existing pause"));PC->SetPause(false);
        Recorder->Flush(true);FString Saved;const bool Exists=FFileHelper::LoadFileToString(Saved,*(Recorder->Directory/TEXT("run.json")));TSharedPtr<FJsonObject> Parsed;auto Reader=TJsonReaderFactory<>::Create(Saved);SmokeAssert(Exists && FJsonSerializer::Deserialize(Reader,Parsed) && Parsed->GetNumberField(TEXT("damage_events"))==Recorder->DamageEvents,TEXT("local exported summary roundtrips the observed event count"));
        if(SmokeScenario==TEXT("telemetry-rules")){
            State()->SetPhase(EPigstyPhase::Preparing);auto* SaleTower=Tower(EDefenseKind::CornLauncher,{500,0,0});const uint32 SaleID=Recorder->Register(SaleTower);FString SaleError;
            const bool Sold=SaleTower->Sell(SaleError);const auto& SaleRow=Recorder->Rows.FindChecked(SaleID);
            SmokeAssert(Sold && SaleRow.Sold && !SaleRow.Alive && SaleRow.Investment==60,TEXT("sale retains source identity and original investment independently of destruction"));
            Recorder->Tick(2);double ExpectedLoss=0;for(const auto& Row:Recorder->Rows)if(!Row.Value.Alive && !Row.Value.Sold)ExpectedLoss+=Row.Value.Investment;
            SmokeAssert(!Recorder->Samples().IsEmpty() && FMath::Abs(Recorder->Samples().Last()->AsObject()->GetNumberField(TEXT("loss_value"))-ExpectedLoss)<.01,TEXT("pressure loss excludes voluntary sale value"));
            FinishSmoke();return true;
        }
        // Staged native screenshots: diagnostic funds and frozen actors, not a balance playthrough.
        Pig->SetActorLocation({0,-800,180});if(auto* M=Pig->GetCharacterMovement())M->DisableMovement();
        for(int I=0;I<10;++I){auto* T=Person({float((I%5-2)*160),float(-400-I/5*200),0});auto C=CH;C.Critical=I%3==0;C.Style=I%3==0 ? EPigstyHitStyle::Queen : I%3==1 ? EPigstyHitStyle::Blast : EPigstyHitStyle::Poison;T->ReceiveDamage(25+I*15,EPigstyDamage::Sting,false,false,0,C);}
        Recorder->BattleSeconds=8;Recorder->WaveSeconds=8;H->NectarCharges=1;auto* Empty=Tower(EDefenseKind::Beehive,{450,250,0},4,1);Empty->NectarCharges=0;Empty->HealingCharges=0;for(APigstyInvader* Unit:Invaders)if(Unit && Unit->IsAlive()){Unit->FatigueStacks.Add({});Unit->FatigueStacks.Last().Remaining=8;Unit->BriarRemaining=4;Unit->BriarVulnerability=.2f;}
        if(SmokeScenario==TEXT("telemetry-detail"))PC->Interface->StatisticsExpanded();
    }
    if(SmokeStep==1 && SmokeAge>5){
        ++SmokeStep;
        if(SmokeScenario!=TEXT("telemetry-detail")){for(APigstyInvader* E:Invaders)if(E && E->IsAlive()){FPigstyCombatContext C;C.Source=2;C.Style=E->GetUniqueID()%2 ? EPigstyHitStyle::Queen : EPigstyHitStyle::Poison;C.Critical=E->GetUniqueID()%3==0;E->ReceiveDamage(35,EPigstyDamage::Sting,false,false,0,C);}PC->SetPause(true);}
        return true;
    }
    if(SmokeStep==2 && SmokeAge>5.3f){++SmokeStep;
        SmokeAssert(PC->bStatsDetails || !Recorder->Numbers.IsEmpty(),TEXT("damage capture retains independent visible number records"));
        FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(File,true,false);return true;
    }
    if(SmokeStep==3 && SmokeAge>7){PC->Interface->StatisticsClosed();PC->SetPause(false);SmokeAssert(Recorder->Numbers.Num()<=128,TEXT("floating numbers remain pooled and bounded independently of event records"));FinishSmoke();}
    return true;
}

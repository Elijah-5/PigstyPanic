#include "PigstyBalanceAudit.h"
#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "JsonObjectConverter.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace {
using FRows=TArray<TSharedPtr<FJsonValue>>;
struct FLoad {EDefenseKind Kind;int Tier=1,Branch=0;};
struct FCase {
    FString Suite,Mode=TEXT("static"),Profile=TEXT("plain"),Label;
    TArray<FLoad> Loads;
    int Count=1,Seed=8191;
    float Duration=60;
    FString Study,Background,Variant;float Budget=0;int Rank=1;
    bool NoRage=false;float HorizonWeight=1,BackgroundWeight=.5f;
};
struct FTrial {
    FCase C;int Lane=0;double Start=0,NextSample=0,Previous=0;
    FVector Center;
    TArray<TWeakObjectPtr<APigstyDefense>> Towers,Receivers;
    TArray<TWeakObjectPtr<APigstyInvader>> Targets;
    TArray<double> RespawnAt;
    TArray<float> Recontact;
    TWeakObjectPtr<APigstyInvader> Healer,Thrower;double NextPacket=30;
    TWeakObjectPtr<APigstyDefense> Source;
    FRandomStream Critical;
    double Life=0,Shield=0,Raw=0,Periodic=0,Life10=0,Shield10=0;
    double DefenseLost=0,GuardSpent=0,DefenseHealed=0,HealRequested=0,MainHealed=0,NearbyHealed=0,GuardHealed=0,EnemyHealed=0;
    double RageTime=0,InRangeTime=0,FirstHit=-1,LastHit=-1,ShieldBreak=-1,SealBreak=-1,HoldTime=-1;
    float HealClock=0,ThrowClock=0,AttackClock=0;
    TArray<float> InitialHP,InitialAssetCosts;TArray<float> AttackClocks;int Reinvested=0,Collected=0;double NextCollection=8;TArray<TWeakObjectPtr<APigstyCorn>> FarmPiles;TArray<TWeakObjectPtr<APigstyDefense>> FireVictims;float ObjectiveHP=400,ObjectiveMaximum=400;
    int Hits=0,SealsRemoved=0,FinishCount=0,CritCount=0,StartingSeals=0,BuildCost=0,KillCount=0,Harvested=0,GuardRolls=0,GuardBlocks=0,IncomingHits=0;
    FRows Samples;
    bool Done=false;
};
}

// Diagnostic state is private to an explicitly launched smoke process. The loaded
// data asset is never edited or saved; prices and upgrades use normal interfaces.
struct FPigstyBalanceAudit {
    APigstyGameMode* Game=nullptr;
    TArray<FCase> Cases;
    TArray<TUniquePtr<FTrial>> Active;
    TMap<const APigstyInvader*,FTrial*> EnemyCases;
    TMap<const UPigstyHealth*,FTrial*> HealthCases;
    TMap<const APigstyDefense*,FTrial*> TowerCases;
    FRows Results,Inventory;
    TMap<FString,TArray<FCase>> ReusedCases;int LogicalCases=0;
    bool HasRandomness(const TArray<FLoad>& Loads,const FString& Profile) const {for(const auto& L:Loads){const auto S=Game->Balance->Defense(L.Kind).Stats(L.Tier,L.Branch);if(S.NuclearChance+S.SuperChance>0 || (L.Kind==EDefenseKind::Beehive && ((L.Branch==2 && L.Tier>=5) || (L.Branch==1 && L.Tier>=4))) || S.VortexInterval>0 || (Profile==TEXT("fire") && L.Kind==EDefenseKind::Scarecrow))return true;}return false;}
    FString Signature(const FCase& C) const {FString K=C.Suite+TEXT("/")+C.Mode+TEXT("/")+C.Profile+TEXT("/")+C.Background+TEXT("/")+C.Variant+FString::Printf(TEXT("/%d/%d/%.2f/%.2f/%d"),C.Count,HasRandomness(C.Loads,C.Profile) ? C.Seed : 0,C.Duration,C.Budget,C.Rank);for(const auto& L:C.Loads)K+=TEXT("/")+Key(L);return K;}
    FString Suite;
    int Next=0,Finished=0,BatchSize=12,BuildErrors=0,BaseRoutes=0;
    bool Counting=false;float EncounterAuraClock=0;
    TArray<FLoad> OutputStages,AllStages;
    TArray<int> Densities={1,3,4,6,8,12};bool Compact=false;

    int Cost(const FLoad& L) const {
        const auto& S=Game->Balance->Defense(L.Kind);int R=0;
        for(int T=1;T<=L.Tier;++T)R+=S.StagePrice(T,L.Branch);
        return R;
    }
    FString Key(const FLoad& L) const {return FString::Printf(TEXT("%d-%d-%d"),int(L.Kind),L.Tier,L.Branch);}
    void Add(FString Group,TArray<FLoad> Loads,int N=1,int Seed=8191,FString Mode=TEXT("static"),FString Profile=TEXT("plain"),FString Label=TEXT(""),bool NoRage=false,float Duration=60) {
        FCase C;C.Suite=Group;C.Loads=Loads;C.Count=N;C.Seed=Seed;C.Mode=Mode;C.Profile=Profile;C.Label=Label;C.NoRage=NoRage;C.Duration=Duration;Cases.Add(C);
    }
    TMap<FIntPoint,TArray<FLoad>> ReferenceCache;
    TArray<FLoad> Reference(int Budget,int MaxTier){
        const FIntPoint CacheKey(Budget,MaxTier);if(auto* Old=ReferenceCache.Find(CacheKey))return *Old;
        TArray<FLoad> Choices;TArray<float> Power;for(int T=1;T<=MaxTier;++T)for(int B=T>=3 ? 1 : 0;B<=(T>=3 ? 2 : 0);++B){FLoad L{EDefenseKind::CornLauncher,T,B};const auto V=Game->Balance->Defense(L.Kind).Stats(T,B);Choices.Add(L);Power.Add(V.BeamDPS.IsEmpty() ? V.Damage*V.BurstCount/V.Interval : V.BeamDPS.Last());}
        const int Width=Budget+1;TArray<float> DP;TArray<int> Pick;DP.Init(-1,Width*7);Pick.Init(-1,Width*7);DP[0]=0;
        for(int N=0;N<6;++N)for(int Used=0;Used<=Budget;++Used)if(DP[N*Width+Used]>=0)for(int I=0;I<Choices.Num();++I){const int NewCost=Used+Cost(Choices[I]);if(NewCost>Budget)continue;const int Index=(N+1)*Width+NewCost;const float Score=DP[N*Width+Used]+Power[I];if(Score>DP[Index]+.001f){DP[Index]=Score;Pick[Index]=I;}}
        int Best=0;for(int I=1;I<DP.Num();++I)if(DP[I]>DP[Best]+.001f)Best=I;TArray<FLoad> Result;int N=Best/Width,Used=Best%Width;while(N>0){const int I=Pick[N*Width+Used];if(I<0)break;Result.Add(Choices[I]);Used-=Cost(Choices[I]);--N;}
        ReferenceCache.Add(CacheKey,Result);return Result;
    }
    void Configure(APigstyGameMode* G) {
        Game=G;BaseRoutes=G->Routes.Num();FString Layout;FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditLayout="),Layout);Compact=Layout==TEXT("compact");Suite=TEXT("core");FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditSuite="),Suite);
        FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditBatch="),BatchSize);BatchSize=FMath::Clamp(BatchSize,1,20);
        Game->bTestUnlocks=true;Game->PrimaryActorTick.bTickEvenWhenPaused=true;UGameplayStatics::SetGamePaused(Game,false);
        if(auto* PC=Cast<APigstyController>(Game->GetWorld()->GetFirstPlayerController())){PC->SetIgnoreMoveInput(true);PC->SetIgnoreLookInput(true);PC->SetActorTickEnabled(false);if(PC->Interface)PC->Interface->RemoveFromParent();}
        Game->State()->SetPhase(EPigstyPhase::Preparing);Game->State()->Corn=1000000;
        if(Game->Pig){Game->Pig->SetActorLocation({0,-1000,200});Game->Pig->SetActorTickEnabled(false);if(auto* M=Game->Pig->GetCharacterMovement()){M->StopMovementImmediately();M->DisableMovement();M->SetComponentTickEnabled(false);}}
        for(const auto& S:Game->Balance->Defenses) {
            for(int T=1;T<=S.MaximumTier();++T)for(int B=(T<3 ? 0 : 1);B<=(T<3 ? 0 : 2);++B){
                if((T==4 && S.EvolutionPrice(B)<=0) || (T==5 && S.AscensionPrice(B)<=0))continue;
                FLoad L{S.Kind,T,B};AllStages.Add(L);auto R=MakeShared<FJsonObject>();
                R->SetStringField(TEXT("key"),Key(L));R->SetStringField(TEXT("name"),S.Name.ToString());
                R->SetNumberField(TEXT("kind"),int(S.Kind));R->SetNumberField(TEXT("tier"),T);R->SetNumberField(TEXT("branch"),B);
                R->SetNumberField(TEXT("total_cost"),Cost(L));R->SetNumberField(TEXT("upgrade_cost"),S.StagePrice(T,B));
                auto Stats=MakeShared<FJsonObject>();const auto V=S.Stats(T,B);
                FJsonObjectConverter::UStructToJsonObject(FDefenseStats::StaticStruct(),&V,Stats,0,0);
                R->SetObjectField(TEXT("stats"),Stats);Inventory.Add(MakeShared<FJsonValueObject>(R));
                if(S.Kind==EDefenseKind::CornLauncher || S.Kind==EDefenseKind::PumpkinMortar || S.Kind==EDefenseKind::Beehive)OutputStages.Add(L);
            }
        }
        for(int Seed=0;Seed<20;++Seed)for(int T:{3,4,5})Add(TEXT("calibration"),{{EDefenseKind::Beehive,T,2}},1,8191+7919*Seed);
        for(const auto& L:OutputStages)for(int N:Densities) {
            Add(TEXT("core"),{L},N);
            Add(TEXT("moving"),{L},N,8191,TEXT("moving"));
        }
        for(EDefenseKind K:{EDefenseKind::CornLauncher,EDefenseKind::PumpkinMortar,EDefenseKind::Beehive})for(int T:{3,4,5}) {
            for(int N:Densities)Add(TEXT("finite"),{{K,T,K==EDefenseKind::CornLauncher ? 2 : K==EDefenseKind::PumpkinMortar ? 1 : 2}},N,8191,TEXT("finite"));
        }
        for(int Seed=0;Seed<20;++Seed)for(int T:{4,5})for(int N:Densities) {
            const int S=8191+7919*Seed;
            Add(TEXT("random"),{{EDefenseKind::PumpkinMortar,T,1}},N,S);
            Add(TEXT("random"),{{EDefenseKind::Beehive,T,2}},N,S);
            Add(TEXT("random"),{{EDefenseKind::Beehive,T,2}},N,S,TEXT("static"),TEXT("plain"),TEXT("queen_without_rage"),true);
        }
        const TArray<TArray<FLoad>> Budgets={
            {{EDefenseKind::Beehive,5,2},{EDefenseKind::CornLauncher,2,0}},
            {{EDefenseKind::CornLauncher,5,1},{EDefenseKind::CornLauncher,2,0},{EDefenseKind::CornLauncher,1,0}},
            {{EDefenseKind::CornLauncher,5,2},{EDefenseKind::CornLauncher,3,1},{EDefenseKind::CornLauncher,1,0}},
            {{EDefenseKind::PumpkinMortar,5,1}},{{EDefenseKind::PumpkinMortar,5,2}},
            {{EDefenseKind::CornLauncher,4,2},{EDefenseKind::CornLauncher,4,2},{EDefenseKind::PumpkinMortar,3,2},{EDefenseKind::CornLauncher,1,0}},
            {{EDefenseKind::MudSprinkler,3,1},{EDefenseKind::CornLauncher,4,2},{EDefenseKind::PumpkinMortar,3,1},{EDefenseKind::CornLauncher,3,1}}
        };
        for(int I=0;I<Budgets.Num();++I)for(int Seed=0;Seed<20;++Seed)for(int N:Densities)Add(TEXT("budget"),Budgets[I],N,8191+7919*Seed,TEXT("static"),TEXT("plain"),FString::Printf(TEXT("budget_%d"),I));
        const TArray<FLoad> MechanismStages={{EDefenseKind::CornLauncher,1,0},{EDefenseKind::CornLauncher,3,1},{EDefenseKind::CornLauncher,3,2},{EDefenseKind::CornLauncher,4,1},{EDefenseKind::CornLauncher,5,1},{EDefenseKind::CornLauncher,5,2},{EDefenseKind::PumpkinMortar,3,1},{EDefenseKind::PumpkinMortar,5,1},{EDefenseKind::Beehive,1,0},{EDefenseKind::Beehive,3,2},{EDefenseKind::Beehive,5,2}};
        for(const auto& L:MechanismStages){Add(TEXT("mechanics"),{L},1,8191,TEXT("static"),TEXT("armor"));Add(TEXT("mechanics"),{L},6,8191,TEXT("static"),TEXT("shared"));Add(TEXT("mechanics"),{L},1,8191,TEXT("static"),TEXT("holy"),TEXT(""),false,180);}
        for(int T:{1,2,3})for(int B=(T==3 ? 1 : 0);B<=(T==3 ? 2 : 0);++B)Add(TEXT("support"),{{EDefenseKind::CornPatch,T,B}},1,8191,TEXT("economy"));
        for(FString M:{TEXT("healing_ceiling"),TEXT("healing_low_load")}){
            Add(TEXT("support"),{},1,8191,M,TEXT("plain"),TEXT("healing_baseline"));
            Add(TEXT("support"),{},6,8191,M,TEXT("plain"),TEXT("healing_baseline_six"));
            Add(TEXT("support"),{{EDefenseKind::CornPatch,3,1}},1,8191,M);
            for(int T:{3,4,5})if(Game->Balance->Defense(EDefenseKind::Beehive).StagePrice(T,1)>0 && Game->Balance->Defense(EDefenseKind::Beehive).Stats(T,1).HealFraction>0)for(int N:{1,3,6})Add(TEXT("support"),{{EDefenseKind::Beehive,T,1}},N,8191,M);
        }
        for(int T=1;T<=5;++T)for(int B=(T>=3 ? 1 : 0);B<=(T>=3 ? 2 : 0);++B)Add(TEXT("support"),{{EDefenseKind::HayBarricade,T,B}},6,8191,TEXT("wall"),TEXT("plain"),TEXT(""),false,150);
        Add(TEXT("support"),{},1,8191,TEXT("guard"),TEXT("plain"),TEXT("guard_baseline"));
        for(int T=1;T<=4;++T)for(int B=(T>=3 ? 1 : 0);B<=(T>=3 ? 2 : 0);++B)for(int Seed=0;Seed<20;++Seed)Add(TEXT("support"),{{EDefenseKind::Scarecrow,T,B}},1,8191+7919*Seed,TEXT("guard"));
        for(int N:Densities){
            Add(TEXT("support"),{},N,8191,TEXT("antiheal"),TEXT("plain"),TEXT("antiheal_baseline"));
            for(const auto& L:OutputStages)if(L.Kind==EDefenseKind::Beehive)Add(TEXT("support"),{L},N,8191,TEXT("antiheal"));
        }
        for(FString M:{TEXT("moving"),TEXT("static")}){
            Add(TEXT("support"),{{EDefenseKind::CornLauncher,4,2}},6,8191,M,TEXT("plain"),TEXT("mud_baseline"));
            for(int T:{1,2,3})for(int B=(T==3 ? 1 : 0);B<=(T==3 ? 2 : 0);++B)Add(TEXT("support"),{{EDefenseKind::CornLauncher,4,2},{EDefenseKind::MudSprinkler,T,B}},6,8191,M,TEXT("plain"),TEXT("mud_pair"));
        }
        Add(TEXT("support"),{},1,8191,TEXT("douse"),TEXT("plain"),TEXT("douse_baseline"));
        for(int T:{1,2,3})for(int B=(T==3 ? 1 : 0);B<=(T==3 ? 2 : 0);++B)Add(TEXT("support"),{{EDefenseKind::MudSprinkler,T,B}},1,8191,TEXT("douse"));
        for(int Seed=0;Seed<20;++Seed)for(int N:Densities){
            const int S=8191+7919*Seed;
            Add(TEXT("support"),{{EDefenseKind::CornLauncher,5,1}},N,S,TEXT("static"),TEXT("plain"),TEXT("factorial_beam"));
            Add(TEXT("support"),{{EDefenseKind::Beehive,5,2}},N,S,TEXT("static"),TEXT("plain"),TEXT("factorial_queen"));
            Add(TEXT("support"),{{EDefenseKind::CornLauncher,5,1},{EDefenseKind::Beehive,5,2}},N,S,TEXT("static"),TEXT("plain"),TEXT("factorial_pair"));
        }
        const bool StrengthV2=FParse::Param(FCommandLine::Get(),TEXT("PigstyStrengthV2"));
        for(const auto& L:AllStages)for(int Background=0;Background<(StrengthV2 ? 4 : 2);++Background)for(FString Profile:{TEXT("normal"),TEXT("fast"),TEXT("dense"),TEXT("armor"),TEXT("holy"),TEXT("fire"),TEXT("economy")}){
            const float Budget=FMath::Max(60,Cost(L));const int T=StrengthV2 ? Budget>=900 ? 3 : Budget>=300 ? 2 : 1 : FMath::Clamp(L.Tier-1,1,4);
            TArray<FLoad> Base={{Background==1 ? EDefenseKind::PumpkinMortar : EDefenseKind::CornLauncher,T,T>=3 ? 2 : 0},{Background==2 ? EDefenseKind::CornLauncher : Background==3 ? EDefenseKind::Scarecrow : EDefenseKind::HayBarricade,T,T>=3 ? 1 : 0}};
            for(int Horizon=0;Horizon<(StrengthV2 ? 2 : 1);++Horizon)for(int Variant=0;Variant<3;++Variant){
                auto Loads=Base;if(Variant==2)Loads.Add(L);if(Variant==1)Loads.Append(Reference(Budget,L.Tier));
                const bool Random=HasRandomness(Loads,Profile);
                int RequestedSeeds=5;FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditSeeds="),RequestedSeeds);const int Seeds=Random && (StrengthV2 || Variant==2) ? FMath::Clamp(RequestedSeeds,1,20) : 1;
                for(int Seed=0;Seed<Seeds;++Seed){Add(TEXT("strength"),Loads,Profile==TEXT("dense") ? 12 : 6,8191+7919*Seed,TEXT("encounter"),Profile,TEXT(""),false,StrengthV2 ? Horizon==0 ? 60 : 240 : Profile==TEXT("economy") ? 240 : 60);
                    auto& C=Cases.Last();C.Study=Key(L);const TCHAR* Names[]={TEXT("corn-wall"),TEXT("mortar-wall"),TEXT("no-wall"),TEXT("projectile-cover")};
                    C.Background=StrengthV2 ? FString(Names[Background])+FString::Printf(TEXT("/%d"),Horizon==0 ? 60 : 240) : Background==0 ? TEXT("corn") : TEXT("mortar");
                    C.HorizonWeight=StrengthV2 ? Horizon==0 ? .3f : .7f : 1;C.BackgroundWeight=StrengthV2 ? .25f : .5f;
                    C.Variant=Variant==0 ? TEXT("baseline") : Variant==1 ? TEXT("reference") : TEXT("candidate");C.Budget=Budget;C.Rank=StrengthV2 ? Budget>=700 ? 4 : Budget>=250 ? 3 : 2 : FMath::Clamp(L.Tier,2,4);
                }
            }
        }
        const bool GrowthAudit=FParse::Param(FCommandLine::Get(),TEXT("PigstyGrowthAudit"));
        const TSet<FString> GrowthStages={TEXT("1-4-1"),TEXT("1-5-1"),TEXT("1-5-2"),TEXT("3-2-0"),TEXT("3-3-1"),TEXT("3-4-1"),TEXT("3-5-1"),TEXT("3-3-2"),TEXT("3-4-2"),TEXT("3-5-2"),TEXT("5-1-0"),TEXT("5-2-0"),TEXT("5-3-1"),TEXT("5-3-2"),TEXT("5-4-1"),TEXT("5-5-1")};
        for(const auto& L:AllStages)if(L.Tier>=2 && GrowthStages.Contains(Key(L)))for(FString Profile:{TEXT("normal"),TEXT("dense"),TEXT("holy")}){
            const FLoad Old{L.Kind,L.Tier-1,L.Tier<=3 ? 0 : L.Branch};const int T=L.Tier>=4 ? 2 : 1;
            const TArray<FLoad> Base={{EDefenseKind::CornLauncher,T,0},{EDefenseKind::HayBarricade,T,0}};
            for(int Variant=0;Variant<3;++Variant){auto Loads=Base;if(Variant>0)Loads.Add(Variant==1 ? Old : L);
                const int Seeds=HasRandomness(Loads,Profile) ? 5 : 1;for(int Seed=0;Seed<Seeds;++Seed){Add(TEXT("upgrade"),Loads,Profile==TEXT("dense") ? 12 : 6,8191+7919*Seed,TEXT("encounter"),Profile,TEXT("direct_previous_stage_plus_unspent"));auto& C=Cases.Last();C.Study=Key(L);C.Background=TEXT("upgrade-direct/60");C.Budget=Cost(L);C.Rank=Cost(L)>=700 ? 4 : Cost(L)>=250 ? 3 : 2;C.Variant=Variant==0 ? TEXT("baseline") : Variant==1 ? TEXT("previous_plus_cash") : TEXT("upgraded");}
            }
        }
        if(GrowthAudit)Cases.RemoveAll([&](const FCase& C){
            if(C.Suite==TEXT("core") || C.Suite==TEXT("moving"))return C.Loads.IsEmpty() || !GrowthStages.Contains(Key(C.Loads[0]));
            if(C.Suite==TEXT("support"))return !(C.Mode.StartsWith(TEXT("healing")) && C.Count==6 && (C.Loads.IsEmpty() || (C.Loads[0].Kind==EDefenseKind::Beehive && C.Loads[0].Tier>=3)));
            return false;
        });
        FString StudyFilter;FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditStudy="),StudyFilter);
        FString ProfileFilter;FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditProfile="),ProfileFilter);
        Cases.RemoveAll([&](const FCase& C){return (!StudyFilter.IsEmpty() && C.Study!=StudyFilter) || (Suite!=TEXT("all") && C.Suite!=Suite) || (!ProfileFilter.IsEmpty() && C.Profile!=ProfileFilter);});
        int Limit=0;if(FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditLimit="),Limit) && Limit>0 && Cases.Num()>Limit)Cases.SetNum(Limit);
        int Shards=1,Shard=0;FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditShards="),Shards);FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditShard="),Shard);Shards=FMath::Clamp(Shards,1,3);TMap<FString,int> StageOrder;for(int I=0;I<AllStages.Num();++I)StageOrder.Add(Key(AllStages[I]),I);if(Suite==TEXT("strength") && Shards>1)Cases.RemoveAll([&](const FCase& C){return StageOrder.FindChecked(C.Study)%Shards!=Shard;});TSet<FString> SelectedStudies;for(const auto& C:Cases)SelectedStudies.Add(C.Study);
        LogicalCases=Cases.Num();FString ResumeFile;if(FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditResume="),ResumeFile)){FString Text;TSharedPtr<FJsonObject> Old;if(FFileHelper::LoadFileToString(Text,*ResumeFile) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Old) && Old->GetStringField(TEXT("balance_version"))==Game->Balance->CandidateVersion && FMath::Abs(Old->GetNumberField(TEXT("time_step_seconds"))-1./60)<.0001){TSet<FString> Done;for(auto V:Old->GetArrayField(TEXT("cases"))){auto R=V->AsObject();if(R->GetStringField(TEXT("suite"))!=Suite || !SelectedStudies.Contains(R->GetStringField(TEXT("study"))))continue;if(!R->HasField(TEXT("fixture_revision")) && (R->GetStringField(TEXT("study")).StartsWith(TEXT("0-")) || R->GetStringField(TEXT("profile"))==TEXT("fire") || R->GetStringField(TEXT("profile"))==TEXT("holy") || R->GetStringField(TEXT("profile"))==TEXT("armor")))continue;const FString K=R->GetStringField(TEXT("study"))+TEXT("/")+R->GetStringField(TEXT("background"))+TEXT("/")+R->GetStringField(TEXT("profile"))+TEXT("/")+R->GetStringField(TEXT("variant"))+FString::Printf(TEXT("/%d"),R->GetIntegerField(TEXT("seed")));Done.Add(K);Results.Add(V);}Cases.RemoveAll([&](const FCase& C){return Done.Contains(C.Study+TEXT("/")+C.Background+TEXT("/")+C.Profile+TEXT("/")+C.Variant+FString::Printf(TEXT("/%d"),C.Seed));});}}
        if(Suite==TEXT("strength")){TArray<FCase> Unique;TSet<FString> Seen;for(const auto& C:Cases){const auto K=Signature(C);if(Seen.Contains(K))ReusedCases.FindOrAdd(K).Add(C);else{Seen.Add(K);Unique.Add(C);}}Cases=MoveTemp(Unique);}
        UE_LOG(LogTemp,Display,TEXT("PIGSTY_AUDIT suite=%s cases=%d batch=%d"),*Suite,Cases.Num(),BatchSize);
    }
    APigstyInvader* Person(FTrial& A,int Index,EInvaderKind Kind=EInvaderKind::Farmhand,int Tier=1,bool Tracked=true) {
        auto* E=Game->GetWorld()->SpawnActor<APigstyInvader>();E->SpawnOrder=Index;E->SoulID=Index+1;E->Column=1;E->Configure(Game,Kind,A.Lane,Tier);E->RuntimeSpec.CornDrop=0;E->SetActorTickEnabled(false);
        TArray<USkeletalMeshComponent*> Skeletal;E->GetComponents(Skeletal);for(auto* M:Skeletal)M->SetComponentTickEnabled(false);
        E->Progress=4200-(Compact ? Index/3 : Index)*75;E->SetActorLocation(Game->Routes[A.Lane]->Position(E->Progress)+FVector(0,Compact ? (Index%3-1)*60 : 0,0));E->MoveVelocity=FVector::ZeroVector;
        if(A.C.Mode!=TEXT("encounter")){E->Health->Initialize(A.C.Mode==TEXT("finite") ? 900 : 10000);E->Health->Current=A.C.Mode==TEXT("finite") ? 900 : 5000;}
        E->Shield=0;E->Protector.Reset();Game->Invaders.Add(E);
        if(Tracked){EnemyCases.Add(E,&A);HealthCases.Add(E->Health,&A);}return E;
    }
    APigstyDefense* Tower(FTrial& A,FLoad L,int Slot) {
        const FIntPoint Cell(12+(Slot%3-1),8-Slot/3);const FVector P=A.Center+FVector((Slot==0 ? 0 : Slot%2 ? -1 : 1)*200*((Slot+1)/2),-400,0);
        auto* D=Game->GetWorld()->SpawnActor<APigstyDefense>(P,FRotator::ZeroRotator);D->Configure(Game,L.Kind,Cell);D->SetActorTickEnabled(false);
        Game->State()->TrySpendCorn(D->Spec().Cost);Game->Defenses.Add(D);FString Error;bool Valid=true;
        if(L.Tier>=2)Valid&=D->TryUpgrade(P,Error);if(L.Tier>=3)Valid&=D->Specialize(L.Branch,P,Error);for(int T=4;T<=L.Tier;++T)Valid&=D->Evolve(P,Error);
        if(!Valid){++BuildErrors;UE_LOG(LogTemp,Error,TEXT("PIGSTY_AUDIT build failed %s %s"),*Key(L),*Error);}
        D->SupportRandom.Initialize(A.C.Seed+Slot*997);D->NuclearRandom.Initialize(A.C.Seed+Slot*1999);D->FireClock=.2f;
        A.BuildCost+=D->Investment;A.Towers.Add(D);TowerCases.Add(D,&A);HealthCases.Add(D->Health,&A);return D;
    }
    void BeginBatch() {
        Counting=false;Active.Empty();
        for(int I=0;I<BatchSize && Next<Cases.Num();++I){
            auto A=MakeUnique<FTrial>();A->C=Cases[Next++];A->ObjectiveHP=A->ObjectiveMaximum=Game->Sty->Health->Maximum;A->Start=Game->GetWorld()->GetTimeSeconds();A->Critical.Initialize(A->C.Seed);
            A->Center=FVector(I*12000.f,0,0);A->Lane=Game->Routes.Num();
            auto* Route=Game->GetWorld()->SpawnActor<APigstyRoute>();Route->Configure(A->Lane,200,{{-8+I*60,10},{32+I*60,10}});Game->Routes.Add(Route);
            // Route center at progress 4000, building center at x=100 + arena offset.
            A->Center+=FVector(100,100,0);
            Game->State()->Corn=1000000;
            for(int J=0;J<A->C.Loads.Num();++J){auto* D=Tower(*A,A->C.Loads[J],J);if(!A->Source.IsValid())A->Source=D;}
            if(A->C.Mode==TEXT("encounter")){
                const FVector Seats[]={{-200,-200,0},{0,-200,0},{200,-200,0},{-200,-400,0},{200,-400,0},{0,-600,0}};
                for(int J=2;J<A->Towers.Num();++J)if(A->Towers[J].IsValid())A->Towers[J]->SetActorLocation(A->Center+Seats[FMath::Min(5,J-2)]);
            }
            const bool Healing=A->C.Mode.StartsWith(TEXT("healing"));
            if(Healing || A->C.Mode==TEXT("guard")){
                const int SavedCost=A->BuildCost;const auto SavedTowers=A->Towers;
                for(int J=0;J<A->C.Count;++J){auto* D=Tower(*A,{EDefenseKind::HayBarricade,5,1},8+J);D->SetActorLocation(A->Center+FVector(J==0 ? 0 : J%2 ? -200 : 200,0,0));D->RouteDistance=4000;D->Lane=A->Lane;A->Receivers.Add(D);}
                A->BuildCost=SavedCost;A->Towers=SavedTowers;
            }
            const bool NeedPeople=!Healing && A->C.Mode!=TEXT("economy");
            if(NeedPeople)for(int J=0;J<A->C.Count;++J){
                const auto Kind=A->C.Profile==TEXT("armor") || (A->C.Profile==TEXT("shared") && J==0) ? EInvaderKind::Heavy : A->C.Profile==TEXT("holy") ? EInvaderKind::Priest : A->C.Mode==TEXT("douse") || A->C.Mode==TEXT("guard") ? EInvaderKind::Saboteur : EInvaderKind::Farmhand;
                auto* E=Person(*A,J,Kind,A->C.Profile==TEXT("holy") || A->C.Mode==TEXT("douse") ? 5 : A->C.Mode==TEXT("wall") ? 4 : A->C.Mode==TEXT("guard") ? 4 : 1);
                A->Targets.Add(E);A->RespawnAt.Add(-1);A->Recontact.Add(0);
                if(A->C.Profile==TEXT("shared")){if(J==0){E->Shield=E->MaxShield;E->Protector=E;}else if(J<=3)E->Protector=A->Targets[0];}
                if(A->C.Profile==TEXT("holy")){E->HolyDurability=E->HolyCapacity*E->HolyLayerMax;A->StartingSeals=E->HolyDurability;}
                if(A->C.Mode==TEXT("guard")){E->SetActorLocation(A->Center+FVector(0,550,0));A->Thrower=E;}
                if(A->C.Mode==TEXT("douse"))E->SetActorLocation(A->Center+FVector(0,400,0));
                if(A->C.Mode==TEXT("moving")){E->Progress=1800-(Compact ? J/3 : J)*75;E->SetActorLocation(Route->Position(E->Progress)+FVector(0,Compact ? (J%3-1)*60 : 0,0));}
                if(A->C.Mode==TEXT("wall")){
                    auto* W=A->Source.Get();W->SetActorLocation(A->Center);W->Lane=A->Lane;W->RouteDistance=4000;
                    E->Progress=3850;E->SetActorLocation(A->Center+FVector(-150,J*10-25,0));E->ContactTarget=W;E->ContactGoal=E->GetActorLocation();E->bWallContact=true;E->bMeleeAuthorized=true;E->MeleeWall=W;
                }
            }
            if(A->C.Mode==TEXT("encounter")){
                for(auto E:A->Targets)if(E.IsValid()){Game->Invaders.Remove(E.Get());E->Destroy();}A->Targets.Empty();A->RespawnAt.Empty();A->Recontact.Empty();
                for(auto D:A->Towers)if(D.IsValid() && D->IsBarricade()){D->SetActorLocation(A->Center);D->Lane=A->Lane;D->RouteDistance=4000;A->Receivers.Add(D);}
                for(int J=0;J<A->C.Count;++J){EInvaderKind K=EInvaderKind::Farmhand;
                    if(A->C.Profile==TEXT("fast"))K=EInvaderKind::Runner;
                    if(A->C.Profile==TEXT("armor"))K=J==0 ? EInvaderKind::Heavy : J==1 ? EInvaderKind::Captain : EInvaderKind::Farmhand;
                    if(A->C.Profile==TEXT("holy"))K=J==0 ? EInvaderKind::Priest : J==1 ? EInvaderKind::Heavy : EInvaderKind::Farmhand;
                    if(A->C.Profile==TEXT("fire"))K=J<3 ? EInvaderKind::Saboteur : EInvaderKind::Heavy;
                    auto* E=Person(*A,J,K,A->C.Rank);E->Progress=1600-J*80;E->SetActorLocation(Route->Position(E->Progress));if(K==EInvaderKind::Heavy){E->Shield=E->MaxShield;E->Protector=E;}A->Targets.Add(E);A->InitialHP.Add(E->Health->Maximum);A->Recontact.Add(0);A->AttackClocks.Add(.5f+J*.1f);
                    if(K==EInvaderKind::Priest){A->Healer=E;if(E->Tier>=3)E->HolyDurability=E->HolyCapacity*E->HolyLayerMax;}
                }
            }
            if(A->C.Mode==TEXT("antiheal")){
                auto* P=Person(*A,999,EInvaderKind::Priest,1,false);Game->Invaders.Remove(P);P->SetActorLocation(A->Center);A->Healer=P;
            }
            if(A->C.Mode==TEXT("guard"))if(auto* S=A->Source.Get())S->Health->Current=S->Health->Maximum*.5f;
            if(A->C.Mode==TEXT("encounter"))for(auto D:A->Towers)A->InitialAssetCosts.Add(D.IsValid() ? D->Investment : 0);
            Active.Add(MoveTemp(A));
        }
        Game->State()->SetPhase(EPigstyPhase::WaveActive);Counting=true;
    }
    double Age(const FTrial& A)const{return Game->GetWorld()->GetTimeSeconds()-A.Start;}
    void Sample(FTrial& A,double Now) {
        auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("t"),Now);R->SetNumberField(TEXT("life_damage"),A.Life);R->SetNumberField(TEXT("shield_damage"),A.Shield);R->SetNumberField(TEXT("healed"),A.DefenseHealed);R->SetNumberField(TEXT("enemy_healed"),A.EnemyHealed);R->SetNumberField(TEXT("rage_seconds"),A.RageTime);
        if(A.Source.IsValid()){R->SetNumberField(TEXT("source_health"),A.Source->Health->Current);R->SetNumberField(TEXT("beam_layer"),A.Source->IsBeam() ? A.Source->BeamLayer() : 0);}
        if(!A.Targets.IsEmpty() && A.Targets[0].IsValid())R->SetNumberField(TEXT("holy_remaining"),A.Targets[0]->HolyDurability);
        A.Samples.Add(MakeShared<FJsonValueObject>(R));
    }
    void End(FTrial& A,double Now) {
        A.Done=true;auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("fixture_revision"),7);R->SetStringField(TEXT("suite"),A.C.Suite);R->SetStringField(TEXT("mode"),A.C.Mode);R->SetStringField(TEXT("profile"),A.C.Profile);R->SetStringField(TEXT("label"),A.C.Label);
        R->SetNumberField(TEXT("seed"),A.C.Seed);R->SetNumberField(TEXT("targets"),A.C.Count);R->SetNumberField(TEXT("duration"),FMath::Min(double(A.C.Duration),Now));R->SetNumberField(TEXT("total_cost"),A.BuildCost);R->SetBoolField(TEXT("rage_disabled_experiment"),A.C.NoRage);
        FRows Loads;for(auto L:A.C.Loads){auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("key"),Key(L));O->SetNumberField(TEXT("cost"),Cost(L));Loads.Add(MakeShared<FJsonValueObject>(O));}R->SetArrayField(TEXT("loadout"),Loads);
        const TPair<const TCHAR*,double> Values[]={{TEXT("life_damage"),A.Life},{TEXT("shield_damage"),A.Shield},{TEXT("raw_damage"),A.Raw},{TEXT("periodic_damage"),A.Periodic},{TEXT("dps10"),A.Life10/10},{TEXT("dps60"),A.Life/FMath::Max(.01,FMath::Min(double(A.C.Duration),Now))},{TEXT("shield_dps10"),A.Shield10/10},{TEXT("defense_damage_taken"),A.DefenseLost},{TEXT("guard_durability_spent"),A.GuardSpent},{TEXT("healing_requested"),A.HealRequested},{TEXT("healing_actual"),A.DefenseHealed},{TEXT("healing_main"),A.MainHealed},{TEXT("healing_nearby"),A.NearbyHealed},{TEXT("guard_healed"),A.GuardHealed},{TEXT("enemy_healed"),A.EnemyHealed},{TEXT("rage_uptime"),A.RageTime/FMath::Max(.01,Now)},{TEXT("target_in_range_seconds"),A.InRangeTime},{TEXT("first_hit"),A.FirstHit},{TEXT("last_hit"),A.LastHit},{TEXT("shield_break"),A.ShieldBreak},{TEXT("seal_break"),A.SealBreak},{TEXT("hold_seconds"),A.HoldTime},{TEXT("hits"),double(A.Hits)},{TEXT("seals_removed"),double(A.SealsRemoved)},{TEXT("finish_count"),double(A.FinishCount)},{TEXT("critical_count"),double(A.CritCount)},{TEXT("kills"),double(A.KillCount)}};
        for(const auto& V:Values)R->SetNumberField(V.Key,V.Value);
        if(A.C.Mode==TEXT("economy")){R->SetNumberField(TEXT("production_actual"),A.Harvested);R->SetNumberField(TEXT("production_cycles"),FMath::FloorToInt(Now/A.Source->Stats().ProductionInterval+1.e-4));R->SetNumberField(TEXT("production_expected"),FMath::FloorToInt(Now/A.Source->Stats().ProductionInterval+1.e-4)*A.Source->Production());}
        R->SetNumberField(TEXT("incoming_hits"),A.IncomingHits);R->SetNumberField(TEXT("guard_rolls"),A.GuardRolls);R->SetNumberField(TEXT("guard_blocks"),A.GuardBlocks);
        if(A.Source.IsValid()){R->SetNumberField(TEXT("guard_rolls"),A.Source->GuardRollCount);R->SetNumberField(TEXT("guard_blocks"),A.Source->GuardBlockCount);R->SetNumberField(TEXT("source_health"),A.Source->Health->Current);R->SetNumberField(TEXT("source_max_health"),A.Source->Health->Maximum);}
        if(A.C.Mode==TEXT("encounter")){
            double Neutralized=0,Threat=0,Preserved=0,Assets=0;for(int J=0;J<A.Targets.Num();++J){const auto E=A.Targets[J];const double Weight=A.InitialHP[J];Threat+=Weight;Neutralized+=Weight*(E.IsValid() ? 1-FMath::Clamp(E->Health->Current/A.InitialHP[J],0.f,1.f) : 1);}
            for(int J=0;J<FMath::Min(2,A.InitialAssetCosts.Num());++J){Assets+=A.InitialAssetCosts[J];const auto D=A.Towers[J];if(D.IsValid())Preserved+=A.InitialAssetCosts[J]*FMath::Clamp(D->Health->Current/D->Health->Maximum,0.f,1.f);}
            R->SetNumberField(TEXT("enemy_tier"),A.C.Rank);R->SetNumberField(TEXT("background_tier"),A.C.Loads[0].Tier);R->SetStringField(TEXT("study"),A.C.Study);R->SetStringField(TEXT("background"),A.C.Background);R->SetStringField(TEXT("variant"),A.C.Variant);R->SetNumberField(TEXT("candidate_budget"),A.C.Budget);R->SetNumberField(TEXT("requested_duration"),A.C.Duration);R->SetNumberField(TEXT("horizon_weight"),A.C.HorizonWeight);R->SetNumberField(TEXT("background_weight"),A.C.BackgroundWeight);R->SetNumberField(TEXT("neutralized"),Threat>0 ? Neutralized/Threat : 0);R->SetNumberField(TEXT("background_asset_retention"),Assets>0 ? Preserved/Assets : 0);R->SetNumberField(TEXT("objective_health"),A.ObjectiveHP);R->SetNumberField(TEXT("objective_retention"),A.ObjectiveHP/A.ObjectiveMaximum);R->SetNumberField(TEXT("asset_retention"),.6*A.ObjectiveHP/A.ObjectiveMaximum+.4*(Assets>0 ? Preserved/Assets : 0));R->SetNumberField(TEXT("corn_generated"),A.Harvested);R->SetNumberField(TEXT("corn_collected"),A.Collected);R->SetNumberField(TEXT("corn_reinvested"),A.Reinvested);R->SetNumberField(TEXT("unspent"),FMath::Max(0.f,A.C.Budget-(A.BuildCost-Cost(A.C.Loads[0])-Cost(A.C.Loads[1]))));double Resale=0;for(int J=2;J<A.Towers.Num();++J)if(A.Towers[J].IsValid() && A.Towers[J]->Health->IsAlive())Resale+=FMath::FloorToInt(A.Towers[J]->Investment*.6f);const double Cash=FMath::Max(0.,double(A.C.Budget-(A.BuildCost-Cost(A.C.Loads[0])-Cost(A.C.Loads[1]))+A.Collected-A.Reinvested));R->SetNumberField(TEXT("cash_available"),Cash);R->SetNumberField(TEXT("candidate_resale_value"),Resale);
        }
        R->SetArrayField(TEXT("samples"),A.Samples);Results.Add(MakeShared<FJsonValueObject>(R));if(const auto* Reused=ReusedCases.Find(Signature(A.C)))for(const auto& C:*Reused){auto Copy=MakeShared<FJsonObject>(*R);Copy->SetStringField(TEXT("study"),C.Study);Copy->SetNumberField(TEXT("seed"),C.Seed);Copy->SetBoolField(TEXT("reused_identical_fixture"),true);Results.Add(MakeShared<FJsonValueObject>(Copy));}++Finished;
        UE_LOG(LogTemp,Display,TEXT("PIGSTY_AUDIT_CASE %d/%d %s %s N%d seed%d DPS10=%.2f DPS60=%.2f"),Finished,Cases.Num(),*A.C.Suite,*A.C.Label,A.C.Count,A.C.Seed,A.Life10/10,A.Life/FMath::Max(.01,Now));
    }
    void Step(FTrial& A,float Delta) {
        if(A.Done)return;const double Now=Age(A);
        if(Now>=A.C.Duration-.0001){Sample(A,Now);End(A,Now);return;}
        // Artificial missing life is only for explicitly labelled throughput fixtures.
        for(auto W:A.Targets)if(auto* E=W.Get()){
            if(E->IsAlive()){
                if(A.C.Mode==TEXT("encounter")){E->HealPose=FMath::Max(0.f,E->HealPose-Delta);if(E->Kind==EInvaderKind::Heavy && E->ShieldCooldown>0){E->ShieldCooldown=FMath::Max(0.f,E->ShieldCooldown-Delta);if(E->ShieldCooldown<=0)E->Shield=E->MaxShield;}}
                if(A.C.Mode!=TEXT("finite") && A.C.Mode!=TEXT("encounter"))E->Health->Current=5000;
                E->AdvanceStatuses(Delta);
                if(A.C.Mode==TEXT("encounter"))E->UpdateElite(Delta);
                if(A.C.Mode==TEXT("moving")){
                    bool Mud=false;for(auto D:A.Towers)if(D.IsValid() && D->Kind==EDefenseKind::MudSprinkler)Mud=true;
                    if(Mud)for(auto D:A.Towers)if(D.IsValid() && D->Kind==EDefenseKind::MudSprinkler && FVector::DistSquared2D(D->GetActorLocation(),E->GetActorLocation())<=FMath::Square(D->Range()))E->ApplySlow(D->Stats().Slow,.35f,D.Get());
                    const float Speed=108*E->SlowMultiplier;E->Progress+=Speed*Delta;E->MoveVelocity=FVector(Speed,0,0);E->SetActorLocation(Game->Routes[A.Lane]->Position(E->Progress)+FVector(0,Compact ? (E->SpawnOrder%3-1)*60 : 0,0));
                }
            }
        }
        if(A.C.Mode==TEXT("encounter")){
            const bool V2=A.C.Background.Contains(TEXT("/"));const bool Calm=V2 && A.C.Profile==TEXT("economy") && Now<90;
            if(V2){if(A.C.Profile==TEXT("economy") && A.NextPacket==30)A.NextPacket=120;
                if(Now>=A.NextPacket){A.NextPacket+=30;for(int N=0;N<A.C.Count;++N){const int J=A.Targets.Num();EInvaderKind K=A.C.Profile==TEXT("fast") ? EInvaderKind::Runner : A.C.Profile==TEXT("fire") ? N%3==0 ? EInvaderKind::Saboteur : EInvaderKind::Heavy : A.C.Profile==TEXT("holy") && N%4==0 ? EInvaderKind::Priest : A.C.Profile==TEXT("armor") && N%3==0 ? EInvaderKind::Heavy : EInvaderKind::Farmhand;
                    auto* E=Person(A,J,K,A.C.Rank);E->Progress=1600-N*80;E->SetActorLocation(Game->Routes[A.Lane]->Position(E->Progress));if(K==EInvaderKind::Heavy){E->Shield=E->MaxShield;E->Protector=E;}A.Targets.Add(E);A.InitialHP.Add(E->Health->Maximum);A.Recontact.Add(0);A.AttackClocks.Add(.5f+N*.1f);}}
            }
            APigstyDefense* Wall=nullptr;for(auto D:A.Receivers)if(D.IsValid() && D->Health->IsAlive())Wall=D.Get();
            int MeleeSlots=0;for(int J=0;J<A.Targets.Num();++J)if(auto* E=A.Targets[J].Get())if(E->IsAlive()){
                if(E->KnockbackRemaining>0){E->Progress=FMath::Max(0.f,E->Progress-E->KnockbackDistance);A.Recontact[J]=E->KnockbackRemaining;E->KnockbackDistance=E->KnockbackRemaining=0;}A.Recontact[J]=FMath::Max(0.f,A.Recontact[J]-Delta);
                const bool Ranged=E->Kind==EInvaderKind::Saboteur;APigstyDefense* Victim=E->TauntTarget() ? E->TauntTarget() : Wall;
                if(Ranged && !E->TauntTarget()){float Best=MAX_flt;Victim=nullptr;for(auto D:A.Towers)if(D.IsValid() && D->Health->IsAlive()){const float P=D->Kind==EDefenseKind::CornPatch ? 0 : D->IsBarricade() ? 2 : 1;const float S=P*1.e6f+FVector::DistSquared2D(E->GetActorLocation(),D->GetActorLocation())+(D->BurnRemaining>.75f ? 450000 : 0);if(S<Best){Best=S;Victim=D.Get();}}}
                const float Range=Ranged ? E->Spec().FireRange : 155;float Stop=4700;if(Victim){const float At=Game->Routes[A.Lane]->NearestProgress(Victim->GetActorLocation());const float Side=FVector::Dist2D(Victim->GetActorLocation(),Game->Routes[A.Lane]->Position(At));Stop=At-(Ranged ? FMath::Sqrt(FMath::Max(0.f,Range*Range-Side*Side))-5 : 150);}
                if(Ranged){if(A.FireVictims.Num()<=J)A.FireVictims.SetNum(J+1);if(A.FireVictims[J].Get()!=Victim){A.FireVictims[J]=Victim;A.AttackClocks[J]=FMath::Max(A.AttackClocks[J],E->Spec().FireWindup);}}
                const bool Contact=E->Progress>=Stop;
                if(!Calm && !Contact && E->RootRemaining<=0 && !E->HoldsPosition() && A.Recontact[J]<=0){E->Progress=FMath::Min(Stop,E->Progress+E->Spec().Speed*E->SlowMultiplier*E->SpeedMultiplier*Delta);E->MoveVelocity=FVector(E->Spec().Speed*E->SlowMultiplier,0,0);E->SetActorLocation(Game->Routes[A.Lane]->Position(E->Progress));}
                if(Calm)continue;
                if(Contact && Victim){E->ContactTarget=Victim;E->bWallContact=Victim->IsBarricade();E->bMeleeAuthorized=!Victim->IsBarricade() || Ranged || E->IsBoss() || MeleeSlots<6;E->MeleeWall=Victim;if(Victim->IsBarricade() && !Ranged && !E->IsBoss())++MeleeSlots;if(!E->bMeleeAuthorized)continue;A.AttackClocks[J]-=Delta;
                    if(A.AttackClocks[J]<=0 && (!Ranged || E->FireExtinguished<=4)){A.AttackClocks[J]+=Ranged ? E->Spec().FireInterval : E->Spec().AttackInterval/E->FatigueRate()/(E->RallyRemaining>0 ? E->RallyRate : 1.f);if(Ranged){auto* Can=Game->GetWorld()->SpawnActor<APigstyFireCan>(E->GetActorLocation()+FVector(0,0,100),FRotator::ZeroRotator);Can->Configure(Game,Victim,E->Spec().FireDamage*E->DamageMultiplier,E->Spec().BurnDPS,E->Spec().BurnDuration,E);}else Victim->ReceiveMeleeHit(E,E->Spec().AttackDamage*E->DamageMultiplier,true);}
                }else {E->bWallContact=false;if(Contact && !Victim){A.AttackClocks[J]-=Delta;if(A.AttackClocks[J]<=0 && (!Ranged || E->FireExtinguished<=4)){A.AttackClocks[J]+=Ranged ? E->Spec().FireInterval : E->Spec().AttackInterval/E->FatigueRate();A.ObjectiveHP=FMath::Max(0.f,A.ObjectiveHP-(Ranged ? E->Spec().FireDamage : E->Spec().AttackDamage)*E->DamageMultiplier);}}}
            }
            for(auto P:A.Targets)if(P.IsValid() && P->IsAlive() && P->Kind==EInvaderKind::Priest){P->HealClock-=Delta;if(P->HealClock<=0 && P->WeakRemaining<=0 && P->ReviveWindup<=0 && P->BossWindup<=0 && P->EscortCallWindup<=0){P->HealClock=P->HealingInterval();if(Game->HealAllies(P.Get())>0)P->HealPose=FMath::Min(PigstyRules::PriestHealCast,P->HealingInterval()-.15f);}}
            if(A.ObjectiveHP<=0){Sample(A,Now);End(A,Now);return;}
            bool Economic=false;for(const auto& L:A.C.Loads)Economic|=L.Kind==EDefenseKind::CornPatch;
            if((V2 || A.C.Profile==TEXT("economy")) && Economic && A.Collected-A.Reinvested>=60 && A.Towers.Num()<12){const int SavedCost=A.BuildCost;auto* Reinvested=Tower(A,{EDefenseKind::CornLauncher,1,0},A.Towers.Num());Reinvested->SetActorLocation(A.Center+FVector((A.Towers.Num()%3-1)*200,-400,0));A.InitialAssetCosts.Add(60);A.BuildCost=SavedCost;A.Reinvested+=60;}
        }
        if(A.C.Mode==TEXT("finite"))for(int I=0;I<A.Targets.Num();++I){if(A.Targets[I].IsValid() && A.Targets[I]->IsAlive())continue;if(A.RespawnAt[I]<0){A.RespawnAt[I]=Now+.5;A.KillCount++;}if(Now>=A.RespawnAt[I]){A.Targets[I]=Person(A,I);A.RespawnAt[I]=-1;}}
        if(A.C.Mode.StartsWith(TEXT("healing")))for(int I=0;I<A.Receivers.Num();++I)if(auto* D=A.Receivers[I].Get())if(D->Health->IsAlive()){
            if(A.C.Mode==TEXT("healing_ceiling"))D->Health->Current=D->Health->Maximum*(I==0 ? .2f : .25f);
            else D->Health->ApplyDamage(5*Delta);
            // Isolate the external heal/regen; wall self-repair has its own fixture.
            D->UpdateHiveRegen(Delta);
        }
        if(A.C.Mode==TEXT("guard"))for(auto W:A.Receivers)if(W.IsValid() && W->Health->IsAlive())W->Tick(Delta);
        if(A.C.Mode==TEXT("antiheal")){A.HealClock-=Delta;if(A.HealClock<=0){A.HealClock+=Game->Balance->PriestInterval;Game->HealAllies(A.Healer.Get());}}
        for(auto W:A.Towers)if(auto* D=W.Get())if(D->Health->IsAlive()){
            if(A.C.NoRage)D->RageRemaining=0;
            if(D->RageRemaining>0)A.RageTime+=Delta/A.Towers.Num();
            D->Tick(Delta);
        }
        if(Now>=A.NextCollection){A.NextCollection+=8;for(auto P:A.FarmPiles)if(P.IsValid() && !P->IsCollected()){const int Value=P->Value;P->Collect();A.Collected+=Value;}}A.FarmPiles.RemoveAll([](const TWeakObjectPtr<APigstyCorn>& P){return !P.IsValid();});
        if(!A.Towers.IsEmpty() && A.Towers[0].IsValid())for(auto W:A.Targets)if(W.IsValid() && W->IsAlive() && FVector::DistSquared2D(W->GetActorLocation(),A.Towers[0]->GetActorLocation())<=FMath::Square(A.Towers[0]->Range())){A.InRangeTime+=Delta;break;}
        if(A.C.Mode==TEXT("wall")){
            auto* W=A.Source.Get();if(!W || !W->Health->IsAlive()){A.HoldTime=Now;Sample(A,Now);End(A,Now);return;}
            // Native repel releases melee authorization. With crowd AI disabled,
            // re-contact after its .3s knockback plus travel at the unit's own speed.
            for(int I=0;I<A.Targets.Num();++I)if(auto* E=A.Targets[I].Get()){
                if(E->KnockbackRemaining>0){A.Recontact[I]=E->KnockbackRemaining+E->KnockbackDistance/FMath::Max(1.f,E->Spec().Speed);E->KnockbackRemaining=E->KnockbackDistance=0;}
                A.Recontact[I]=FMath::Max(0.f,A.Recontact[I]-Delta);
                if(A.Recontact[I]<=0){E->bMeleeAuthorized=true;E->MeleeWall=W;E->bWallContact=true;}
            }
            A.AttackClock-=Delta;if(A.AttackClock<=0){
                for(auto E:A.Targets)if(E.IsValid())W->ReceiveMeleeHit(E.Get(),E->Spec().AttackDamage*E->DamageMultiplier,true);
                A.AttackClock+=A.Targets[0]->Spec().AttackInterval/A.Targets[0]->FatigueRate();
            }
        }
        if(A.C.Mode==TEXT("guard")){
            A.ThrowClock-=Delta;if(A.ThrowClock<=0){A.ThrowClock+=1;if(!A.Receivers.IsEmpty() && A.Receivers[0].IsValid() && A.Receivers[0]->Health->IsAlive()){
                auto* Can=Game->GetWorld()->SpawnActor<APigstyFireCan>(A.Thrower->GetActorLocation()+FVector(0,0,100),FRotator::ZeroRotator);
                Can->Configure(Game,A.Receivers[0].Get(),44.2f,12.75f,4,A.Thrower.Get());
            }}
        }
        if(A.C.Mode==TEXT("douse") && !A.Targets.IsEmpty() && A.Targets[0].IsValid() && A.Targets[0]->FireExtinguished>0 && A.ShieldBreak<0)A.ShieldBreak=Now;
        if(A.C.Profile==TEXT("shared") && !A.Targets.IsEmpty() && A.Targets[0].IsValid() && A.Targets[0]->Shield<=0 && A.ShieldBreak<0)A.ShieldBreak=Now;
        if(A.C.Mode!=TEXT("encounter") && A.C.Profile==TEXT("holy") && !A.Targets.IsEmpty() && A.Targets[0].IsValid()){
            A.SealsRemoved=A.StartingSeals-A.Targets[0]->HolyDurability;
            if(A.Targets[0]->HolyDurability<=0){A.SealBreak=Now;Sample(A,Now);End(A,Now);return;}
        }
        if(Now>=A.NextSample){Sample(A,Now);A.NextSample+=A.C.Mode==TEXT("encounter") ? 5 : 1;}
    }
    void ClearBatch() {
        Counting=false;
        for(TActorIterator<AActor> I(Game->GetWorld());I;++I)if(Cast<APigstyDefense>(*I) || Cast<APigstyInvader>(*I) || Cast<APigstyProjectile>(*I) || Cast<APigstyBee>(*I) || Cast<APigstyWarhead>(*I) || Cast<APigstyStone>(*I) || Cast<APigstyFireCan>(*I) || Cast<APigstyHealingBottle>(*I) || Cast<APigstyCorn>(*I) || Cast<APigstyEffects>(*I))I->Destroy();
        Game->Defenses.Empty();Game->Invaders.Empty();Game->Pickups.Empty();Game->Effects=nullptr;Game->Fallen.Empty();Game->ResurrectedSouls.Empty();
        while(Game->Routes.Num()>BaseRoutes){Game->Routes.Last()->Destroy();Game->Routes.Pop();}
        EnemyCases.Empty();HealthCases.Empty();TowerCases.Empty();Active.Empty();
        if(GEngine)GEngine->ForceGarbageCollection(true);
    }
    bool Tick(float Delta) {
        if(Active.IsEmpty() && Next<Cases.Num())BeginBatch();
        if(Suite==TEXT("strength") || Suite==TEXT("upgrade")){EncounterAuraClock-=Delta;if(EncounterAuraClock<=0){EncounterAuraClock=.2f;auto AllUnits=MoveTemp(Game->Invaders);auto AllTowers=MoveTemp(Game->Defenses);for(const auto& Trial:Active)if(!Trial->Done){Game->Invaders.Empty();Game->Defenses.Empty();for(auto E:Trial->Targets)if(E.IsValid())Game->Invaders.Add(E.Get());for(auto D:Trial->Towers)if(D.IsValid())Game->Defenses.Add(D.Get());Game->UpdateAuras();}Game->Invaders=MoveTemp(AllUnits);Game->Defenses=MoveTemp(AllTowers);}}
        bool All=true;if(Suite==TEXT("strength") || Suite==TEXT("upgrade")){
            // Physically separated arenas cannot interact. Restrict each native
            // tower scan to its own arena instead of repeatedly scanning 20 others.
            TArray<TObjectPtr<APigstyInvader>> Units;TArray<TObjectPtr<APigstyDefense>> Towers;
            for(auto& A:Active){Game->Invaders.Empty();Game->Defenses.Empty();for(auto E:A->Targets)if(E.IsValid() && E->IsAlive())Game->Invaders.Add(E.Get());for(auto D:A->Towers)if(D.IsValid() && D->Health->IsAlive())Game->Defenses.Add(D.Get());Step(*A,Delta);Units.Append(Game->Invaders);Towers.Append(Game->Defenses);All&=A->Done;}
            Game->Invaders=MoveTemp(Units);Game->Defenses=MoveTemp(Towers);
        }else for(auto& A:Active){Step(*A,Delta);All&=A->Done;}
        if(All){if(Next>=Cases.Num() || Finished%200<BatchSize)Save();ClearBatch();if(Next>=Cases.Num())return true;}
        return Cases.IsEmpty();
    }
    void Save() {
        auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("schema"),TEXT("pigsty.balance-audit.v1"));R->SetStringField(TEXT("protocol"),FParse::Param(FCommandLine::Get(),TEXT("PigstyStrengthV2")) ? TEXT("strength-v7-real-receivers-collected-ledger-60-240") : Compact ? TEXT("compact75-moving108-cold60-strength-v4") : TEXT("queue75-moving108-cold60-strength-v4"));R->SetNumberField(TEXT("time_step_seconds"),FApp::GetDeltaTime());R->SetStringField(TEXT("suite"),Suite);R->SetStringField(TEXT("balance_version"),Game->Balance->CandidateVersion.IsEmpty() ? TEXT("production") : Game->Balance->CandidateVersion);R->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());
        R->SetStringField(TEXT("collection_policy"),TEXT("Plot piles collected every 8 game seconds; collector immediately collects its own production. Kill drops are disabled in all controlled fixtures. Only collected corn enters reinvestment and cash."));R->SetStringField(TEXT("scope"),TEXT("Isolated native controlled fixtures, not a campaign playthrough. Static targets stay wounded with normalized 10000 max / 5000 current life; finite fixtures use 900 life and .5s replacement. Separate arenas are 120m apart. Real attack/projectile/status/heal functions run; enemy AI is disabled."));
        R->SetBoolField(TEXT("complete"),Finished==Cases.Num());R->SetNumberField(TEXT("expected_cases"),LogicalCases);R->SetNumberField(TEXT("unique_fixture_count"),Cases.Num());R->SetBoolField(TEXT("visual_support_delivery_timing"),true);R->SetNumberField(TEXT("fixed_queue_spacing_cm"),75);R->SetNumberField(TEXT("moving_speed_cm_s"),108);int RequestedSeeds=5;FParse::Value(FCommandLine::Get(),TEXT("PigstyAuditSeeds="),RequestedSeeds);R->SetNumberField(TEXT("random_seeds"),RequestedSeeds);R->SetNumberField(TEXT("build_errors"),BuildErrors);FRows DensityJSON;for(int N:Densities)DensityJSON.Add(MakeShared<FJsonValueNumber>(N));R->SetArrayField(TEXT("densities"),DensityJSON);R->SetStringField(TEXT("layout"),Compact ? TEXT("compact") : TEXT("queue"));R->SetArrayField(TEXT("inventory"),Inventory);R->SetArrayField(TEXT("cases"),Results);
        FString Text;auto W=TJsonWriterFactory<>::Create(&Text);FJsonSerializer::Serialize(R,W);FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyReport="),Path);Path=FPaths::ChangeExtension(Path,TEXT("audit.json"));IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);FFileHelper::SaveStringToFile(Text,*Path);
    }
};

namespace {TUniquePtr<FPigstyBalanceAudit> Audit;}
bool PigstyAudit::Enabled(){return Audit && Audit->Counting;}
bool PigstyAudit::VisualSupportTiming(){return Enabled();}
void PigstyAudit::Damage(APigstyInvader* Target,float Requested,float Shield,float Life,EPigstyDamage Type,bool Periodic) {
    if(!Enabled())return;auto* Found=Audit->EnemyCases.Find(Target);if(!Found)return;auto& A=**Found;if(A.Done)return;const double T=Audit->Age(A);if(T>A.C.Duration)return;
    A.Raw+=Requested;A.Shield+=Shield;A.Life+=Life;A.Hits+=!Periodic;if(Periodic)A.Periodic+=Life;
    if(T<=10){A.Life10+=Life;A.Shield10+=Shield;}if(Life+Shield>0){if(A.FirstHit<0)A.FirstHit=T;A.LastHit=T;}
}
void PigstyAudit::Healing(UPigstyHealth* Target,float Requested,float Restored) {
    if(!Enabled())return;auto* Found=Audit->HealthCases.Find(Target);if(!Found)return;auto& A=**Found;if(A.Done || Audit->Age(A)>A.C.Duration)return;
    if(Cast<APigstyInvader>(Target->GetOwner())){A.EnemyHealed+=Restored;return;}
    A.HealRequested+=Requested;A.DefenseHealed+=Restored;
    if(auto* D=Cast<APigstyDefense>(Target->GetOwner())){if(D->Kind==EDefenseKind::Scarecrow)A.GuardHealed+=Restored;if(!A.Receivers.IsEmpty() && A.Receivers[0].Get()==D)A.MainHealed+=Restored;else if(A.Receivers.Contains(D))A.NearbyHealed+=Restored;}
}
void PigstyAudit::DefenseDamage(UPigstyHealth* Target,float Lost) {
    if(!Enabled() || !Cast<APigstyDefense>(Target->GetOwner()))return;auto* Found=Audit->HealthCases.Find(Target);if(!Found)return;auto& A=**Found;if(A.Done || Audit->Age(A)>A.C.Duration)return;A.DefenseLost+=Lost;
    if(A.C.Mode==TEXT("wall") && Lost>0)++A.IncomingHits;
    if(auto* D=Cast<APigstyDefense>(Target->GetOwner()))if(D->Kind==EDefenseKind::Scarecrow){A.GuardSpent+=Lost;A.GuardRolls=D->GuardRollCount;A.GuardBlocks=D->GuardBlockCount;}
}
bool PigstyAudit::QueenCritical(APigstyDefense* Source) {
    if(!Enabled())return FMath::FRand()<.25f;auto* Found=Audit->TowerCases.Find(Source);if(!Found)return FMath::FRand()<.25f;auto& A=**Found;const bool Crit=A.Critical.FRand()<.25f;++A.FinishCount;A.CritCount+=Crit;return Crit;
}
void PigstyAudit::Harvest(APigstyDefense* Source,int Amount){if(!Enabled())return;auto* Found=Audit->TowerCases.Find(Source);if(Found && !(*Found)->Done && Audit->Age(**Found)<=(*Found)->C.Duration){auto& A=**Found;A.Harvested+=Amount;if(Source->Stats().CollectionRange>0)A.Collected+=Amount;else if(Source->HarvestPile.IsValid())A.FarmPiles.AddUnique(Source->HarvestPile);}}
void APigstyGameMode::RunBalanceAudit(float Delta) {
    if(SmokeAge<.3f || (!Audit && !Pig))return;
    if(!Audit){Audit=MakeUnique<FPigstyBalanceAudit>();Audit->Configure(this);}
    if(Audit->Tick(Delta)){
        Audit->Save();SmokeAssert(Audit->BuildErrors==0,TEXT("all audit towers use normal prices and upgrade interfaces"));
        SmokeAssert(Audit->Finished==Audit->Cases.Num() && Audit->Finished>0,TEXT("every selected audit case completed"));
        SmokeAssert(Audit->Inventory.Num()==(Balance->CandidateVersion.IsEmpty() ? 45 : 46),TEXT("the native inventory covers every valid defense stage"));
        bool WallOK=true;for(const auto& V:Audit->Results){auto R=V->AsObject();if(R->GetStringField(TEXT("mode"))==TEXT("wall")){const auto& L=R->GetArrayField(TEXT("loadout"));const FString K=L[0]->AsObject()->GetStringField(TEXT("key"));if(K==TEXT("2-4-1") || K==TEXT("2-5-1"))WallOK&=R->GetNumberField(TEXT("incoming_hits"))>6;}}
        SmokeAssert(WallOK,TEXT("high-tier fortified wall attackers resume contact after the native repel"));
        bool DurationOK=true;for(const auto& V:Audit->Results){const auto R=V->AsObject();const double T=R->GetNumberField(TEXT("duration"));DurationOK&=T>0;if(R->GetStringField(TEXT("mode"))==TEXT("encounter"))DurationOK&=T+.02>=(R->HasField(TEXT("requested_duration")) ? R->GetNumberField(TEXT("requested_duration")) : R->GetStringField(TEXT("profile"))==TEXT("economy") ? 240 : 60) || R->GetNumberField(TEXT("objective_health"))<=0;}
        SmokeAssert(DurationOK,TEXT("encounters run to their time limit or objective defeat, never a mechanic-fixture early exit"));
        Audit.Reset();FinishSmoke();
    }
}

#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

namespace {
float Threat(const UPigstyBalance& B,const FPigstyWave& W){float Result=0;for(const auto& E:W.Spawns){const auto S=PigstyRules::Ranked(B.Invader(E.Kind),E.Tier);Result+=S.MaxHealth+12*S.AttackDamage/S.AttackInterval+(E.Kind==EInvaderKind::Heavy ? B.GuardShield*PigstyRules::ShieldFactor(E.Tier) : 0);}return Result;}
}
bool APigstyGameMode::RunPressureChecks()
{
    const bool Rules=SmokeScenario==TEXT("pressure-rules"),Flow=SmokeScenario==TEXT("pressure-flow"),Preview=SmokeScenario==TEXT("pressure-preview");if(!Rules && !Flow && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    auto MarkContacts=[&](float Time){for(APigstyInvader* E:Invaders)if(E && SmokeBoneMotion.IsValidIndex(E->Lane) && SmokeBoneMotion[E->Lane]<0 && (E->Lane!=0 || E->Kind==EInvaderKind::Heavy) && E->Progress>=Routes[E->Lane]->Length()-2300)SmokeBoneMotion[E->Lane]=Time;};
    if(SmokeStep==0){++SmokeStep;
        if(Rules){
            FString Error;SmokeAssert(Balance->Validate(Error),TEXT("the serialized campaign passes production validation: ")+Error);
            bool Counts=true,Timing=true,Gates=true,EarlyRanks=true,Escorts=true,Overlap=true;int Total=0;const int Expected[]={5,5,6,6,6,7,7,7,8,8};
            for(int L=0;L<10;++L){const auto& Stage=Balance->Levels[L];Counts&=Stage.Waves.Num()==Expected[L];for(int W=0;W<Stage.Waves.Num();++W){const auto& Wave=Stage.Waves[W];++Total;Counts&=Wave.Total()==Wave.Spawns.Num() && !Wave.Formations.IsEmpty();float Previous=-1;TSet<int> Seen;
                for(const auto& E:Wave.Spawns){Timing&=FMath::IsFinite(E.AtTime) && E.AtTime>=.49f && E.AtTime>=Previous && E.AtTime<140 && E.Delay>0;Previous=E.AtTime;Seen.Add(E.Lane);Counts&=Wave.Formations.IsValidIndex(E.Squad);if(L<3)EarlyRanks&=E.Tier==1;Gates&=E.Lane<2 || (Stage.MapIndex==2 && W+1>=Stage.ThirdRouteWave);}
                int Bodies=0;for(int G=0;G<Wave.Formations.Num();++G){const auto& F=Wave.Formations[G];Bodies+=F.Count;int Count=0;const FPigstySpawn* First=nullptr;bool Support=false;for(const auto& E:Wave.Spawns)if(E.Squad==G){++Count;if(!First)First=&E;Support|=E.Kind==EInvaderKind::Captain || E.Kind==EInvaderKind::Priest || E.Kind==EInvaderKind::Slinger;}
                    Counts&=Count==F.Count && F.Count<=10;Timing&=F.MarchSpeed>0 && FMath::IsNearlyEqual(F.ArrivalTime,F.StartTime+F.ReferenceProgress/F.MarchSpeed,.001f);if(Support)Escorts&=First && First->Kind==EInvaderKind::Heavy;
                    if(W>=2 && !Wave.Recovery && !F.Label.ToString().Contains(TEXT("probe"))){bool Paired=false;for(const auto& Other:Wave.Formations)Paired|=Other.Lane!=F.Lane && FMath::Abs(Other.ArrivalTime-F.ArrivalTime)<=5.01f;Overlap&=Paired;}}
                Counts&=Bodies==Wave.Spawns.Num();if(Stage.MapIndex==2 && W+1==Stage.ThirdRouteWave)Gates&=Seen.Contains(0) && Seen.Contains(1) && Seen.Contains(2);
                UE_LOG(LogTemp,Display,TEXT("PRESSURE L%d W%d units=%d groups=%d threat=%.1f recovery=%d"),L+1,W+1,Wave.Total(),Wave.Formations.Num(),Threat(*Balance,Wave),Wave.Recovery);
            }}
            SmokeAssert(Total==65 && Counts,TEXT("all sixty-five waves account for each body and authored formation"));SmokeAssert(Timing,TEXT("all timed schedules are ordered, finite and agree with travel-aware formation metadata"));SmokeAssert(Gates,TEXT("gate three opens on time without dropping pressure from either original road"));SmokeAssert(EarlyRanks,TEXT("the first three levels retain rank-one bodies rather than health inflation"));SmokeAssert(Escorts,TEXT("guarded captains, priests and slingers spawn behind their guard"));SmokeAssert(Overlap,TEXT("main formations have an opposing arrival within five nominal combat seconds"));
            bool Recovery=true;int RecoveryCount=0;for(int L=0;L<10;++L)for(int W=0;W<Balance->Levels[L].Waves.Num();++W){const auto& Waves=Balance->Levels[L].Waves;if(Waves[W].Recovery){++RecoveryCount;Recovery&=W>0 && W+1<Waves.Num() && Threat(*Balance,Waves[W])<Threat(*Balance,Waves[W-1])*.7f && Threat(*Balance,Waves[W+1])>Threat(*Balance,Waves[W-1]);}}
            SmokeAssert(Recovery && RecoveryCount==4 && Balance->Levels[3].Waves[2].Recovery && Balance->Levels[4].Waves[2].Recovery && Balance->Levels[7].Waves[2].Recovery && Balance->Levels[9].Waves[3].Recovery,TEXT("levels four, five, eight and ten have exactly one short recovery followed by a higher peak"));
            bool Turn=true;for(int L=0;L<3;++L)Turn&=Threat(*Balance,Balance->Levels[L].Waves[2])>Threat(*Balance,Balance->Levels[L].Waves[1])*1.1f;SmokeAssert(Turn,TEXT("wave three raises early-level pressure beyond the development opening"));
            bool Ninth=true;const auto& Nine=Balance->Levels[8].Waves;for(int W=1;W<Nine.Num();++W)Ninth&=!Nine[W].Recovery && Threat(*Balance,Nine[W])>=Threat(*Balance,Nine[W-1])*.99f;SmokeAssert(Ninth,TEXT("level nine keeps increasing contact threat without a recovery wave"));
            bool Finals=true;for(const auto& L:Balance->Levels)Finals&=Threat(*Balance,L.Waves.Last())>Threat(*Balance,L.Waves[0])*2.5f;SmokeAssert(Finals,TEXT("late waves challenge developed defenses with more combined pressure"));
            const auto& Last=Balance->Levels[9].Waves.Last();TSet<EInvaderKind> Roles;TSet<int> Entrances;for(const auto& E:Last.Spawns){Roles.Add(E.Kind);Entrances.Add(E.Lane);}SmokeAssert(Roles.Num()==PigstyInvaderCount && Entrances.Num()==3,TEXT("the finale combines all seven roles across three gates"));
            const auto& M=Balance->Defense(EDefenseKind::PumpkinMortar);const auto& B=Balance->Defense(EDefenseKind::Beehive);SmokeAssert(M.Stats(4,1).Damage==150 && M.Stats(4,1).NuclearDamage==600 && FMath::IsNearlyEqual(B.Stats(4,2).StingDPS,10.78f,.0001f) && B.Stats(3,2).Interval==3 && FMath::IsNearlyEqual(B.Stats(4,2).Interval,2.2f),TEXT("the campaign update preserves the latest mortar and queen tuning"));
            SmokeAssert(Balance->Defense(EDefenseKind::CornPatch).Stats(3,1).Production==13 && Balance->Defense(EDefenseKind::CornPatch).Stats(3,1).HealFraction==.1f && Balance->WaveReward==40,TEXT("corn economy and crop support remain unchanged"));FinishSmoke();return true;
        }
        bTestUnlocks=true;State()->Corn=10000;Sty->Health->Initialize(10000000);State()->Wave=2;State()->SetPhase(EPigstyPhase::Preparing);SmokeBoneMotion.Init(-1,Routes.Num());FString Error;const FVector P=Routes[0]->Position(FMath::Max(200.f,Routes[0]->Length()-2000));const FIntPoint C=PigstyRules::WorldToCell(P,Balance->CellSize);auto* Wall=Grid->TryBuild(EDefenseKind::HayBarricade,C,P+FVector(220,0,0),Error);SmokeAssert(Wall!=nullptr,TEXT("pressure fixture places a legal wall at the actual lane-zero combat reference"));if(!Wall){FinishSmoke();return true;}Wall->Health->Initialize(1000000);StartNextWave();SmokeDeaths=0;
        if(Preview){
            // Real entry scheduling, crowd movement and attacks; high fixture health only.
            for(int I=0;I<2400;++I){SpawnDueInvaders(1.f/30);AdvanceQueues(1.f/30);for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))E->Tick(1.f/30);MarkContacts((I+1)/30.f);}
            for(APigstyInvader* E:Invaders)E->SetActorTickEnabled(false);SpawnClock=MAX_flt;
            Pig->SetActorLocation(Wall->GetActorLocation()+FVector(200,300,50));Pig->CameraBoom->TargetArmLength=1800;if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedDefense=Wall;
        }
        return true;
    }
    if(Preview && SmokeStep==2){if(SmokeAge>3.3f)FinishSmoke();return true;}
    if(Flow)MarkContacts(SmokeAge);
    APigstyDefense* Wall=nullptr;for(APigstyDefense* D:Defenses)if(D->IsBarricade())Wall=D;int Attacking=0;bool Contained=true;TSet<int> Seen;
    for(APigstyInvader* E:Invaders){Seen.Add(E->Lane);if(E->Lane==0 && Wall){Attacking+=E->CanStrike(Wall);Contained&=E->Progress<=Wall->RouteDistance+1;}}
    SmokeDeaths=FMath::Max(SmokeDeaths,Attacking);
    if((Flow && SmokeAge>100) || (Preview && SmokeAge>3)){
        SmokeAssert(State()->RemainingToSpawn==0 && SpawnIndex==SpawnEntries.Num(),TEXT("the real scheduler deploys every third-wave formation without entrance deadlock"));SmokeAssert(Seen.Num()==3,TEXT("all three authored entrances actually deploy their teams"));SmokeAssert(Contained && Wall && Wall->Health->Current<1000000 && SmokeDeaths>=5,FString::Printf(TEXT("the guard escort threatens one legal wall with multiple attackers, peak %d"),SmokeDeaths));
        SmokeAssert(SmokeBoneMotion.Num()==3 && SmokeBoneMotion[0]>0 && SmokeBoneMotion[1]>0 && FMath::Abs(SmokeBoneMotion[0]-SmokeBoneMotion[1])<12,FString::Printf(TEXT("real outer-road combat arrivals overlap: %.1f / %.1f seconds"),SmokeBoneMotion[0],SmokeBoneMotion[1]));
        if(Preview && SmokeStep==1){FString Shot;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Shot);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Shot)/TEXT("CampaignPressure.png"),true,false);++SmokeStep;return true;}FinishSmoke();
    }
    return true;
}

#include "PigstyTypes.h"

namespace {
#include "PigstyOpeningRelief.inl"

void Recount(FPigstyWave& Wave)
{
    Wave.Farmhands=Wave.Runners=Wave.Heavies=Wave.Captains=Wave.Priests=Wave.Slingers=Wave.Saboteurs=0;
    int* Counts[]={&Wave.Farmhands,&Wave.Runners,&Wave.Heavies,&Wave.Captains,&Wave.Priests,&Wave.Slingers,&Wave.Saboteurs};
    for(const auto& E:Wave.Spawns)++*Counts[int(E.Kind)];
    Wave.Spawns.StableSort([](const FPigstySpawn& A,const FPigstySpawn& B){return A.AtTime<B.AtTime;});
}
}

void UPigstyBalance::ApplyOpeningRelief()
{
    for(int L=0;L<Levels.Num();++L){
        auto& Stage=Levels[L];
        const bool Late=L+1>=FirstAdjustedLevel;
        if(Stage.ThirdRouteWave>0)Stage.ThirdRouteWave=FMath::Max(3,Stage.ThirdRouteWave);
        for(int W=0;W<Stage.Waves.Num();++W){
            auto& Wave=Stage.Waves[W];
            // Bosses and later assaults are intentionally outside this opening adjustment.
            if(Wave.Spawns.ContainsByPredicate([](const FPigstySpawn& E){return E.Tier==5;}))continue;
            if(Stage.ThirdRouteWave>W+1){for(auto& E:Wave.Spawns)if(E.Lane>=2)E.Lane=(E.Squad+L)%2;for(int F=0;F<Wave.Formations.Num();++F)if(Wave.Formations[F].Lane>=2)Wave.Formations[F].Lane=(F+L)%2;}
            bool RemovedFire=false;
            if(W<FireFreeWaves)for(auto& E:Wave.Spawns)if(E.Kind==EInvaderKind::Saboteur){E.Kind=EInvaderKind::Farmhand;RemovedFire=true;}
            if(RemovedFire){
                Wave.Tactic=FText::FromString(TEXT("Build coverage before the later fire assault."));
                for(auto& F:Wave.Formations)F.Label=FText::FromString(F.Label.ToString().Replace(TEXT(" + fire"),TEXT("")));
            }
            if(!Late || W>=5 || (L>=15 && W>=4)){Recount(Wave);continue;}
            Wave.ClearRewardBonus=ExtraClearCorn[W];
            const auto Original=Wave.Spawns;
            TArray<TArray<FPigstySpawn>> Groups;
            Groups.SetNum(Wave.Formations.Num());
            for(const auto& E:Original)if(Groups.IsValidIndex(E.Squad))Groups[E.Squad].Add(E);
            // Share reductions among formations, preserving both fronts rather than cutting a whole road.
            const int Limit=UnitCaps[W]>0 ? FMath::Min(UnitCaps[W],Original.Num()) : Original.Num();
            TArray<int> Keep;Keep.Init(0,Groups.Num());int Taken=0;
            for(int Row=0;Taken<Limit;++Row){bool Added=false;for(int G=0;G<Groups.Num() && Taken<Limit;++G)if(Groups[G].IsValidIndex(Row)){++Keep[G];++Taken;Added=true;}if(!Added)break;}
            TArray<FPigstyFormation> Formations;
            Wave.Spawns.Empty();int RankTwo=0,Elite=0,Supports=0,Fire=0;
            for(int G=0;G<Groups.Num();++G){
                if(Keep[G]==0)continue;
                FPigstyFormation F=Wave.Formations[G];const int Squad=Formations.Num();
                if(Stage.ThirdRouteWave>W+1 && F.Lane>=2)F.Lane=(G+L)%2;
                for(int I=0;I<Keep[G];++I){
                    auto E=Groups[G][I];E.Lane=F.Lane;E.Squad=Squad;
                    // At most one kind of healer/rally support in wave two; no combined engine yet.
                    if((E.Kind==EInvaderKind::Captain || E.Kind==EInvaderKind::Priest) && ++Supports>SupportCaps[W])E.Kind=EInvaderKind::Farmhand;
                    if(W==4 && E.Kind==EInvaderKind::Saboteur){if(++Fire>1)E.Kind=EInvaderKind::Farmhand;else E.Tier=1;}
                    E.Tier=FMath::Min(E.Tier,3);
                    if(E.Tier==3 && ++Elite>EliteCaps[W])E.Tier=2;
                    if(E.Tier==2 && ++RankTwo>RankTwoCaps[W])E.Tier=1;
                    Wave.Spawns.Add(E);
                }
                F.Count=Keep[G];Formations.Add(F);
            }
            Wave.Formations=MoveTemp(Formations);
            float BaseArrival=.5f;
            for(int G=0;G<Wave.Formations.Num();++G){
                auto& F=Wave.Formations[G];
                const auto& Path=Maps[Stage.MapIndex].Routes[F.Lane].Corners;float Length=0;
                for(int I=1;I<Path.Num();++I)Length+=FVector2D::Distance(FVector2D(Path[I-1]),FVector2D(Path[I]))*CellSize;
                F.ReferenceProgress=FMath::Max(0.f,Length-1500);F.MarchSpeed=MAX_flt;bool Captain=false;
                for(const auto& E:Wave.Spawns)if(E.Squad==G){F.MarchSpeed=FMath::Min(F.MarchSpeed,PigstyRules::Ranked(Invader(E.Kind),E.Tier).Speed);Captain|=E.Kind==EInvaderKind::Captain;}
                if(Captain)F.MarchSpeed*=CaptainSpeedMultiplier;
                BaseArrival=FMath::Max(BaseArrival,.5f+F.ReferenceProgress/FMath::Max(1.f,F.MarchSpeed));
            }
            for(int G=0;G<Wave.Formations.Num();++G){
                auto& F=Wave.Formations[G];
                // Fifth-wave pressure arrives in three packets, not six simultaneous formations.
                const float Offset=W==4 ? (G/2)*float(ArrivalGaps[W])+(G%2)*4.f : G*float(ArrivalGaps[W]);
                F.StartTime=BaseArrival+Offset-F.ReferenceProgress/FMath::Max(1.f,F.MarchSpeed);
                F.ArrivalTime=BaseArrival+Offset;int I=0;bool Guard=false,Support=false,FireGroup=false;
                for(auto& E:Wave.Spawns)if(E.Squad==G){
                    const float Gap=Wave.Recovery ? RecoveryGap : 1.35f;
                    E.Delay=Gap;E.AtTime=F.StartTime+I++*Gap;
                    Guard|=E.Kind==EInvaderKind::Heavy;Support|=E.Kind==EInvaderKind::Captain || E.Kind==EInvaderKind::Priest;FireGroup|=E.Kind==EInvaderKind::Saboteur;
                }
                F.Label=FText::FromString(FireGroup ? TEXT("Fire warning") : Support ? TEXT("Support escort") : Guard ? TEXT("Shield patrol") : TEXT("Farm patrol"));
            }
            if(W==0){Wave.Title=FText::FromString(TEXT("Establish the line"));Wave.Tactic=FText::FromString(TEXT("Cover both roads. Clear bonus +20 corn."));}
            if(W==1){Wave.Title=FText::FromString(TEXT("Reinforce the line"));Wave.Tactic=FText::FromString(TEXT("One support escort; spend the +30 clear bonus on coverage or upgrades."));}
            if(W==4)Wave.Tactic=FText::FromString(TEXT("Three staggered packets. One fire saboteur: prepare mud or ranged cover."));
            Wave.MainLane=Wave.Formations.IsEmpty() ? 0 : Wave.Formations[0].Lane;
            Wave.SplitRaid=Wave.Formations.ContainsByPredicate([&](const FPigstyFormation& F){return F.Lane!=Wave.MainLane;});
            Recount(Wave);
        }
    }
}

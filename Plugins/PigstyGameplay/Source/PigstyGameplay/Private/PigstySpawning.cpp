#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"

void APigstyGameMode::SpawnDueInvaders(float Delta)
{
    if(SpawnClock>=MAX_flt*.5f || SpawnIndex>=SpawnEntries.Num())return;WaveElapsed+=Delta;
    if(State()->CurrentLevel==15 && BossRelayReadyAt<0){bool Trigger=BossDeathsThisWave>0;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && E->IsBoss() && (E->Kind==EInvaderKind::Farmhand || E->Kind==EInvaderKind::Saboteur))Trigger|=E->Health->Current<=E->Health->Maximum*.35f;if(Trigger){BossRelayReadyAt=WaveElapsed+8;if(Recorder)Recorder->Event(TEXT("boss_relay_warning"),0,8);if(auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController()))PC->Notify(TEXT("BOSS RELAY · 8s"));}}

    for(int Lane=0;Lane<Routes.Num() && Invaders.Num()<96;++Lane){int Index=INDEX_NONE;for(int I=0;I<SpawnEntries.Num();++I)if(!Spawned[I] && SpawnEntries[I].Lane==Lane){Index=I;break;}if(Index==INDEX_NONE)continue;
        const auto& Entry=SpawnEntries[Index];
        if(Entry.AfterBossDefeats>0 && State()->CurrentLevel==15){if(BossRelayReadyAt<0 || WaveElapsed<BossRelayReadyAt)continue;}else if(Entry.AfterBossDefeats>BossDeathsThisWave)continue;
        if(Entry.Tier==5){int LivingBosses=0;bool LaneBusy=false;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && E->IsBoss()){++LivingBosses;LaneBusy|=E->Lane==Lane;}if((LaneBusy && State()->CurrentLevel!=14) || LivingBosses>=(State()->CurrentLevel>=14 ? 2 : 1))continue;}
        const float Due=Entry.AtTime+LaneShift[Lane];if(WaveElapsed<Due)continue;
        APigstyInvader* Created=SpawnInvader(Entry.Kind,Lane,Entry.Tier);
        if(Created){PlaceArrival(Created,0,Created->Column);if(Entry.BossEscort)BindBossEscort(Created,Entry.EscortBossKind);Spawned[Index]=true;++SpawnIndex;LaneShift[Lane]+=FMath::Max(0.f,WaveElapsed-Due);State()->RemainingToSpawn=SpawnEntries.Num()-SpawnIndex;}
    }
}
FString APigstyGameMode::NextBatchHint() const
{
    if(State()->Phase==EPigstyPhase::Preparing){const auto& W=LevelWaves()[FMath::Clamp(State()->Wave,0,LevelWaves().Num()-1)];const auto* Main=W.Formations.FindByPredicate([&](const FPigstyFormation& F){return F.Lane==W.MainLane && !F.Label.ToString().Contains(TEXT("probe"));});return FString::Printf(TEXT("%s G%d · %s · %d groups"),W.Recovery ? TEXT("BREATHER") : TEXT("MAIN"),W.MainLane+1,Main ? *Main->Label.ToString() : *W.Title.ToString(),W.Formations.Num());}
    int Next=INDEX_NONE;float Time=MAX_flt;
    for(int I=0;I<SpawnEntries.Num() && I<Spawned.Num();++I)if(!Spawned[I]){const float T=SpawnEntries[I].AtTime+LaneShift[SpawnEntries[I].Lane];if(T<Time){Time=T;Next=I;}}
    if(Next==INDEX_NONE)return TEXT("All troops deployed");
    const auto& W=LevelWaves()[FMath::Clamp(State()->Wave-1,0,LevelWaves().Num()-1)];const auto& Entry=SpawnEntries[Next];
    const FString Label=W.Formations.IsValidIndex(Entry.Squad) ? W.Formations[Entry.Squad].Label.ToString() : TEXT("Reinforcements");
    return FString::Printf(TEXT("G%d · %s · deploy %.1fs"),Entry.Lane+1,*Label,FMath::Max(0.f,Time-WaveElapsed));
}

FPigstyWaveCue APigstyGameMode::NextWaveCue() const
{
    FPigstyWaveCue Cue;
    const bool Preparing=State()->Phase==EPigstyPhase::Preparing;
    const TArray<FPigstySpawn>& Source=Preparing ? LevelWaves()[FMath::Clamp(State()->Wave,0,LevelWaves().Num()-1)].Spawns : SpawnEntries;
    int First=INDEX_NONE;float Due=MAX_flt;
    for(int I=0;I<Source.Num();++I){if(!Preparing && (!Spawned.IsValidIndex(I) || Spawned[I]))continue;const float At=Source[I].AtTime+(!Preparing && LaneShift.IsValidIndex(Source[I].Lane) ? LaneShift[Source[I].Lane] : 0);if(At<Due){Due=At;First=I;}}
    if(First==INDEX_NONE)return Cue;
    const auto& Entry=Source[First];Cue.Lane=Entry.Lane;Cue.Seconds=Preparing ? Due : FMath::Max(0.f,Due-WaveElapsed);
    Cue.BossBlocked=!Preparing && Entry.AfterBossDefeats>BossDeathsThisWave;if(!Preparing && State()->CurrentLevel==15 && Entry.AfterBossDefeats>0){Cue.BossBlocked=BossRelayReadyAt<0 || WaveElapsed<BossRelayReadyAt;Cue.Seconds=BossRelayReadyAt<0 ? 0 : FMath::Max(0.f,BossRelayReadyAt-WaveElapsed);}
    if(!Preparing && Entry.Tier==5){int Bosses=0;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && E->IsBoss()){++Bosses;if(E->Lane==Entry.Lane && State()->CurrentLevel!=14)Cue.BossBlocked=true;}Cue.BossBlocked|=Bosses>=(State()->CurrentLevel>=14 ? 2 : 1);}
    for(int I=0;I<Source.Num();++I)if(Source[I].Lane==Entry.Lane && Source[I].Squad==Entry.Squad && (Preparing || (Spawned.IsValidIndex(I) && !Spawned[I])))Cue.Entries.Add(Source[I]);
    return Cue;
}

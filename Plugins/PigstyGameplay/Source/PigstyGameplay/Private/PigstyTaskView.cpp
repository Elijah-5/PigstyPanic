#include "PigstyWorld.h"
#include "Engine/World.h"
FPigstyFieldTaskView APigstyGameMode::FieldTaskView() const
{
    FPigstyFieldTaskView V;V.Kind=FieldObjectiveKind();if(!V.Kind || !State() || !IsPlayable())return V;V.Reward=FieldReward;V.NextReward=FieldReward<60 ? 30 : 0;
    const int W=State()->Wave;const bool Fighting=State()->Phase==EPigstyPhase::WaveActive;
    if(V.Kind==1){V.Title=TEXT("Forward harvest");V.Progress=FMath::Min(FieldKills,8);V.Goal=FieldKills<4 ? 4 : 8;V.Site=FieldChoice;
        V.Action=TEXT("Defeat enemies inside one yellow circle.");V.Rules=TEXT("First defeat locks a site. Summons and revivals do not count.");V.Timing=TEXT("Available in waves 1-2");
        V.State=FieldReward>=60 ? EPigstyFieldTaskState::Completed : W>2 || (W==2 && !Fighting) ? EPigstyFieldTaskState::Ended : EPigstyFieldTaskState::Active;V.NoticeKey=TEXT("forward-start");
    }else{V.Title=TEXT("Timed harvest");V.Progress=FieldReward/30;V.Goal=2;V.Action=TEXT("Stand by the crop. Hold E for 2 seconds.");V.Rules=TEXT("Moving or a human within 2.5m interrupts. Retry while the crop remains.");
        const bool InWindow=Fighting && (W==2 || W==4) && FieldWaveTime>=20 && FieldWaveTime<45 && FieldWindowWave!=W;
        V.Site=W<2 || (W==2 && Fighting && FieldWindowWave!=2 && FieldWaveTime<45) ? 0 : 1;
        V.State=FieldReward>=60 ? EPigstyFieldTaskState::Completed : InWindow ? EPigstyFieldTaskState::Active : W>4 || (W==4 && (!Fighting || FieldWaveTime>=45 || FieldWindowWave==4)) ? EPigstyFieldTaskState::Ended : EPigstyFieldTaskState::Waiting;
        if(InWindow){V.Remaining=FMath::Max(0.f,45-FieldWaveTime);V.Timing=FString::Printf(TEXT("%ds left this window"),FMath::CeilToInt(V.Remaining));V.NoticeKey=FString::Printf(TEXT("timed-%d"),W);}
        else {const int Next=W<2 || (W==2 && Fighting && FieldWaveTime<20) ? 2 : 4;V.Timing=Fighting && W==Next && FieldWaveTime<20 ? FString::Printf(TEXT("Crop appears in %ds"),FMath::CeilToInt(20-FieldWaveTime)) : FString::Printf(TEXT("Next: wave %d, 20s after it starts"),Next);}
    }
    if(V.State==EPigstyFieldTaskState::Completed){V.Action=TEXT("All rewards collected.");V.Timing=TEXT("Complete");V.NextReward=0;}
    if(V.State==EPigstyFieldTaskState::Ended){if(V.Kind==1)V.Goal=8;V.Action=TEXT("This optional task has ended.");V.Timing=TEXT("No more reward windows this level");V.NextReward=0;}
    return V;
}
void APigstyGameMode::LocateFieldTask(int32 Site)
{
    if(!IsPlayable() || !FieldPoints.IsValidIndex(Site))return;FieldLocatedSite=Site;FieldLocateUntil=GetWorld()->GetTimeSeconds()+5;
    FX(TEXT("DouseComplete"),FieldPoints[Site]+FVector(0,0,8),FLinearColor(1,.78f,.2f,.45f),1.2f);
    if(Recorder)Recorder->Event(TEXT("task_locate"),0,Site);
}

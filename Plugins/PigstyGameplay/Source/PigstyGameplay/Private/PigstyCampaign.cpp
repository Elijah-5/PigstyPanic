#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

int32 APigstyGameMode::ActiveSaveSlot() const
{
    const auto* Session=Cast<UPigstyGameInstance>(GetGameInstance());return Session ? FMath::Clamp(Session->ActiveSaveSlot,0,2) : 0;
}
FString APigstyGameMode::SaveSlotName() const
{return FString::Printf(TEXT("%s%d"),bSmoke ? TEXT("PigstySlotsValidation") : TEXT("PigstyCampaign_Slot"),ActiveSaveSlot()+1);}
bool APigstyGameMode::SelectSaveSlot(int32 Index)
{
    auto* Session=Cast<UPigstyGameInstance>(GetGameInstance());
    if(!Session || Index<0 || Index>2 || (!bSmoke && IsPlayable()))return false;
    if(Index==ActiveSaveSlot())return true;
    if(!SaveProgress())return false;
    Session->SessionProgress=nullptr;ProgressSave=nullptr;Session->ActiveSaveSlot=Index;LoadProgress();return true;
}

const FPigstyLevel& APigstyGameMode::LevelSpec() const
{return Balance->Levels[FMath::Clamp(State() ? State()->CurrentLevel-1 : 0,0,Balance->Levels.Num()-1)];}
int32 APigstyGameMode::UnlockedLevel() const {return bTestUnlocks ? PigstyCampaignLevels : ProgressSave ? ProgressSave->HighestUnlocked : 1;}
bool APigstyGameMode::DefenseUnlocked(EDefenseKind K) const {return UnlockedLevel()>=Balance->Defense(K).UnlockLevel;}
bool APigstyGameMode::SpecialtyUnlocked(EDefenseKind K) const {return UnlockedLevel()>=Balance->Defense(K).SpecialtyUnlockLevel;}
void APigstyGameMode::LoadProgress()
{
    auto* Session=Cast<UPigstyGameInstance>(GetGameInstance());
    const bool Disk=!bSmoke || SmokeScenario==TEXT("save-slots");bool Created=false;
    if(Disk){
        ProgressSave=Session && Session->SessionProgress ? Session->SessionProgress.Get() : Cast<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromSlot(SaveSlotName(),0));
        if(!ProgressSave){
            Created=true;
            // Import once into slot one. Never overwrite the legacy save or a populated new slot.
            if(!bSmoke && ActiveSaveSlot()==0){
                ProgressSave=Cast<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromSlot(TEXT("PigstyCampaign"),0));
                if(!ProgressSave){TArray<uint8> Bytes;if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("SaveSeeds/PigstyCampaign.sav"))))ProgressSave=Cast<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));}
            }
        }
    }
    const int PreviousVersion=ProgressSave ? ProgressSave->Version : 0;
    if(!ProgressSave || (ProgressSave->Version<1 || ProgressSave->Version>6))ProgressSave=Cast<UPigstyCampaignSave>(UGameplayStatics::CreateSaveGameObject(UPigstyCampaignSave::StaticClass()));
    ProgressSave->HighestUnlocked=FMath::Clamp(ProgressSave->HighestUnlocked,1,PigstyCampaignLevels);
    ProgressSave->Completed.RemoveAll([](int32 N){return N<1 || N>PigstyCampaignLevels;});
    ProgressSave->BestHealth.SetNum(PigstyCampaignLevels);
    const bool Migrating=ProgressSave->Version==1;
    ProgressSave->HighestSeenTier.SetNum(PigstyInvaderCount);
    if(Migrating){for(int N:ProgressSave->Completed)for(const auto& W:Balance->Levels[N-1].Waves)for(const auto& S:W.Spawns)ProgressSave->HighestSeenTier[int(S.Kind)]=FMath::Max(ProgressSave->HighestSeenTier[int(S.Kind)],S.Tier);}
    for(int I=0;I<ProgressSave->HighestSeenTier.Num();++I)ProgressSave->HighestSeenTier[I]=FMath::Clamp(ProgressSave->HighestSeenTier[I],0,PigstyRules::MaxInvaderTier(static_cast<EInvaderKind>(I)));
    if(ProgressSave->Completed.Contains(10)){
        if(PreviousVersion<3 && ProgressSave->HighestUnlocked<=10)ProgressSave->PendingUnlocks.AddUnique(10);
        ProgressSave->HighestUnlocked=FMath::Max(11,ProgressSave->HighestUnlocked);
    }
    if(ProgressSave->Completed.Contains(15)){
        if(PreviousVersion<6 && ProgressSave->HighestUnlocked<=15)ProgressSave->PendingUnlocks.AddUnique(15);
        ProgressSave->HighestUnlocked=FMath::Max(16,ProgressSave->HighestUnlocked);
    }
    const bool GuardianNotice=!ProgressSave->ScarecrowUnlockNotified && ProgressSave->HighestUnlocked>=7 && ProgressSave->Completed.Contains(6);
    if(GuardianNotice){ProgressSave->ScarecrowUnlockNotified=true;ProgressSave->PendingUnlocks.AddUnique(6);}
    if(PreviousVersion<4)for(int N:{6,10})if(ProgressSave->Completed.Contains(N) && ProgressSave->HighestUnlocked>N){
        if(!ProgressSave->PendingUnlocks.Contains(N))ProgressSave->WallOnlyUnlocks.AddUnique(N);
        ProgressSave->PendingUnlocks.AddUnique(N);
    }
    if(PreviousVersion<5)for(int Key:{140,342,150,350}){
        const int N=StageNoticeMilestone(Key);if(N>0 && ProgressSave->Completed.Contains(N) && ProgressSave->HighestUnlocked>N && (!ProgressSave->PendingUnlocks.Contains(N) || ProgressSave->WallOnlyUnlocks.Contains(N)))ProgressSave->PendingFirepowerNotices.AddUnique(Key);
    }
    const int ApiaryGate=Balance->Defense(EDefenseKind::Beehive).StageUnlock(5,1)-1;
    const bool ApiaryNotice=!Balance->CandidateVersion.IsEmpty() && !ProgressSave->ApiaryAscensionNotified && ApiaryGate>0 && ProgressSave->Completed.Contains(ApiaryGate) && ProgressSave->HighestUnlocked>ApiaryGate;
    if(ApiaryNotice){ProgressSave->ApiaryAscensionNotified=true;ProgressSave->PendingFirepowerNotices.AddUnique(551);}
    ProgressSave->Version=6;
    ProgressSave->PendingUnlocks.RemoveAll([this](int32 N){return N<1 || N>=PigstyCampaignLevels || !ProgressSave->Completed.Contains(N) || ProgressSave->HighestUnlocked<=N;});
    if(Disk && ActiveSaveSlot()==2){ProgressSave->HighestUnlocked=PigstyCampaignLevels;for(int I=0;I<ProgressSave->HighestSeenTier.Num();++I)ProgressSave->HighestSeenTier[I]=PigstyRules::MaxInvaderTier(static_cast<EInvaderKind>(I));ProgressSave->PendingUnlocks.Empty();ProgressSave->WallOnlyUnlocks.Empty();ProgressSave->PendingFirepowerNotices.Empty();}
    if(Session && Disk)Session->SessionProgress=ProgressSave;
    if(Created || PreviousVersion!=ProgressSave->Version || GuardianNotice || ApiaryNotice)SaveProgress();
}
bool APigstyGameMode::SaveProgress()
{
    if(bSmoke && SmokeScenario!=TEXT("save-slots"))return true;
    const bool Saved=UGameplayStatics::SaveGameToSlot(ProgressSave,SaveSlotName(),0);
    if(!Saved)if(auto* PC=Cast<APigstyController>(UGameplayStatics::GetPlayerController(this,0)))PC->Notify(TEXT("Progress could not be saved. It is retained this session."),true);
    return Saved;
}
void APigstyGameMode::RecordVictory()
{
    const int32 N=State()->CurrentLevel;const int32 Before=ProgressSave->HighestUnlocked;ProgressSave->Completed.AddUnique(N);
    ProgressSave->HighestUnlocked=FMath::Clamp(FMath::Max(ProgressSave->HighestUnlocked,N+1),1,PigstyCampaignLevels);
    if(ProgressSave->HighestUnlocked>Before)ProgressSave->PendingUnlocks.AddUnique(N);
    if(N==6)ProgressSave->ScarecrowUnlockNotified=true;
    if(!Balance->CandidateVersion.IsEmpty() && N==Balance->Defense(EDefenseKind::Beehive).StageUnlock(5,1)-1)ProgressSave->ApiaryAscensionNotified=true;
    ProgressSave->BestHealth[N-1]=FMath::Max(ProgressSave->BestHealth[N-1],Sty->Health->Current);SaveProgress();
}
int32 APigstyGameMode::StageNoticeMilestone(int32 Key) const {if(Key==0)return 0;const int Kind=Key/100,Tier=Key%100/10,Branch=Key%10;return Kind>=0 && Kind<PigstyDefenseCount ? Balance->Defense(EDefenseKind(Kind)).StageUnlock(Tier,Branch==0 ? 1 : Branch)-1 : 0;}
int32 APigstyGameMode::PendingStageNoticeKey() const {return ProgressSave && ProgressSave->PendingUnlocks.IsEmpty() && !ProgressSave->PendingFirepowerNotices.IsEmpty() ? ProgressSave->PendingFirepowerNotices[0] : 0;}
int32 APigstyGameMode::PendingUnlockLevel() const {return ProgressSave && !ProgressSave->PendingUnlocks.IsEmpty() ? ProgressSave->PendingUnlocks[0] : StageNoticeMilestone(PendingStageNoticeKey());}
void APigstyGameMode::AcknowledgeUnlock(){if(!ProgressSave)return;if(!ProgressSave->PendingUnlocks.IsEmpty()){ProgressSave->WallOnlyUnlocks.Remove(ProgressSave->PendingUnlocks[0]);ProgressSave->PendingUnlocks.RemoveAt(0);}else if(!ProgressSave->PendingFirepowerNotices.IsEmpty())ProgressSave->PendingFirepowerNotices.RemoveAt(0);else return;SaveProgress();}
void APigstyGameMode::LaunchLevel(int32 Number,bool AutoStart)
{
    if(Number<1 || Number>Balance->Levels.Num() || Number>UnlockedLevel())return;
    if(auto* PC=Cast<APigstyController>(UGameplayStatics::GetPlayerController(this,0)))PC->CloseInspect();
    UGameplayStatics::SetGamePaused(this,false);
    UGameplayStatics::OpenLevel(this,TEXT("/Game/Maps/Farm"),true,FString::Printf(TEXT("Level=%d?AutoStart=%d"),Number,AutoStart ? 1 : 0));
}
void APigstyGameMode::ReturnToMenu(){LaunchLevel(State()->CurrentLevel,false);}

void APigstyGameMode::MarkSeen(EInvaderKind K,int32 Tier)
{
    if(!ProgressSave || int(K)>=PigstyInvaderCount)return;ProgressSave->HighestSeenTier.SetNum(PigstyInvaderCount);
    auto& Seen=ProgressSave->HighestSeenTier[int(K)];if(Tier>Seen){Seen=FMath::Clamp(Tier,1,PigstyRules::MaxInvaderTier(K));SaveProgress();}
}
int32 APigstyGameMode::SeenTier(EInvaderKind K) const
{return bTestUnlocks ? PigstyRules::MaxInvaderTier(K) : ProgressSave && ProgressSave->HighestSeenTier.IsValidIndex(int(K)) ? ProgressSave->HighestSeenTier[int(K)] : 0;}

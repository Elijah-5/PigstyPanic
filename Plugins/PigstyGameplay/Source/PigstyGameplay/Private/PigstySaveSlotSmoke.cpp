#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunSaveSlotChecks()
{
    if(SmokeScenario!=TEXT("save-slots"))return false;if(!Pig || SmokeAge<.3f)return true;if(SmokeStep++)return true;
    auto* Session=Cast<UPigstyGameInstance>(GetGameInstance());
    // Only validation-prefixed slots are touched; real campaign slots and the legacy save are never written.
    for(int I=1;I<=3;++I)UGameplayStatics::DeleteGameInSlot(FString::Printf(TEXT("PigstySlotsValidation%d"),I),0);
    TArray<uint8> Bytes;UPigstyCampaignSave* Seed=nullptr;
    if(FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("SaveSeeds/PigstyCampaign.sav"))))Seed=Cast<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
    SmokeAssert(Seed!=nullptr,TEXT("bundled current-progress seed deserializes in this build"));
    if(!Seed || !Session){FinishSmoke();return true;}
    Session->ActiveSaveSlot=0;Session->SessionProgress=nullptr;ProgressSave=Seed;
    const int Highest=Seed->HighestUnlocked;const auto Completed=Seed->Completed;const auto Health=Seed->BestHealth;
    SmokeAssert(SaveProgress(),TEXT("slot one saves existing campaign progress"));
    SmokeAssert(SelectSaveSlot(1) && UnlockedLevel()==1 && ProgressSave->Completed.IsEmpty(),TEXT("slot two starts a separate fresh campaign"));
    ProgressSave->HighestUnlocked=2;ProgressSave->Completed={1};ProgressSave->BestHealth[0]=245;SaveProgress();
    SmokeAssert(SelectSaveSlot(2) && UnlockedLevel()==10 && SeenTier(EInvaderKind::Priest)==3 && SeenTier(EInvaderKind::Slinger)==3,TEXT("testing slot unlocks all ten levels and all character ranks"));
    bool All=true;for(const auto& D:Balance->Defenses)All&=DefenseUnlocked(D.Kind) && SpecialtyUnlocked(D.Kind);
    SmokeAssert(All,TEXT("testing slot unlocks every defense and specialty without changing combat budgets"));
    SmokeAssert(SelectSaveSlot(0) && ProgressSave->HighestUnlocked==Highest && ProgressSave->Completed==Completed && ProgressSave->BestHealth==Health,TEXT("switching back preserves all original campaign progress"));
    SmokeAssert(SelectSaveSlot(1) && UnlockedLevel()==2 && ProgressSave->Completed==TArray<int32>{1} && ProgressSave->BestHealth[0]==245,TEXT("second campaign persists independently across slot switches"));
    Session->SessionProgress=nullptr;ProgressSave=nullptr;LoadProgress();SmokeAssert(UnlockedLevel()==2 && ProgressSave->BestHealth[0]==245,TEXT("campaign reload reads the selected slot from disk"));
    SelectSaveSlot(0);auto* PC=Cast<APigstyController>(Pig->GetController());auto* UI=PC && PC->Interface ? PC->Interface->Frontend.Get() : nullptr;
    if(UI){UI->Open(EPigstyPage::Home);UI->Choose(TEXT("SaveSlot"),2);}
    SmokeAssert(UI && ActiveSaveSlot()==2 && UnlockedLevel()==10,TEXT("home save buttons switch to the fully unlocked testing slot"));
    for(int I=1;I<=3;++I)UGameplayStatics::DeleteGameInSlot(FString::Printf(TEXT("PigstySlotsValidation%d"),I),0);
    FinishSmoke();return true;
}

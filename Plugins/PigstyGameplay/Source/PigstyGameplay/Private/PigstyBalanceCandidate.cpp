#include "PigstyWorld.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "PigstyBalanceAudit.h"

UPigstyBalance* UPigstyBalance::WithCandidate(UPigstyBalance* Base,UObject* Owner)
{
    FString Path;
    if(!FParse::Value(FCommandLine::Get(),TEXT("PigstyBalanceCandidate="),Path) && !FParse::Param(FCommandLine::Get(),TEXT("PigstyBalanceCandidate"))){
        FString Active;if(!FFileHelper::LoadFileToString(Active,*(FPaths::ProjectConfigDir()/TEXT("Balance/active-candidate.txt"))))return Base;
        Active.TrimStartAndEndInline();if(Active!=TEXT("candidate-v2.json"))UE_LOG(LogTemp,Fatal,TEXT("Unrecognized bundled candidate marker"));Path=FPaths::ProjectConfigDir()/TEXT("Balance")/Active;
    }
    if(Path.IsEmpty())Path=FPaths::ProjectConfigDir()/TEXT("Balance/candidate-v2.json");
    auto* Copy=DuplicateObject<UPigstyBalance>(Base,Owner);FString Error;
    if(!Copy->ApplyCandidate(Path,Error))UE_LOG(LogTemp,Fatal,TEXT("Candidate configuration rejected: %s"),*Error);
    UE_LOG(LogTemp,Display,TEXT("PIGSTY_CANDIDATE loaded=%s file=%s"),*Copy->CandidateVersion,*Path);
    return Copy;
}
bool UPigstyBalance::ApplyCandidate(const FString& Path,FString& Error)
{
    FString Text;TSharedPtr<FJsonObject> Root;
    if(!FFileHelper::LoadFileToString(Text,*Path) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root.IsValid()){Error=TEXT("Cannot read candidate JSON: ")+Path;return false;}
    FString Schema;const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if(!Root->TryGetStringField(TEXT("schema"),Schema) || Schema!=TEXT("pigsty.balance-candidate.v2") || !Root->TryGetArrayField(TEXT("stages"),Rows) || Rows->Num()!=46){Error=TEXT("Expected candidate v2 and 46 stages");return false;}
    TSet<FString> Keys,Expected;
    for(const auto& D:Defenses)for(int T=1;T<=D.MaximumTier();++T)for(int B=T<3 ? 0 : 1;B<=(T<3 ? 0 : 2);++B)if(D.StagePrice(T,B)>0)Expected.Add(FString::Printf(TEXT("%d-%d-%d"),int(D.Kind),T,B));Expected.Add(TEXT("5-5-1"));
    for(const auto& Value:*Rows){auto Row=Value->AsObject();if(!Row.IsValid()){Error=TEXT("Invalid stage");return false;}
        const int K=Row->GetIntegerField(TEXT("kind")),T=Row->GetIntegerField(TEXT("tier")),B=Row->GetIntegerField(TEXT("branch")),Price=Row->GetIntegerField(TEXT("price"));
        const FString Key=FString::Printf(TEXT("%d-%d-%d"),K,T,B);
        if(K<0 || K>=Defenses.Num() || T<1 || T>5 || Price<=0 || (T<3 ? B!=0 : B<1 || B>2) || Keys.Contains(Key) || !Expected.Contains(Key)){Error=TEXT("Invalid or duplicate stage: ")+Key;return false;}Keys.Add(Key);
        auto& D=Defenses[K];FDefenseStats S=D.Stats(T,B);const TSharedPtr<FJsonObject>* StatsJSON=nullptr;
        if(!Row->TryGetObjectField(TEXT("stats"),StatsJSON) || !FJsonObjectConverter::JsonObjectToUStruct(StatsJSON->ToSharedRef(),&S,0,0)){Error=TEXT("Invalid stats: ")+Key;return false;}
        if(T==1){D.Cost=Price;D.TierOne=S;D.bTierOneOverride=true;}
        else if(T==2){D.UpgradeCost=Price;D.TierTwo=S;}
        else if(T==3){if(B==1){D.SpecialtyACost=Price;D.BranchA=S;}else{D.SpecialtyBCost=Price;D.BranchB=S;}}
        else if(T==4){if(B==1){D.EvolutionACost=Price;D.TierFourA=S;}else{D.EvolutionCost=Price;D.TierFour=S;}}
        else if(B==1){D.AscensionACost=Price;D.TierFiveA=S;}else{D.AscensionCost=Price;D.TierFive=S;}
    }
    if(!Root->TryGetStringField(TEXT("version"),CandidateVersion) || CandidateVersion.IsEmpty()){Error=TEXT("Missing candidate version");return false;}
    auto& Hive=Defenses[int(EDefenseKind::Beehive)];Hive.AscensionUnlockLevel=FMath::Max(Hive.AscensionUnlockLevel,FMath::Max(Hive.UnlockLevel,Hive.SpecialtyUnlockLevel));
    for(const auto& D:Defenses)for(int T=1;T<=D.MaximumTier();++T)for(int B=T<3 ? 0 : 1;B<=(T<3 ? 0 : 2);++B)if(D.StagePrice(T,B)>0){const auto S=D.Stats(T,B);
        if(S.SupportInterval<=0 || S.QueenEnchantInterval<=0 || S.HealingPeriod<=0 || S.HealingCapacity<1 || S.HealingCapacity>3 || S.NectarCapacity<0 || S.NectarCapacity>3 || (S.NectarCapacity>0 && (S.NectarPeriod<=0 || S.NectarFraction<=0 || S.NectarFraction>1 || S.NectarThreshold<=0 || S.NectarThreshold>1)) || S.SupportTargets<0 || S.SupportTargets>2 || S.QueenImpactDamage<0 || S.NuclearChance+S.SuperChance>1){Error=TEXT("Invalid candidate auxiliary or payload parameters");return false;}
    }
    float Impact=0;if(FParse::Value(FCommandLine::Get(),TEXT("PigstyQueenImpact="),Impact))for(auto& D:Defenses)if(D.Kind==EDefenseKind::Beehive){D.BranchB.QueenImpactDamage=D.TierFour.QueenImpactDamage=D.TierFive.QueenImpactDamage=FMath::Max(0.f,Impact);}
    BuildCampaign();return Validate(Error);
}

namespace {float SmoothScale(float D,float Core,float Radius,bool Atomic){
    if(D>Radius)return 0;if(D<=Core)return 1;
    if(!Atomic)return .35f+.65f*FMath::Square(1-(D-Core)/FMath::Max(.01f,Radius-Core));
    if(D<=200)return .35f+.65f*FMath::Square(1-(D-Core)/(200-Core));
    return .15f+.2f*FMath::Square(1-(D-200)/FMath::Max(.01f,Radius-200));
}}
void APigstyGameMode::ApplyCandidateSplash(FVector P,float Radius,float Damage,bool Heavy,const FPigstyCombatContext& Context)
{
    TArray<FAreaHit> Hits;
    for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->IsAlive()){
        const float D=FVector::Dist2D(P,E->GetActorLocation());if(D<=Radius)Hits.Add({E,Damage*(Heavy ? SmoothScale(D,35,Radius,false) : 1)});
    }
    ResolveAreaHits(Hits,Context,++NextDamageID,Heavy);

}
void APigstyDefense::ResetSupportAfterUpgrade(bool Evolution)
{
    ReflectionRefundPool=0;if(!Game || Game->Balance->CandidateVersion.IsEmpty())return;
    const auto S=Stats();QueenClock=S.QueenEnchantInterval;if(Kind==EDefenseKind::MudSprinkler && S.VortexInterval>0)VortexClock=S.VortexInterval;
    if(Kind==EDefenseKind::Beehive && Branch==1){
        HealingCharges=FMath::Clamp(HealingCharges,1,S.HealingCapacity);
        const float OldPeriod=Spec().Stats(Level-1,Branch).HealingPeriod;RoyalHealClock=S.HealingPeriod*FMath::Clamp(RoyalHealClock/FMath::Max(.01f,OldPeriod),0.f,1.f);
        if(Level>=4){NectarCharges=FMath::Min(S.NectarCapacity,NectarCharges+1);NectarClock=S.NectarPeriod;}
    }
}
void APigstyDefense::ApplyRateSupport(float Duration,float Bonus,uint32 Source)
{
    if(!Health->IsAlive() || (Kind!=EDefenseKind::CornLauncher && Kind!=EDefenseKind::PumpkinMortar && !(Kind==EDefenseKind::Beehive && Branch==2)))return;
    if(RageRemaining<=0 || Bonus>=RageRateBonus){RageRateBonus=Bonus;RageSource=Source;}
    RageDamageBonus=0;RageRemaining=FMath::Max(RageRemaining,Duration);
    Game->FX(TEXT("Aura"),GetActorLocation()+FVector(0,0,9),FLinearColor(1,.75f,.2f,.35f),1.3f,this);
}
void APigstyDefense::UpdateCandidateSupport(float Delta)
{
    if(Kind!=EDefenseKind::Beehive || Level<3 || !Health->IsAlive() || Delta<=0)return;
    const auto S=Stats();
    if(Branch==2){if(Level>=4){QueenClock-=Delta;if(QueenClock<=0){QueenClock+=S.QueenEnchantInterval;RoyalChargeRemaining=10;Game->FX(TEXT("Upgrade"),GetActorLocation()+FVector(0,0,130),FLinearColor(.6f,.15f,1,.5f),1,this);}}return;}
    if(HealingCharges<S.HealingCapacity){RoyalHealClock-=Delta;while(RoyalHealClock<=0 && HealingCharges<S.HealingCapacity){++HealingCharges;RoyalHealClock+=S.HealingPeriod;}}else RoyalHealClock=S.HealingPeriod;
    StoredHealClock=FMath::Max(0.f,StoredHealClock-Delta);
    if(HealingCharges>0 && StoredHealClock<=0){APigstyDefense* Best=nullptr;float Lowest=MAX_flt,RatioTie=2;
        for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<=FMath::Square(S.HealingRange)){
            const float Ratio=D->Health->Current/D->Health->Maximum;const float Survival=D->PredictedSurvival();const float Danger=Survival<3 ? Survival-100000 : Level>=4 && D->HasHolyControl() ? (D->HasHolyControl(true) ? -10000.f : -5000.f)-D->RecentDPS() : Survival;if((Ratio<1 || D->BurnRemaining>0 || (Level>=4 && D->HasHolyControl())) && (Danger<Lowest || (Danger==Lowest && Ratio<RatioTie))){Best=D;Lowest=Danger;RatioTie=Ratio;}}
        if(Best)if(auto* Bottle=GetWorld()->SpawnActor<APigstyHealingBottle>()){--HealingCharges;StoredHealClock=2;Bottle->Configure(Game,this,Best,S.HealFraction);}
    }
    if(S.NectarCapacity>0){if(NectarCharges<S.NectarCapacity){NectarClock-=Delta;while(NectarClock<=0 && NectarCharges<S.NectarCapacity){++NectarCharges;NectarClock+=S.NectarPeriod;}}else NectarClock=S.NectarPeriod;
        NectarScanClock-=Delta;if(NectarScanClock<=0){NectarScanClock=.1f;auto Targets=Game->Defenses;Targets.StableSort([](const APigstyDefense& A,const APigstyDefense& B){auto Score=[](const APigstyDefense& D){const float T=D.PredictedSurvival();return T<3 ? T-100000 : D.HasHolyControl() ? (D.HasHolyControl(true) ? -10000.f : -5000.f)-D.RecentDPS() : D.Health->Current/D.Health->Maximum;};return Score(A)<Score(B);});for(APigstyDefense* D:Targets)if(D && D->Health->IsAlive())Game->TryNectarHealing(D);}
    }
    if(S.SupportTargets>0){AllySupportClock-=Delta;if(AllySupportClock<=0){AllySupportClock+=S.SupportInterval;TArray<APigstyDefense*> Pool;
        for(APigstyDefense* D:Game->Defenses)if(D && D!=this && D->Health->IsAlive() && (D->Kind==EDefenseKind::CornLauncher || D->Kind==EDefenseKind::PumpkinMortar || (D->Kind==EDefenseKind::Beehive && D->Branch==2)) && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<=FMath::Square(S.SupportRange) && Game->FindTarget(D->GetActorLocation(),D->Range(),D->Priority))Pool.Add(D);
        Pool.StableSort([](const APigstyDefense& A,const APigstyDefense& B){return A.RageRemaining<B.RageRemaining;});
        for(int I=0;I<FMath::Min(S.SupportTargets,Pool.Num());++I){Pool[I]->ApplyRateSupport(S.SupportDuration,S.SupportRateBonus,PigstyTelemetry::Context(this).Source);Game->FX(TEXT("Link"),GetActorLocation()+FVector(0,0,100),FLinearColor(1,.75f,.2f,.35f),.65f,nullptr,Pool[I]->GetActorLocation()+FVector(0,0,100));}
    }}
}
bool APigstyGameMode::TryNectarHealing(APigstyDefense* Target,float IncomingDamage)
{
    if(!Balance || Balance->CandidateVersion.IsEmpty() || !Target || !Target->Health->IsAlive() || GetWorld()->IsPaused() || State()->Phase!=EPigstyPhase::WaveActive || Target->NectarLockUntil>GetWorld()->GetTimeSeconds())return false;
    const float Pending=Target->Health->Current-IncomingDamage;
    APigstyDefense* Best=nullptr;float BestHeal=-1,BestDistance=MAX_flt;
    for(APigstyDefense* D:Defenses)if(D && D->Health->IsAlive() && D->Kind==EDefenseKind::Beehive && D->Branch==1 && D->Level>=4 && D->NectarCharges>0){const auto S=D->Stats();const float Dist=FVector::DistSquared2D(D->GetActorLocation(),Target->GetActorLocation());
        if((Pending/Target->Health->Maximum>S.NectarThreshold && !Target->HasHolyControl()) || Dist>FMath::Square(S.HealingRange))continue;
        const float Heal=FMath::Min(Target->Health->Maximum-Pending,D->HealAmountFor(Target,true)*Target->FriendlyHealingFactor());
        if(Pending+Heal<=0)continue;
        if(Heal>BestHeal || (FMath::IsNearlyEqual(Heal,BestHeal) && Dist<BestDistance)){Best=D;BestHeal=Heal;BestDistance=Dist;}}
    if(!Best)return false;--Best->NectarCharges;Target->NectarLockUntil=GetWorld()->GetTimeSeconds()+4;
    if(Recorder)Recorder->Event(TEXT("nectar"),Recorder->Register(Best),Best->Stats().NectarFraction,Target);
    if(IncomingDamage<=0)return ApplyHiveHealing(Target,Best->HealAmountFor(Target,true),Best,nullptr,TEXT("Nectar"));
    // Commit damage + one heal atomically, retaining the full overkill debt. No resurrection.
    const uint32 Source=PigstyTelemetry::Context(Best).Source;const bool Saved=Pending<=0;
    Target->Health->Current=FMath::Min(Target->Health->Maximum,Pending+BestHeal);
    const bool HolyClean=Target->CleanseHoly(Best);const bool Cleansed=Target->BurnRemaining>0 || HolyClean;Target->BurnRemaining=Target->BurnDPS=0;Target->BeginHiveRegen(Best->HealAmountFor(Target,true)*Target->FriendlyHealingFactor()*.5f,Best);
    if(Recorder){Recorder->Healing(Target->Health,BestHeal,BestHeal,Source,TEXT("Nectar"));if(Saved)Recorder->Event(TEXT("nectar_saved"),Source,BestHeal,Target);if(Cleansed)Recorder->Event(TEXT("cleanse"),Source,1,Target);}
    if(PigstyAudit::Enabled())PigstyAudit::Healing(Target->Health,BestHeal,BestHeal);
    FX(TEXT("EmergencyNectar"),Target->GetActorLocation(),FLinearColor(1,.75f,.2f,.4f),1,Target);HealingFX(Target,BestHeal,false,Best,1.3f);FX(TEXT("Cleanse"),Target->GetActorLocation()+FVector(0,0,18),FLinearColor(1,.76f,.26f,.4f),1.15f,Target);return true;
}

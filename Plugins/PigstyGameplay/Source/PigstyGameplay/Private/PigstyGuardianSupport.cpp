#include "PigstyWorld.h"
#include "Engine/World.h"

APigstyDefense* APigstyInvader::TauntTarget() const
{
    auto* T=TauntedBy.Get();
    return TauntRemaining>0 && T && T->Health->IsAlive() && Tier<=T->Level && FVector::DistSquared2D(GetActorLocation(),T->GetActorLocation())<=FMath::Square(T->Range()+150) ? T : nullptr;
}
bool APigstyDefense::SpendGuardDurability(float Cost)
{
    if(!Health->IsAlive() || Cost<=0)return false;
    // The action has already resolved. Its last use is allowed to break the guardian.
    ReflectionRefundPool+=FMath::Min(Cost,Health->Current);
    if(auto* R=PigstyTelemetry::Get(this))R->Add(R->Register(this),EPigstyMetric::GuardCost,FMath::Min(Cost,Health->Current));Health->ApplyDamage(Cost);return Health->IsAlive();
}
void APigstyDefense::UpdateScarecrow(float Delta)
{
    if(Delta<=0 || GetWorld()->IsPaused())return;
    ReflectionHealCooldown=FMath::Max(0.f,ReflectionHealCooldown-Delta);if(Health->Current>=Health->Maximum-.01f)ReflectionRefundPool=0;
    InterceptCooldown=FMath::Max(0.f,InterceptCooldown-Delta);GuardFeedbackRemaining=FMath::Max(0.f,GuardFeedbackRemaining-Delta);
    if(!Game || !Health->IsAlive() || Game->State()->Phase!=EPigstyPhase::WaveActive)return;
    TauntClock-=Delta;if(TauntClock>0)return;TauntClock=Stats().Interval;
    TArray<APigstyInvader*> Targets;
    for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && E->Tier<=Level && FVector::DistSquared2D(GetActorLocation(),E->GetActorLocation())<=FMath::Square(Range()))Targets.Add(E);
    Targets.Sort([&](const APigstyInvader& A,const APigstyInvader& B){const float DA=FVector::DistSquared2D(A.GetActorLocation(),GetActorLocation()),DB=FVector::DistSquared2D(B.GetActorLocation(),GetActorLocation());return DA==DB ? A.SpawnOrder<B.SpawnOrder : DA<DB;});
    int Count=0;for(APigstyInvader* E:Targets){if(Count>=Stats().Targets)break;
        auto* Other=E->TauntTarget();if(Other && Other!=this && FVector::DistSquared2D(Other->GetActorLocation(),E->GetActorLocation())<FVector::DistSquared2D(GetActorLocation(),E->GetActorLocation()))continue;
        E->TauntedBy=this;E->TauntRemaining=Stats().TauntDuration;
        if(E->Kind==EInvaderKind::Saboteur && E->FireWindupRemaining>0 && FVector::DistSquared2D(GetActorLocation(),E->GetActorLocation())<=FMath::Square(E->Spec().FireRange)){E->FireTarget=this;E->FireExtraTargets.Empty();}
        ++Count;
    }
    if(Count){FireKick=1;Game->FX(TEXT("TauntPulse"),GetActorLocation()+FVector(0,0,10),FLinearColor(1,.58f,.16f,.5f),Range()/100,this);SpendGuardDurability(Count*8.f);}
}
int32 APigstyDefense::ResolveGuardProjectile(float Damage,bool CanReflect)
{
    if(!Game || !Health->IsAlive() || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive || InterceptCooldown>0 || Kind!=EDefenseKind::Scarecrow)return 0;
    ++GuardRollCount;const float Roll=SupportRandom.FRand();const auto S=Stats();
    if(Roll>=S.BlockChance)return 0;
    const int Result=CanReflect && Roll<S.ReflectChance ? 2 : 1;
    ++GuardBlockCount;InterceptCooldown=S.GuardInterval;GuardFeedback=Result;GuardFeedbackRemaining=1.2f;FireKick=1;
    Game->FX(Result==2 ? TEXT("GuardReflect") : TEXT("GuardBlock"),GetActorLocation()+FVector(0,0,130),Result==2 ? FLinearColor(.28f,.7f,1,.6f) : FLinearColor(1,.8f,.3f,.55f),1,this);
    Game->PlaySound(TEXT("launch"),.16f);
    SpendGuardDurability(FMath::Max(12.f,Damage*.5f)*(Result==2 ? 1.5f : 1));return Result;
}
int32 APigstyGameMode::TryInterceptProjectile(FVector Position,AActor* Victim,APigstyInvader* Source,float Damage,APigstyDefense*& Guard)
{
    Guard=nullptr;if(!IsValid(Victim))return 0;float Best=MAX_flt;
    // Protection belongs to the victim's position, independently of the flight path.
    for(APigstyDefense* D:Defenses)if(D && D->Kind==EDefenseKind::Scarecrow && D->Health->IsAlive() && D->InterceptCooldown<=0){
        const float Distance=FVector::DistSquared2D(Victim->GetActorLocation(),D->GetActorLocation());
        if(Distance<=FMath::Square(D->Stats().ProtectionRange) && (Distance<Best || (Distance==Best && Guard && D->Cell.X*24+D->Cell.Y<Guard->Cell.X*24+Guard->Cell.Y))){Best=Distance;Guard=D;}
    }
    if(!Guard)return 0;
    const FVector Origin=Guard->GetActorLocation()+FVector(0,0,130);
    const int Result=Guard->ResolveGuardProjectile(Damage,Source && Source->IsAlive());
    if(Result){if(Recorder)Recorder->Add(Recorder->Register(Guard),EPigstyMetric::Blocked,Damage);Guard->LastGuardedTarget=Victim;
        if(auto* HP=Victim->FindComponentByClass<UPigstyHealth>())HP->GuardedUntil=GetWorld()->GetTimeSeconds()+1.2f;
        const FLinearColor Color=Result==2 ? FLinearColor(.32f,.7f,1,.7f) : FLinearColor(.3f,.85f,.95f,.7f);
        const FVector Incoming=(Source ? Source->GetActorLocation()-Victim->GetActorLocation() : Position-Victim->GetActorLocation()).GetSafeNormal2D();
        const FVector ShieldGoal=Victim->GetActorLocation()+Incoming*65+FVector(0,0,100);
        FX(Result==2 ? TEXT("GuardShieldMirror") : TEXT("GuardShieldThrow"),Origin+Guard->GetActorRightVector()*45,Color,1,nullptr,ShieldGoal,Victim);
        if(bSmoke)UE_LOG(LogTemp,Display,TEXT("PIGSTY_GUARD result=%d victim=%s distance=%.0f radius=%.0f guard_hp=%.1f rolls=%d blocked=%d"),Result,*Victim->GetName(),FMath::Sqrt(Best),Guard->Stats().ProtectionRange,Guard->Health->Current,Guard->GuardRollCount,Guard->GuardBlockCount);
    }
    return Result;
}
void APigstyDefense::RewardReflection()
{
    if(!Game || !Health->IsAlive() || Kind!=EDefenseKind::Scarecrow || Level!=4 || Branch!=2)return;
    const bool Candidate=!Game->Balance->CandidateVersion.IsEmpty();
    if(Candidate && ReflectionHealCooldown>0)return;
    const float Amount=Candidate ? FMath::Min(Health->Maximum*.15f,ReflectionRefundPool*.75f) : Health->Maximum*.3f;
    const float Restored=Health->HealFrom(Amount,PigstyTelemetry::Context(this).Source);
    if(Candidate && Restored>0){ReflectionRefundPool=0;ReflectionHealCooldown=4;}
    if(Restored>0)Game->HealingFX(this,Restored,false,nullptr,1.3f);
}
void APigstyDefense::BeginHiveRegen(float Amount,APigstyDefense* Source)
{
    if(Amount<=0 || !Health->IsAlive())return;
    if(!Game->Balance->CandidateVersion.IsEmpty()){const uint32 ID=PigstyTelemetry::Context(Source).Source;auto* Old=HiveRegenEffects.FindByPredicate([&](const FPigstyHiveRegen& E){return E.Source==ID;});const float Rate=Amount/PigstyRules::HiveRegenDuration;if(!Old)HiveRegenEffects.Add({Rate,PigstyRules::HiveRegenDuration,ID});else if(Rate>=Old->Rate || Old->Remaining<=0){Old->Rate=Rate;Old->Remaining=PigstyRules::HiveRegenDuration;}HiveRegenRemaining=PigstyRules::HiveRegenDuration;return;}
    if(Amount/PigstyRules::HiveRegenDuration>=HiveRegenRate || HiveRegenRemaining<=0)HiveRegenSourceID=PigstyTelemetry::Context(Source).Source;
    HiveRegenRate=FMath::Max(HiveRegenRate,Amount/PigstyRules::HiveRegenDuration);
    HiveRegenRemaining=PigstyRules::HiveRegenDuration;HiveRegenSource=Source;
}
void APigstyDefense::UpdateHiveRegen(float Delta)
{
    if(!Game || !Health->IsAlive() || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive || HiveRegenRemaining<=0 || Delta<=0)return;
    if(!Game->Balance->CandidateVersion.IsEmpty()){
        float Left=Delta;while(Left>.00001f && !HiveRegenEffects.IsEmpty()){
            float Step=Left;const FPigstyHiveRegen* Best=nullptr;
            for(const auto& E:HiveRegenEffects){Step=FMath::Min(Step,E.Remaining);if(!Best || E.Rate>Best->Rate || (E.Rate==Best->Rate && E.Source<Best->Source))Best=&E;}
            const float Restored=Health->HealFrom(Best->Rate*Step,Best->Source,TEXT("Regen"));HiveRegenFXClock-=Step;
            if(Restored>0 && HiveRegenFXClock<=0){HiveRegenFXClock=1.3f;Game->HealingFX(this,Restored,true,nullptr,.8f);}
            for(auto& E:HiveRegenEffects)E.Remaining-=Step;Left-=Step;HiveRegenEffects.RemoveAll([](const FPigstyHiveRegen& E){return E.Remaining<=.00001f;});
        }
        HiveRegenRate=HiveRegenRemaining=0;for(const auto& E:HiveRegenEffects){HiveRegenRate=FMath::Max(HiveRegenRate,E.Rate);HiveRegenRemaining=FMath::Max(HiveRegenRemaining,E.Remaining);}return;
    }
    const float Step=FMath::Min(Delta,HiveRegenRemaining);HiveRegenRemaining=FMath::Max(0.f,HiveRegenRemaining-Step);
    const float Restored=Health->HealFrom(HiveRegenRate*Step,HiveRegenSourceID,TEXT("Regen"));HiveRegenFXClock-=Delta;
    if(Restored>0 && HiveRegenFXClock<=0){HiveRegenFXClock=1.3f;Game->HealingFX(this,Restored,true,nullptr,.8f);}
    if(HiveRegenRemaining<=0)HiveRegenRate=0;
}
bool APigstyGameMode::ApplyHiveHealing(APigstyDefense* Target,float Amount,APigstyDefense* Source,AActor* VisualSource,FName Reason)
{
    if(!Target || !Target->Health->IsAlive() || Amount<=0 || !IsPlayable() || GetWorld()->IsPaused())return false;
    Amount*=Target->FriendlyHealingFactor();
    const bool HolyClean=Source && Source->Level>=4 && Source->Branch==1 && Target->CleanseHoly(Source);
    const bool Cleansed=Target->BurnRemaining>0 || HolyClean;
    if(!Cleansed && Target->Health->Current>=Target->Health->Maximum)return false;
    Target->BurnRemaining=Target->BurnDPS=0;
    const float Restored=Target->Health->HealFrom(Amount,PigstyTelemetry::Context(Source).Source,Reason.IsNone() ? FName(TEXT("Hive")) : Reason);Target->BeginHiveRegen(Amount*.5f,Source);
    if(Restored>0)HealingFX(Target,Restored,false,VisualSource ? VisualSource : Source,1.2f);
    if(Cleansed && Recorder)Recorder->Event(TEXT("cleanse"),Recorder->Register(Source),1,Target);
    if(Cleansed)FX(TEXT("Cleanse"),Target->GetActorLocation()+FVector(0,0,12),FLinearColor(.35f,.9f,.82f,.45f),1.4f,Target);
    return true;
}
bool APigstyGameMode::ResolveHiveBottle(APigstyDefense* Source,APigstyDefense* Target,float Fraction,float Flat)
{
    if(!Target || !Target->Health->IsAlive())return false;
    bool Used=ApplyHiveHealing(Target,(Flat+Target->Health->Maximum*Fraction),Source);
    const auto Nearby=Defenses;
    for(APigstyDefense* D:Nearby)if(D && D!=Target && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),Target->GetActorLocation())<=FMath::Square(PigstyRules::HiveSplashRange))Used|=ApplyHiveHealing(D,(Flat+D->Health->Maximum*Fraction)*.5f,Source,Target);
    if(Used)FX(TEXT("HiveSplash"),Target->GetActorLocation()+FVector(0,0,10),FLinearColor(.22f,.9f,.5f,.4f),PigstyRules::HiveSplashRange/50);
    return Used;
}

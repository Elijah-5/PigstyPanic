#include "PigstyWorld.h"
#include "PigstyBalanceAudit.h"
#include "Engine/World.h"

void APigstyInvader::RefreshVenom()
{
    StingDPS=HealCut=Vulnerability=StingRemaining=VulnerabilityRemaining=0;
    for(const auto& V:Venoms)if(V.Remaining>0){StingDPS=FMath::Max(StingDPS,V.DPS);HealCut=FMath::Max(HealCut,FMath::Min(.75f,V.Cut));Vulnerability=FMath::Max(Vulnerability,V.Vulnerable);StingRemaining=FMath::Max(StingRemaining,V.Remaining);}
    VenomSource=VulnerableSource=HealCutSource=0;
    for(const auto& V:Venoms)if(V.Remaining>0){if(V.DPS==StingDPS && !VenomSource)VenomSource=V.Source;if(V.Vulnerable==Vulnerability && !VulnerableSource)VulnerableSource=V.Source;if(FMath::Min(.75f,V.Cut)==HealCut && !HealCutSource)HealCutSource=V.Source;}
    for(const auto& V:Venoms)if(V.Remaining>0 && V.Vulnerable>0 && FMath::IsNearlyEqual(V.Vulnerable,Vulnerability))VulnerabilityRemaining=FMath::Max(VulnerabilityRemaining,V.Remaining);
}
void APigstyInvader::ApplySting(float DPS,float Reduction,float Duration,float Vulnerable,uint32 Source)
{
    if(!IsAlive() || DPS<=0 || Duration<=0)return;
    const float Before=Vulnerability;const float Cut=FMath::Clamp(Reduction,0.f,.75f),Amp=FMath::Max(0.f,Vulnerable);
    auto* Existing=Venoms.FindByPredicate([&](const FPigstyVenomState& S){return FMath::IsNearlyEqual(S.DPS,DPS) && FMath::IsNearlyEqual(S.Cut,Cut) && FMath::IsNearlyEqual(S.Vulnerable,Amp);});
    if(Existing){if(Duration>Existing->Remaining+.0001f || (FMath::IsNearlyEqual(Duration,Existing->Remaining) && Source && (!Existing->Source || Source<Existing->Source)))Existing->Source=Source;Existing->Remaining=FMath::Max(Existing->Remaining,Duration);}else Venoms.Add({DPS,Cut,Amp,Duration,Source});RefreshVenom();
    if(Game && Vulnerability>Before+.001f)Game->FX(TEXT("VenomMarked"),GetActorLocation()+FVector(0,0,65),FLinearColor(.65f,.25f,1,.6f),.7f,this);
}
void APigstyInvader::ApplyBeeHit(float DPS,float Reduction,float Duration,float Vulnerable,int32 ImmediateTicks,float ExtraDamage,const FPigstyCombatContext& Context)
{
    if(!IsAlive())return;ApplySting(DPS,Reduction,Duration,Vulnerable,Context.Source);for(auto& V:Venoms)if(V.Source==Context.Source && FMath::IsNearlyEqual(V.DPS,DPS)){V.Snapshot=Context;V.Snapshot.RateFactor=1;}
    if(ImmediateTicks>0 || ExtraDamage>0)ReceiveDamage(DPS*ImmediateTicks+ExtraDamage,EPigstyDamage::Sting,false,false,Context.Attack,Context);
}
void APigstyInvader::ApplySlow(float Multiplier,float Duration,AActor* Source)
{
    if(!IsAlive() || Duration<=0 || Multiplier<0 || Multiplier>1)return;
    const uint32 Key=Source ? Source->GetUniqueID() : 10000000+FMath::RoundToInt(Multiplier*10000);
    auto* Existing=Slows.FindByPredicate([&](const FPigstySlowState& S){return S.Key==Key;});
    if(Existing){Existing->Multiplier=Multiplier;Existing->Remaining=Duration;}else Slows.Add({Source,Multiplier,Duration,Key,PigstyTelemetry::Context(Cast<APigstyDefense>(Source)).Source});
    SlowMultiplier=RootRemaining>0 ? 0 : 1;SlowRemaining=0;for(const auto& S:Slows){SlowMultiplier*=S.Multiplier;SlowRemaining=FMath::Max(SlowRemaining,S.Remaining);}
}
void APigstyInvader::AdvanceStatuses(float Delta)
{
    if(auto* R=PigstyTelemetry::Get(this))R->Control(this,Delta);
    for(auto& V:Briars)V.Remaining-=Delta;Briars.RemoveAll([](const FPigstyBriarState& V){return V.Remaining<=0;});RefreshBriar();
    for(auto& V:FatigueStacks)V.Remaining-=Delta;FatigueStacks.RemoveAll([](const FPigstyFatigueState& V){return V.Remaining<=0;});
    TauntRemaining=FMath::Max(0.f,TauntRemaining-Delta);
    RootRemaining=FMath::Max(0.f,RootRemaining-Delta);VortexImmuneRemaining=FMath::Max(0.f,VortexImmuneRemaining-Delta);
    for(auto& S:Slows)S.Remaining-=Delta;Slows.RemoveAll([](const FPigstySlowState& S){return S.Remaining<=0;});
    SlowMultiplier=RootRemaining>0 ? 0 : 1;SlowRemaining=0;for(const auto& S:Slows){SlowMultiplier*=S.Multiplier;SlowRemaining=FMath::Max(SlowRemaining,S.Remaining);}
    if(Venoms.IsEmpty())PoisonMechanicClock=0;
    float Left=Delta;while(Left>.00001f && !Venoms.IsEmpty() && IsAlive()){
        float Step=Left;for(const auto& V:Venoms)Step=FMath::Min(Step,V.Remaining);
        if(Step>.000001f && StingDPS>0){FPigstyCombatContext C;for(const auto& V:Venoms)if(V.Source==VenomSource && V.DPS==StingDPS){C=V.Snapshot;break;}C.Source=VenomSource;C.Style=EPigstyHitStyle::Poison;C.Periodic=true;ReceiveDamage(StingDPS*Step,EPigstyDamage::Sting,false,true,0,C);PoisonMechanicClock+=Step;while(PoisonMechanicClock>=1 && IsAlive()){PoisonMechanicClock-=1;const int BeforeSeal=HolyDurability;MechanicHit(EPigstyDamage::Sting);if(auto* R=PigstyTelemetry::Get(this)){const int Removed=FMath::Max(0,BeforeSeal-HolyDurability);R->Add(VenomSource,EPigstyMetric::Mechanic,Removed);if(Removed>0)R->Event(TEXT("poison_mechanic"),VenomSource,Removed,this);}}}
        for(auto& V:Venoms)V.Remaining-=Step;Left-=Step;Venoms.RemoveAll([](const FPigstyVenomState& V){return V.Remaining<=.00001f;});RefreshVenom();
    }
}
bool APigstyInvader::CanStrike(AActor* Target) const
{
    if(!Target)return false;const bool Wall=Cast<APigstyDefense>(Target)!=nullptr;const FVector Extent=Wall ? FVector(90,90,0) : Target->GetComponentsBoundingBox(true).GetExtent();const FVector Offset=GetActorLocation()-Target->GetActorLocation();
    const float DX=FMath::Max(0.f,FMath::Abs(Offset.X)-Extent.X),DY=FMath::Max(0.f,FMath::Abs(Offset.Y)-Extent.Y);
    if(DX*DX+DY*DY>FMath::Square(Spec().AttackRange))return false;
    if(auto* D=Cast<APigstyDefense>(Target))if(D->Kind==EDefenseKind::Scarecrow && D==TauntTarget())return true;
    if(Wall)return ContactTarget.Get()==Target && bWallContact && (IsBoss() || IsRanged() || (bMeleeAuthorized && MeleeWall.Get()==Target));
    return Kind==EInvaderKind::Slinger || (ContactTarget.Get()==Target && ContactSlot!=INDEX_NONE && FVector::DistSquared2D(GetActorLocation(),ContactGoal)<FMath::Square(50.f));
}
void APigstyDefense::ApplyRage(float Duration,float RateBonus,uint32 Source)
{
    RageDamageBonus=.35f;
    if(!Health->IsAlive() || (Kind!=EDefenseKind::CornLauncher && Kind!=EDefenseKind::PumpkinMortar && Kind!=EDefenseKind::Beehive))return;
    if(RageRemaining<=0 || RateBonus>RageRateBonus)RageSource=Source;
    if(RageRemaining<=0)RageRateBonus=RateBonus;else RageRateBonus=FMath::Max(RageRateBonus,RateBonus);
    RageRemaining=FMath::Max(RageRemaining,Duration);Game->FX(TEXT("Aura"),GetActorLocation()+FVector(0,0,9),FLinearColor(1,.4f,.15f,.55f),1.8f,this);
}
bool APigstyDefense::Evolve(FVector Builder,FString& Error)
{
    Error.Empty();if((Kind!=EDefenseKind::Beehive && Kind!=EDefenseKind::PumpkinMortar && Kind!=EDefenseKind::Scarecrow && Kind!=EDefenseKind::HayBarricade && Kind!=EDefenseKind::CornLauncher) || (Level!=3 && Level!=4) || EvolutionPrice()<=0){Error=TEXT("Only an eligible specialty can evolve");return false;}
    if(!Game->IsPlayable() || GetWorld()->IsPaused() || !Health->IsAlive()){Error=TEXT("Cannot evolve now");return false;}
    if(FVector::DistSquared2D(Builder,GetActorLocation())>FMath::Square(Game->Balance->BuildRange)){Error=TEXT("Move closer");return false;}
    if(Game->UnlockedLevel()<EvolutionUnlock()){Error=FString::Printf(TEXT("Clear L%d"),EvolutionUnlock()-1);return false;}
    const int32 Price=EvolutionPrice();
    if(!Game->State()->TrySpendCorn(Price)){Error=TEXT("Not enough corn");return false;}
    ++Level;Investment+=Price;Health->Initialize(Stats().Health);RepairCooldown=0;if(Game->Balance->CandidateVersion.IsEmpty()){QueenClock=Level>=5 ? 3 : 8;RoyalHealClock=20;HealingCharges=Kind==EDefenseKind::Beehive && Branch==1 ? 1 : 0;}else ResetSupportAfterUpgrade(true);if(auto* R=PigstyTelemetry::Get(this))R->Stage(this,TEXT("evolve"));RefreshStyle();Game->FX(TEXT("Upgrade"),GetActorLocation()+FVector(0,0,100),FLinearColor(1,.7f,.2f),3,this);Game->PlaySound(TEXT("upgrade"));return true;
}
void APigstyDefense::UpdateRoyalSupport(float Delta)
{
    if(!Game->Balance->CandidateVersion.IsEmpty()){UpdateCandidateSupport(Delta);return;}
    if(Level<4 || Kind!=EDefenseKind::Beehive || Game->State()->Phase!=EPigstyPhase::WaveActive)return;
    TArray<APigstyDefense*> Wounded,Attackers;
    for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<=FMath::Square(Branch==1 ? PigstyRules::HiveHealingRange : 800.f)){
        if(D->Health->Current<D->Health->Maximum || D->BurnRemaining>0)Wounded.Add(D);
        if(D->Kind==EDefenseKind::CornLauncher || D->Kind==EDefenseKind::PumpkinMortar || D->Kind==EDefenseKind::Beehive)Attackers.Add(D);
    }
    if(Branch==1){
        if(HealingCharges<3){RoyalHealClock-=Delta;while(RoyalHealClock<=0 && HealingCharges<3){++HealingCharges;RoyalHealClock+=20;}}else RoyalHealClock=20;
        StoredHealClock=FMath::Max(0.f,StoredHealClock-Delta);
        if(HealingCharges>0 && StoredHealClock<=0 && !Wounded.IsEmpty()){
            Wounded.Sort([](const APigstyDefense& A,const APigstyDefense& B){return A.Health->Current/A.Health->Maximum<B.Health->Current/B.Health->Maximum;});auto* Target=Wounded[0];if(auto* Bottle=GetWorld()->SpawnActor<APigstyHealingBottle>()){--HealingCharges;StoredHealClock=2;Bottle->Configure(Game,this,Target,Stats().HealFraction);}
        }return;
    }
    if(Kind!=EDefenseKind::Beehive)return;QueenClock=FMath::Max(0.f,QueenClock-Delta);
    if(QueenClock<=0 && !Attackers.IsEmpty()){
        TArray<APigstyDefense*> Fresh;for(auto* D:Attackers)if(D->RageRemaining<=0)Fresh.Add(D);
        const auto& Pool=Fresh.IsEmpty() ? Attackers : Fresh;auto* Target=Pool[SupportRandom.RandRange(0,Pool.Num()-1)];QueenClock=Level>=5 ? 3 : 8;RoyalChargeRemaining=10;Game->FX(TEXT("Upgrade"),GetActorLocation()+FVector(0,0,130),FLinearColor(1,.7f,.15f,.6f),1.2f,this);
        if(FApp::CanEverRender() || PigstyAudit::VisualSupportTiming()){if(auto* Bee=GetWorld()->SpawnActor<APigstyBee>())Bee->ConfigureSupport(Game,this,Target,0,true);}else Target->ApplyRage(6,Level>=5 ? 1.2f : .8f,PigstyTelemetry::Context(this).Source);
    }
}

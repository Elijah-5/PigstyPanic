#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

int32 APigstyInvader::HolyLayers() const {return HolyCapacity>0 ? FMath::DivideAndRoundUp(HolyDurability,HolyCapacity) : 0;}
float APigstyInvader::HealingThreshold() const {return IsBoss() ? PigstyRules::PriestBossSealHealing : Tier==4 ? 240 : 120;}
float APigstyInvader::HealingInterval() const {return HolyDurability>0 ? Tier==4 ? 1.6f : 1.8f : Game->Balance->PriestInterval;}
void APigstyInvader::InitializeElite()
{
    if(Tier<3 || !PigstyRules::HasEliteMechanic(Kind))return;
    if(Kind==EInvaderKind::Priest){HolyLayerMax=IsBoss() ? 5 : Tier==4 ? 3 : 1;HolyCapacity=IsBoss() ? PigstyRules::PriestBossSealCapacity : Tier==4 ? 60 : 45;HolyDurability=0;}
    BossCycle=Kind==EInvaderKind::Farmhand ? 20 : Kind==EInvaderKind::Priest ? 22 : 24;
    BossCharge=Kind==EInvaderKind::Farmhand ? 6 : Kind==EInvaderKind::Heavy ? 14 : Kind==EInvaderKind::Priest ? 10 : 8;
    if(IsBoss()){
        SkillClock=Kind==EInvaderKind::Heavy ? 6 : Kind==EInvaderKind::Farmhand ? 6 : 8;SkillAuxClock=10;
        if(Kind==EInvaderKind::Heavy){Shield=0;MaxShield=0;}
        SetActorScale3D(FVector(Kind==EInvaderKind::Heavy ? 1.55f : 1.45f));
        if(FApp::CanEverRender()){
            for(float S:{-1.f,1.f})PigstyVisual::Part(this,RootComponent,TEXT("Cone"),{-12,S*44,128},{.22f,.24f,.25f},Spec().Color);
            if(Kind==EInvaderKind::Priest){
                for(int I=-1;I<=1;++I)PigstyVisual::Part(this,RootComponent,TEXT("Cube"),{0,float(I*22),float(I==0 ? 187 : 180)},{.12f,.12f,.12f},FLinearColor(1,.72f,.2f),FRotator(0,45,45));
            }
            else PigstyVisual::Part(this,RootComponent,TEXT("Cylinder"),{0,0,162},{.48f,.48f,.065f},FLinearColor(1,.72f,.2f));
        }
    }
}
float APigstyInvader::MechanicResistance() const
{
    if(WardHits>0 && WardRemaining>0)return .3f;
    if(Tier<3)return 0;
    if(Kind==EInvaderKind::Priest)return WeakRemaining>0 ? -.1f : HolyLayerMax>0 ? float(HolyLayers())/HolyLayerMax : 0;
    if(Kind==EInvaderKind::Saboteur && FireExtinguished>0)return -.2f;
    return 0;
}
void APigstyInvader::RecordHealing(float Amount)
{
    if(Amount<=0 || !IsAlive() || Kind!=EInvaderKind::Priest || Tier<3 || WeakRemaining>0)return;
    TotalHealingDone+=Amount;
    if(HolyDurability>0){if(IsBoss())ReviveCharge=FMath::Min(RevivalThreshold(),ReviveCharge+Amount);return;}
    if(!IsBoss() && bHolyTriggered)return;
    HealingCharge=FMath::Min(HealingThreshold(),HealingCharge+Amount);
    if(HealingCharge+KINDA_SMALL_NUMBER<HealingThreshold())return;
    HealingCharge=ReviveCharge=0;HolyDurability=HolyCapacity*HolyLayerMax;bHolyTriggered=true;if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("priest_shield_charged"),0,HolyDurability,this);
    Game->FX(TEXT("HolySeal"),GetActorLocation()+FVector(0,0,10),FLinearColor(1,.7f,.1f,.45f),2,this);Game->PlaySound(TEXT("upgrade"),.25f);
}
void APigstyInvader::InterruptBoss()
{
    Game->ReleaseRevival(this);Game->CancelPortalCall(this);
    if(IsBoss()){SkillWindup=0;Charging=false;SkillTargets.Empty();Game->SkillEvent(TEXT("boss_interrupted"),this);return;}
    if(BossWindup<=0 && BossChannel<=0 && GuardWindup<=0)return;
    BossWindup=BossChannel=GuardWindup=0;BossCharge=BossCycle;ChargeBonusThisCycle=BossCastDamage=0;BossPause=Kind==EInvaderKind::Heavy ? 2 : 1;
    Game->FX(TEXT("ShieldBreak"),GetActorLocation()+FVector(0,0,130),FLinearColor(1,.76f,.3f),1.4f,this);
}
void APigstyInvader::BreakMechanic()
{
    InterruptBoss();
    if(Kind==EInvaderKind::Priest){HolyDurability=0;HealingCharge=ReviveCharge=0;if(IsBoss()){WeakRemaining=8;if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("priest_weak_begin"),0,8,this);}}
    if(Kind==EInvaderKind::Heavy){Shield=0;ShieldCooldown=IsBoss() ? 0 : Game->Balance->GuardCooldown;if(IsBoss()){DomeActive=Charging=false;DomeBindingUntil=Game->BattleTime+12;DomeRemaining=SkillWindup=0;WeakRemaining=3;Game->SkillEvent(TEXT("charge_interrupted"),this);}}
    if(Kind==EInvaderKind::Saboteur){FireExtinguished=Tier>=3 ? 10 : 8;FireWindupRemaining=FirePoseRemaining=0;FireTarget.Reset();MudExposure=0;WetGrace=0;}
    Game->FX(Kind==EInvaderKind::Saboteur ? TEXT("DouseComplete") : Kind==EInvaderKind::Priest ? IsBoss() ? TEXT("WeakBreak") : TEXT("HolyBreak") : TEXT("ShieldBreak"),GetActorLocation()+FVector(0,0,Kind==EInvaderKind::Priest ? 10 : 115),Kind==EInvaderKind::Priest ? FLinearColor(.25f,.65f,1,.5f) : FLinearColor(.3f,.7f,1),2,this);
}
void APigstyInvader::MechanicHit(EPigstyDamage Type,uint64 ID)
{
    if(!IsAlive())return;
    if(WardHits>0 && WardRemaining>0){WardHits=FMath::Max(0,WardHits-(Type==EPigstyDamage::Sting ? 3 : 1));if(WardHits==0)Game->SkillEvent(TEXT("escort_ward_broken"),this);}
    if(HolyDurability<=0)return;
    const int Before=HolyLayers();HolyDurability=FMath::Max(0,HolyDurability-(Type==EPigstyDamage::Sting ? 3 : 1));
    if(HolyLayers()<Before){Game->ReleaseRevival(this);Game->FX(TEXT("HolyBreak"),GetActorLocation()+FVector(0,0,10),FLinearColor(1,.7f,.1f,.4f),.7f,this);}
    if(HolyDurability==0)BreakMechanic();
}
void APigstyInvader::ApplyMudExposure(float Amount)
{
    if(Kind!=EInvaderKind::Saboteur || !IsAlive() || Amount<=0 || FireExtinguished>0 || WetGrace>0)return;
    MudExposure=FMath::Min(DouseThreshold(),MudExposure+Amount);HolyRecoveryLock=3;
    if(MudExposure>=(DouseThreshold()))BreakMechanic();
}
bool APigstyInvader::HoldsPosition() const
{
    if(Charging)return false;
    if(SkillWindup>0 || SweepWindup>0 || EscortCallWindup>0 || (Kind==EInvaderKind::Priest && HealPose>0 && !Spec().Skill.IsNull()) || WeakRemaining>0 || ReviveWindup>0 || BossWindup>0 || BossChannel>0 || BossPause>0 || GuardWindup>0)return true;
    if(auto* T=TauntTarget())if(CanStrike(T))return true;
    if(Kind!=EInvaderKind::Saboteur)return false;
    if(FireExtinguished>4)return false;
    if(FireWindupRemaining>0 || FirePoseRemaining>0)return true;
    if(Progress<FireAdvanceGoal-3)return false;
    const auto* Target=FindFireTarget();return Target && FVector::DistSquared2D(GetActorLocation(),Target->GetActorLocation())<=FMath::Square(Spec().FireRange-50);
}
void APigstyInvader::EmitRally(bool Royal)
{
    const float Radius=Royal ? 1000 : 700;int N=0;
    for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && !E->IsBoss() && (Royal || E->Lane==Lane) && (FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=FMath::Square(Radius) || (Royal && BannerAllies.ContainsByPredicate([&](const TWeakObjectPtr<APigstyInvader>& W){auto* F=W.Get();return F && F->IsAlive() && F->Lane==E->Lane && FVector::DistSquared2D(F->GetActorLocation(),E->GetActorLocation())<FMath::Square(700.f);})))){
        if(N++>=(Royal ? 10 : Tier==4 ? 6 : 4))break;
        const float Move=Royal ? .5f : Tier==4 ? .35f : .25f,Rate=Royal ? 1.25f : Tier==4 ? 1.2f : 1.15f;
        if(E->RallyRemaining<=0 || (E->RallyMove<=Move && E->RallyRate<=Rate)){E->RallySource=this;E->RallyMove=Move;E->RallyRate=Rate;E->RallyRemaining=Royal ? 7 : Tier==4 ? 5 : 4;}
        Game->FX(TEXT("Aura"),E->GetActorLocation()+FVector(0,0,8),FLinearColor(1,.72f,.2f,.45f),1.1f,E);
    }
}
void APigstyInvader::UpdateElite(float Delta)
{
    if(Delta<=0 || !Game || !IsAlive() || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive)return;
    PortalGrace=FMath::Max(0.f,PortalGrace-Delta);BlessingFlash=FMath::Max(0.f,BlessingFlash-Delta);RevivalGrace=FMath::Max(0.f,RevivalGrace-Delta);RallyRemaining=FMath::Max(0.f,RallyRemaining-Delta);if(!RallySource.IsValid() || !RallySource->IsAlive())RallyRemaining=0;
    if(RallyRemaining<=0){RallyMove=0;RallyRate=1;}
    ThornMechanicClock=FMath::Max(0.f,ThornMechanicClock-Delta);BossPause=FMath::Max(0.f,BossPause-Delta);
    if(Kind==EInvaderKind::Saboteur){
        HolyRecoveryLock=FMath::Max(0.f,HolyRecoveryLock-Delta);WetGrace=FMath::Max(0.f,WetGrace-Delta);
        if(FireExtinguished>0){FireExtinguished=FMath::Max(0.f,FireExtinguished-Delta);if(FireExtinguished==0)WetGrace=3;}
        else if(HolyRecoveryLock<=0)MudExposure=FMath::Max(0.f,MudExposure-15*Delta);
    }
    WardRemaining=FMath::Max(0.f,WardRemaining-Delta);if(WardRemaining==0)WardHits=0;
    RoyalRageRemaining=FMath::Max(0.f,RoyalRageRemaining-Delta);if(RoyalRageRemaining==0)RoyalRageDamage=1;
    if(IsBanner && BannerOwner.IsValid() && BannerOwner->IsAlive()){
        TArray<APigstyInvader*> Allies;for(APigstyInvader* E:Game->Invaders)if(E && E!=this && E->IsAlive() && !E->IsBoss() && E->Lane==Lane && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=640000)Allies.Add(E);
        Allies.Sort([this](const APigstyInvader& A,const APigstyInvader& B){return FVector::DistSquared2D(A.GetActorLocation(),GetActorLocation())<FVector::DistSquared2D(B.GetActorLocation(),GetActorLocation());});
        for(int I=0;I<FMath::Min(6,Allies.Num());++I){auto* E=Allies[I];if(E->RallyRemaining<=0 || E->RallyMove<=.35f){E->RallySource=this;E->RallyMove=.35f;E->RallyRate=1.3f;E->RallyRemaining=2;}}
    }
    if(Tier<3 || !PigstyRules::HasEliteMechanic(Kind))return;
    if(IsBoss()){UpdateBoss20(Delta);return;}
    if(WeakRemaining>0){WeakRemaining=FMath::Max(0.f,WeakRemaining-Delta);if(WeakRemaining==0)if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("priest_weak_end"),0,0,this);return;}
    HolyRecoveryLock=FMath::Max(0.f,HolyRecoveryLock-Delta);WetGrace=FMath::Max(0.f,WetGrace-Delta);
    if(Kind==EInvaderKind::Priest && IsBoss()){
        if(ReviveWindup>0){ReviveWindup=FMath::Max(0.f,ReviveWindup-Delta);if(ReviveWindup==0)Game->CompleteRevival(this);}
        else if(ReviveCharge>=RevivalThreshold() && HolyDurability>0 && BossWindup<=0)Game->BeginRevival(this);
    }
    auto* Wall=Game->FirstBlocker(Lane,Progress,Column);
    if(Kind==EInvaderKind::Heavy && !IsBoss()){
        GuardClock-=Delta;
        if(GuardWindup>0){GuardWindup=FMath::Max(0.f,GuardWindup-Delta);if(GuardWindup==0 && Wall && Wall->Health->IsAlive() && CanStrike(Wall)){const float Old=Shield;Shield=FMath::Max(0.f,Shield-Old*(Tier==4 ? .4f : .25f));Wall->ReceiveMeleeHit(this,FMath::Min(Tier==4 ? 110.f : 80.f,(Tier==4 ? 50 : 35)+Old*(Tier==4 ? .2f : .15f)),false);Game->FX(TEXT("Ring"),Wall->GetActorLocation()+FVector(0,0,20),Spec().Color,2);}}
        else if(GuardClock<=0 && Shield>0 && Wall && CanStrike(Wall)){GuardClock=Tier==4 ? 10 : 12;GuardWindup=Tier==4 ? 2 : 1.5f;}
    }
    if(Kind==EInvaderKind::Farmhand && !IsBoss() && !IsBanner){RallyClock-=Delta;if(RallyClock<=0){RallyClock=Tier==4 ? 10 : 12;EmitRally();}}
    EliteFXClock-=Delta;
    if(EliteFXClock<=0){EliteFXClock=1.2f;
        if(HolyBlessings>0)Game->FX(TEXT("BlessingAura"),GetActorLocation()+FVector(0,0,11),FLinearColor(1,.8f,.9f,.5f),2.0f,this);
        if(HolyDurability>0)Game->FX(TEXT("HolySeal"),GetActorLocation()+FVector(0,0,10),FLinearColor(1,.7f,.1f,.35f),1.4f,this);
        if(Kind==EInvaderKind::Saboteur)Game->FX(FireExtinguished>0 ? TEXT("FireBurn") : TEXT("Aura"),GetActorLocation()+FVector(0,0,FireExtinguished>0 ? 105 : 8),FireExtinguished>0 ? FLinearColor(.35f,.75f,.85f,.4f) : FLinearColor(1,.25f,.06f,.4f),1.1f,this);
    }
    if(!IsBoss())return;
    if(!bBossEngaged){for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<FMath::Square(1200.f)){bBossEngaged=true;break;}if(FVector::DistSquared2D(Game->Sty->GetActorLocation(),GetActorLocation())<FMath::Square(1200.f))bBossEngaged=true;}
    if(!bBossEngaged)return;
    if(Kind==EInvaderKind::Saboteur){OilClock-=Delta;if(OilClock<=0){OilClock=14;Game->LayOil(this);}if(SecondIgnition>0){SecondIgnition=FMath::Max(0.f,SecondIgnition-Delta);if(SecondIgnition==0 && FireExtinguished<=0)Game->IgniteOil(this);}}
    if(BossChannel>0){BossPulse-=Delta;if(BossPulse<=0 && Kind==EInvaderKind::Heavy){BossPulse+=2;const float Hit=GuardHits++<2 ? 160 : 240;if(Wall && CanStrike(Wall)){Wall->ReceiveMeleeHit(this,Hit,false);Game->FX(TEXT("Ring"),Wall->GetActorLocation()+FVector(0,0,20),Spec().Color,3);}else if(!Wall && CanStrike(Game->Sty))Game->Sty->Health->ApplyDamage(Hit);else BossChannel=0;}BossChannel=FMath::Max(0.f,BossChannel-Delta);return;}
    if(BossWindup>0){BossWindup=FMath::Max(0.f,BossWindup-Delta);if(BossWindup==0)FinishBossSkill();return;}
    BossCharge=FMath::Max(0.f,BossCharge-Delta);
    if(BossCharge>0 || ReviveWindup>0 || EscortCallWindup>0 || (Kind==EInvaderKind::Heavy && (Shield<=0 || !Wall || !CanStrike(Wall))) || (Kind==EInvaderKind::Saboteur && FireExtinguished>0))return;
    BossWindupMax=Kind==EInvaderKind::Heavy ? 5 : Kind==EInvaderKind::Priest ? 2 : Kind==EInvaderKind::Farmhand ? 3 : 2;
    BossWindup=BossWindupMax;++FireAttackSerial;BossCastDamage=0;BossCharge=BossCycle;ChargeBonusThisCycle=0;
    Game->FX(TEXT("Upgrade"),GetActorLocation()+FVector(0,0,90),Spec().Color,2,this);Game->PlaySound(TEXT("wave"),.2f);
    if(Kind==EInvaderKind::Saboteur)for(APigstyOil* O:Game->OilPatches)if(O && !O->IsActorBeingDestroyed() && O->Caster.Get()==this)Game->FX(TEXT("FireMark"),O->GetActorLocation()+FVector(0,0,12),FLinearColor(1,.35f,.05f),2,O);
}
void APigstyInvader::FinishBossSkill()
{
    BossPause=.5f;
    if(Kind==EInvaderKind::Farmhand){
        EmitRally(true);
    }
    if(Kind==EInvaderKind::Heavy && Shield>0){Shield=0;ShieldCooldown=12;BossChannel=5;BossPulse=0;GuardHits=0;}
    if(Kind==EInvaderKind::Priest)GrantHolyBlessings();
    if(Kind==EInvaderKind::Saboteur && FireExtinguished<=0){Game->IgniteOil(this);if(Health->Current<Health->Maximum*.5f)SecondIgnition=3;}
}
FString APigstyInvader::MechanicStatus() const
{
    if(IsBoss() && Kind==EInvaderKind::Heavy)return FString::Printf(TEXT("DOME %.0f / %.0f | allies %d / 6\n%s | next %.1fs | heavy shells x3"),Shield,MaxShield,ProtectedCount,Charging ? TEXT("CHARGING") : SkillWindup>0 ? TEXT("BREAK SHIELD TO INTERRUPT") : TEXT("Shared area protection"),SkillClock);
    if(Tier<3 || !PigstyRules::HasEliteMechanic(Kind))return TEXT("");
    if(Kind==EInvaderKind::Priest){
        if(WeakRemaining>0)return FString::Printf(TEXT("WEAK %.1fs | RES -10%% | cannot act"),WeakRemaining);
        if(HolyDurability>0)return FString::Printf(TEXT("SEALS %d/%d | layer %d/%d | RES %.0f%%\n%s"),HolyLayers(),HolyLayerMax,(HolyDurability-1)%HolyCapacity+1,HolyCapacity,MechanicResistance()*100,IsBoss() ? *FString::Printf(TEXT("Revival %.0f/%.0f%s | incoming %.0f%%"),ReviveCharge,RevivalThreshold(),ReviveWindup>0 ? TEXT(" | CASTING") : TEXT(""),100*PigstyRules::ResistanceMultiplier(MechanicResistance())) : TEXT("Faster healing | one use per soul"));
        return !IsBoss() && bHolyTriggered ? TEXT("SEAL SPENT | RES 0%") : FString::Printf(TEXT("HEAL CHARGE %.0f/%.0f | RES 0%%"),HealingCharge,HealingThreshold());
    }
    if(Kind==EInvaderKind::Heavy)return FString::Printf(TEXT("Shared %.0f/%.0f | gap %.1fs\n%s"),Shield,MaxShield,ShieldCooldown,BossChannel>0 ? TEXT("SIEGE: no shared cover") : TEXT("Shield bash spends cover"));
    if(Kind==EInvaderKind::Saboteur)return FireExtinguished>0 ? FString::Printf(TEXT("DOUSED %.1fs | RES -20%%"),FireExtinguished) : FString::Printf(TEXT("FURNACE | douse %.0f/%.0f\n50%% blast RES | counter: mud"),MudExposure,DouseThreshold());
    return TEXT("MARKET CALL | speed on road / haste on contact\nSame calls do not stack");
}

#include "PigstyWorld.h"
#include "PigstyBalanceAudit.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"

int32 APigstyDefense::RepairCost() const
{
    if(!IsBarricade() || !Health->IsAlive() || Health->Current>=Health->Maximum-.01f)return 0;
    const float Rate=Level>=3 ? .75f : Level==2 ? .85f : .9f;
    return FMath::Max(1,FMath::CeilToInt(Investment*Rate*(1-Health->Current/Health->Maximum)));
}
bool APigstyDefense::Repair(FVector Builder,FString& Error)
{
    Error.Empty();
    if(!Game || !Game->IsPlayable() || GetWorld()->IsPaused() || !IsBarricade() || !Health->IsAlive()){Error=TEXT("Cannot repair now");return false;}
    if(RepairCooldown>0){Error=FString::Printf(TEXT("Repair ready in %.1f s"),RepairCooldown);return false;}
    const int32 Cost=RepairCost();if(Cost==0){Error=TEXT("Already at full health");return false;}
    if(FVector::DistSquared2D(Builder,GetActorLocation())>FMath::Square(Game->Balance->BuildRange)){Error=TEXT("Move closer to repair");return false;}
    if(!Game->State()->TrySpendCorn(Cost)){Error=TEXT("Not enough corn");return false;}
    const float Restored=Health->HealFrom(Health->Maximum-Health->Current,0,TEXT("Repair"));if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("repair"),R->Register(this),Cost,this);RepairCooldown=12;ReflectionRefundPool=0;
    // Maintenance spending never raises upgrade investment or the sale refund.
    Game->HealingFX(this,Restored);
    Game->PlaySound(TEXT("upgrade"),.5f);return true;
}
void APigstyDefense::UpdateRepair(float Delta)
{
    if(!Game || !Game->IsPlayable() || GetWorld()->IsPaused() || !IsBarricade() || !Health->IsAlive() || Delta<=0)return;
    RepelCooldown=FMath::Max(0.f,RepelCooldown-Delta);
    RepairCooldown=FMath::Max(0.f,RepairCooldown-Delta);RepairFXClock=FMath::Max(0.f,RepairFXClock-Delta);
    const float CombatPart=FMath::Min(Delta,RecentDamageRemaining);RecentDamageRemaining=FMath::Max(0.f,RecentDamageRemaining-Delta);
    const float Restored=Health->HealFrom(Stats().SelfRepair*(Level>=5 ? Delta : Delta-.5f*CombatPart),PigstyTelemetry::Context(this).Source);
    if(Restored>0 && RepairFXClock<=0){RepairFXClock=1.5f;Game->HealingFX(this,Restored,true);if(Level>=5)Game->FX(TEXT("UpgradeMote"),GetActorLocation()+FVector(0,0,92),Branch==1 ? FLinearColor(.8f,.7f,.2f,.4f) : FLinearColor(.7f,.22f,.12f,.4f),.13f,this);}
}
bool APigstyDefense::Specialize(int32 Choice,FVector Builder,FString& Error)
{
    if(Choice<1 || Choice>2 || Level!=2){Error=TEXT("Upgrade to level 2 first");return false;}
    if(!Game->SpecialtyUnlocked(Kind)){Error=FString::Printf(TEXT("Unlock after level %d"),Spec().SpecialtyUnlockLevel-1);return false;}
    if(!Game->IsPlayable() || GetWorld()->IsPaused() || !Health->IsAlive()){Error=TEXT("Cannot specialize now");return false;}
    if(FVector::DistSquared2D(Builder,GetActorLocation())>FMath::Square(Game->Balance->BuildRange)){Error=TEXT("Move closer");return false;}
    if(!Game->State()->TrySpendCorn(Spec().StagePrice(3,Choice))){Error=TEXT("Not enough corn");return false;}
    const bool WasDamaged=Health->Current<Health->Maximum-.01f;const float Before=Health->Current;
    Level=3;Branch=Choice;Investment+=Spec().StagePrice(3,Choice);Health->Initialize(Stats().Health);RepairCooldown=0;SupportClock=Stats().Interval;ResetSupportAfterUpgrade();RefreshGrowth();RefreshStyle();
    if(WasDamaged)Game->HealingFX(this,Health->Current-Before);
    if(auto* R=PigstyTelemetry::Get(this))R->Stage(this,TEXT("specialize"));
    for(UStaticMeshComponent* P:UpgradeParts)PigstyVisual::Tint(P,Choice==1 ? FLinearColor(1,.65f,.13f) : FLinearColor(.25f,.8f,.85f));
    Game->PlaySound(TEXT("upgrade"));Game->FX(TEXT("Upgrade"),GetActorLocation()+FVector(0,0,70),Spec().Color,2.2f,this);Game->Burst(GetActorLocation()+FVector(0,0,110),Spec().Color,1.5f);return true;
}
bool APigstyDefense::Sell(FString& Error)
{
    if(!Game || Game->State()->Phase!=EPigstyPhase::Preparing || GetWorld()->IsPaused() || !Health->IsAlive() || Investment<=0){Error=TEXT("Sell only between waves");return false;}
    const int32 Refund=FMath::FloorToInt(Investment*.6f);if(auto* R=PigstyTelemetry::Get(this)){R->Stage(this,TEXT("sell"));auto& Row=R->Rows.FindChecked(R->Register(this));Row.Alive=false;Row.Sold=true;}Investment=0;
    Game->Grid->Release(Cell,this);Game->Defenses.Remove(this);Game->State()->AddCorn(Refund);Game->PlaySound(TEXT("collect"));Destroy();return true;
}
bool APigstyInvader::IsProtected() const
{
    const auto* G=Protector.Get();return G && G->IsAlive() && G->Shield>0 && (G->IsBoss() || G->Lane==Lane) && FVector::DistSquared2D(G->GetActorLocation(),GetActorLocation())<=FMath::Square(G->IsBoss() ? 500.f : Game->Balance->GuardRadius);
}
float APigstyInvader::ReceiveDamage(float Amount,EPigstyDamage Type,bool IgnoreArmor,bool Periodic,uint64 AttackID,const FPigstyCombatContext& Context)
{
    if(!IsAlive() || !FMath::IsFinite(Amount) || Amount<=0)return 0;
    const float AuditRequested=Amount;const int BeforeMechanic=HolyDurability;
    bBossEngaged=true;Amount*=(1+DamageTakenBonus())*(FMath::Max(RevivalGrace,PortalGrace)>0 ? .5f : 1.f);LastShieldAbsorbed=0;
    // Shared shield keeps its original finite pool; personal resistance applies to life overflow.
    if(Context.DomeResolved){LastShieldAbsorbed=Context.DomeSpent;Amount*=Context.DomeLifeFraction;}
    else if(IsProtected()){
        auto* G=Protector.Get();LastShieldAbsorbed=FMath::Min(Amount,G->Shield);G->Shield-=LastShieldAbsorbed;Amount-=LastShieldAbsorbed;G->ShieldFlash=ShieldFlash=.6f;
        if(G->IsBoss() && G->DomeActive){Game->DomeSpentTotal+=LastShieldAbsorbed;Game->DomeProtectedTotal+=LastShieldAbsorbed;Game->SkillEvent(TEXT("dome_direct_impact"),G,this,LastShieldAbsorbed);}
        if(G->Shield<=.001f){G->Shield=0;G->BreakMechanic();}
    }
    float R=MechanicResistance();
    if(Type==EPigstyDamage::Splash){if(Kind==EInvaderKind::Heavy)R+=.25f;else if(Kind==EInvaderKind::Saboteur && Tier>=3 && FireExtinguished<=0)R+=.5f;else if(Spec().SplashMultiplier<1)R+=1-Spec().SplashMultiplier;}
    Amount*=PigstyRules::ResistanceMultiplier(R);
    if(Type==EPigstyDamage::Direct && !IgnoreArmor)Amount=FMath::Max(0.f,Amount-Spec().Armor);
    const float Before=Health->Current;if(!Game->ApplyBlessedDamage(this,Amount))Health->ApplyDamage(Amount);const float Lost=FMath::Max(0.f,Before-Health->Current);
    if(IsAlive()){
        if(!Periodic && (Type!=EPigstyDamage::Thorns || ThornMechanicClock<=0)){MechanicHit(Type,AttackID);if(Type==EPigstyDamage::Thorns)ThornMechanicClock=1;}
        if((BossWindup>0 || BossChannel>0 || EscortCallWindup>0) && Lost>0 && !IsBoss()){BossCastDamage+=Lost;if(BossCastDamage>=Health->Maximum*.12f)InterruptBoss();}
    }
    if(PigstyAudit::Enabled())PigstyAudit::Damage(this,AuditRequested,LastShieldAbsorbed,Lost,Type,Periodic);
    if(auto* RecorderPtr=PigstyTelemetry::Get(this)){auto C=Context;C.Periodic=Periodic;RecorderPtr->Damage(this,C,AuditRequested,Lost,LastShieldAbsorbed,FMath::Max(0,BeforeMechanic-HolyDurability),FMath::Max(0.f,Amount-Before));}
    return Lost;
}
void APigstyGameMode::UpdateProtection()
{
    for(APigstyInvader* E:Invaders)if(E){E->Protector.Reset();E->ProtectedCount=0;}
    TArray<APigstyInvader*> Guards;for(APigstyInvader* G:Invaders)if(G && G->IsAlive() && G->Kind==EInvaderKind::Heavy){Guards.Add(G);G->Protector=G;}
    TMap<APigstyInvader*,TArray<APigstyInvader*>> Candidates;
    for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && !(E->IsBoss() && E->Kind==EInvaderKind::Heavy)){
        APigstyInvader* Nearest=nullptr;float Best=MAX_flt;
        for(APigstyInvader* G:Guards)if(G!=E && (!G->IsBoss() || G->DomeActive || BattleTime<G->DomeBindingUntil) && (G->IsBoss() || (E->Kind!=EInvaderKind::Heavy && E->Lane==G->Lane))){
            const float D=FVector::DistSquared2D(E->GetActorLocation(),G->GetActorLocation());const float R=G->IsBoss() ? 500.f : Balance->GuardRadius;
            const float Score=D+(G->IsBoss() ? 0.f : 1.e8f);if(D<=R*R && (Score<Best || (Score==Best && (!Nearest || G->SpawnOrder<Nearest->SpawnOrder)))){Best=Score;Nearest=G;}}
        if(Nearest)Candidates.FindOrAdd(Nearest).Add(E);
    }
    for(auto& Pair:Candidates){auto* G=Pair.Key;Pair.Value.Sort([G](const APigstyInvader& A,const APigstyInvader& B){const float X=FVector::DistSquared2D(A.GetActorLocation(),G->GetActorLocation()),Y=FVector::DistSquared2D(B.GetActorLocation(),G->GetActorLocation());return X==Y ? A.SpawnOrder<B.SpawnOrder : X<Y;});
        for(int I=0;I<FMath::Min(G->IsBoss() ? 6 : 3,Pair.Value.Num());++I){Pair.Value[I]->Protector=G;++G->ProtectedCount;}}
}

APigstyStone::APigstyStone(){PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("StoneRoot")));}
void APigstyStone::Configure(APigstyGameMode* Mode,AActor* Target,float Damage,APigstyInvader* Source)
{
    Game=Mode;Victim=Target;Thrower=Source;Hit=Damage;Start=GetActorLocation();End=Target->GetActorLocation()+FVector(0,0,60);
    PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),FVector::ZeroVector,FVector(.23f),FLinearColor(.46f,.42f,.34f));SetLifeSpan(3);
}
void APigstyStone::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return;if(!Game || Game->State()->Phase!=EPigstyPhase::WaveActive){Destroy();return;}if(bReflected){auto* E=Thrower.Get();if(!E || !E->IsAlive()){Destroy();return;}End=E->GetActorLocation()+FVector(0,0,90);}
    Age+=Delta;const float T=FMath::Min(1.f,Age/.8f);SetActorLocation(FMath::Lerp(Start,End,T)+FVector(0,0,4*T*(1-T)*140));
    if(T>=.7f && !bInterceptChecked){bInterceptChecked=true;APigstyDefense* Guard=nullptr;const int Outcome=Game->TryInterceptProjectile(GetActorLocation(),Victim.Get(),Thrower.Get(),Hit,Guard);
        GuardOutcome=Outcome;if(Outcome>0){ReflectingGuardian=Guard;ReflectedContext=PigstyTelemetry::Context(Guard,EPigstyHitStyle::Reflect);}}
    if(bReflected){auto* E=Thrower.Get();if(!E || !E->IsAlive()){Destroy();return;}End=E->GetActorLocation()+FVector(0,0,90);if(T>=1){E->ReceiveDamage(Hit,EPigstyDamage::Direct,false,false,0,ReflectedContext);if(auto* G=ReflectingGuardian.Get())G->RewardReflection();Destroy();}return;}
    if(T>=1 && GuardOutcome>0){Game->PlaySound(TEXT("impact"),.18f);if(GuardOutcome==2 && Thrower.IsValid() && Thrower->IsAlive()){bReflected=true;Start=GetActorLocation();Age=0;return;}Destroy();return;}
    if(T>=1){if(auto* D=Cast<APigstyDefense>(Victim.Get())){if(D->Health->IsAlive())D->Health->ApplyDamage(Hit);}else if(Cast<APigstySty>(Victim.Get()))Game->DamageSty(Thrower.Get(),Hit,TEXT("stone"));Destroy();}
}
void APigstyInvader::LaunchStone(APigstyDefense* Blocker)
{
    AActor* Victim=TauntTarget() && CanStrike(TauntTarget()) ? static_cast<AActor*>(TauntTarget()) : Blocker ? static_cast<AActor*>(Blocker) : static_cast<AActor*>(Game->Sty);
    if(auto* Stone=GetWorld()->SpawnActor<APigstyStone>(GetActorLocation()+FVector(0,0,125),FRotator::ZeroRotator))Stone->Configure(Game,Victim,Spec().AttackDamage*FMath::Max(DamageMultiplier,RoyalRageDamage),this);
}

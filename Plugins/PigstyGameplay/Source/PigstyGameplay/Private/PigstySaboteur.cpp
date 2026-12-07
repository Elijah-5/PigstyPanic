#include "PigstyWorld.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

void APigstyDefense::ApplyBurn(float DPS,float Duration)
{
    if(!Game || !Health->IsAlive() || !FMath::IsFinite(DPS) || !FMath::IsFinite(Duration) || DPS<=0 || Duration<=0)return;
    const float Original=DPS;if(MudCoatRemaining>0)DPS*=.5f;
    if(DPS>=BurnDPS){BurnPreventedDPS=Original-DPS;BurnPreventedSource=BurnPreventedDPS>0 ? MudCoatSource : 0;}
    BurnDPS=FMath::Max(BurnDPS,DPS);BurnRemaining=FMath::Max(BurnRemaining,Duration);
}
void APigstyDefense::UpdateBurn(float Delta)
{
    if(!Game || GetWorld()->IsPaused() || Delta<=0)return;
    if(Game->State()->Phase!=EPigstyPhase::WaveActive){BurnRemaining=BurnDPS=0;return;}
    if(!Health->IsAlive() || BurnRemaining<=0)return;
    const float Step=FMath::Min(Delta,BurnRemaining);BurnRemaining=FMath::Max(0.f,BurnRemaining-Step);
    if(BurnPreventedDPS>0)if(auto* R=PigstyTelemetry::Get(this))R->Add(BurnPreventedSource,EPigstyMetric::BurnPrevented,BurnPreventedDPS*Step);
    {TGuardValue<bool> Periodic(Health->bPeriodicDamage,true);Health->ApplyDamage(BurnDPS*Step);}if(!Health->IsAlive())return;
    BurnFXClock-=Delta;
    if(BurnFXClock<=0){BurnFXClock=.55f;Game->FX(TEXT("FireBurn"),GetActorLocation()+FVector(0,0,110),FLinearColor(1,.28f,.025f,.65f),1.f,this);}
    if(BurnRemaining<=0)BurnDPS=0;
}
APigstyDefense* APigstyInvader::FindFireTarget() const
{
    if(!Game || Kind!=EInvaderKind::Saboteur || Spec().FireRange<=0)return nullptr;
    if(auto* T=TauntTarget())return FVector::DistSquared2D(GetActorLocation(),T->GetActorLocation())<=FMath::Square(Spec().FireRange) ? T : nullptr;
    APigstyDefense* Target=nullptr;float Best=MAX_flt;
    for(APigstyDefense* D:Game->Defenses)if(IsValid(D) && D->Health->IsAlive())
    {
        const float Distance=FVector::DistSquared2D(GetActorLocation(),D->GetActorLocation());
        if(Distance>FMath::Square(Spec().FireRange))continue;
        const int Priority=D->Kind==EDefenseKind::CornPatch ? 0 : D->IsBarricade() ? 2 : 1;
        const float Score=Priority*1.e6f+Distance+(D->BurnRemaining>.75f ? 450000.f : 0.f);
        if(Score<Best || (FMath::IsNearlyEqual(Score,Best) && Target && D->Cell.X*100+D->Cell.Y<Target->Cell.X*100+Target->Cell.Y)){Best=Score;Target=D;}
    }
    return Target;
}
FVector APigstyInvader::ThrowOrigin() const
{
    if(ImportedMesh && ImportedMesh->GetBoneIndex(TEXT("RightHand"))!=INDEX_NONE)return ImportedMesh->GetSocketLocation(TEXT("RightHand"));
    return GetActorLocation()+FVector(0,0,125);
}
void APigstyInvader::UpdateFireThrow(float Delta)
{
    if(IsBoss() && (SkillWindup>0 || !SkillTargets.IsEmpty() || FireExtinguished>0))return;
    if(EscortCallWindup>0)return;
    if(!Game || Kind!=EInvaderKind::Saboteur || !IsAlive() || Delta<=0 || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive || WeakRemaining>0 || BossWindup>0 || BossChannel>0 || FireExtinguished>4)return;
    if(TauntTarget() && FireWindupRemaining<=0)FireExtraTargets.Empty();
    FireClock=FMath::Max(0.f,FireClock-Delta);FirePoseRemaining=FMath::Max(0.f,FirePoseRemaining-Delta);
    if(FireWindupRemaining>0)
    {
        auto* D=FireTarget.Get();
        if(!IsValid(D) || !D->Health->IsAlive() || FVector::DistSquared2D(GetActorLocation(),D->GetActorLocation())>FMath::Square(Spec().FireRange))
        {FireWindupRemaining=0;FireTarget.Reset();return;}
        FireWindupRemaining=FMath::Max(0.f,FireWindupRemaining-Delta);
        if(FireWindupRemaining<=0)
        {
            if(auto* Can=GetWorld()->SpawnActor<APigstyFireCan>(ThrowOrigin(),FRotator::ZeroRotator))
            {Can->Configure(Game,D,Spec().FireDamage*FMath::Max(DamageMultiplier,RoyalRageDamage),Spec().BurnDPS*FMath::Max(DamageMultiplier,RoyalRageDamage),Spec().BurnDuration,this);++FireThrows;}
            for(const auto& W:FireExtraTargets)if(auto* Other=W.Get())if(Other->Health->IsAlive() && FVector::DistSquared2D(GetActorLocation(),Other->GetActorLocation())<=FMath::Square(Spec().FireRange))if(auto* Can=GetWorld()->SpawnActor<APigstyFireCan>(ThrowOrigin(),FRotator::ZeroRotator))Can->Configure(Game,Other,Spec().FireDamage*FMath::Max(DamageMultiplier,RoyalRageDamage),Spec().BurnDPS*FMath::Max(DamageMultiplier,RoyalRageDamage),Spec().BurnDuration,this);
            FireExtraTargets.Empty();FirePoseRemaining=.6f;FireAdvanceGoal=FMath::Min(Game->Routes[Lane]->Length()-80,Progress+(Tier>=3 ? 100.f : 150.f));FireTarget.Reset();Game->PlaySound(TEXT("launch"),.18f);
        }
        return;
    }
    if(FireClock>0 || FirePoseRemaining>0 || Progress<FireAdvanceGoal-3)return;
    if(auto* D=FindFireTarget())
    {
        if(FVector::DistSquared2D(GetActorLocation(),D->GetActorLocation())>FMath::Square(Spec().FireRange-50))return;
        FireExtraTargets.Empty();if(Tier>=4 && !TauntTarget())for(APigstyDefense* Other:Game->Defenses)if(Other && Other!=D && Other->Health->IsAlive() && FVector::DistSquared2D(GetActorLocation(),Other->GetActorLocation())<=FMath::Square(Spec().FireRange)){FireExtraTargets.Add(Other);Game->FX(TEXT("FireMark"),Other->GetActorLocation()+FVector(0,0,10),FLinearColor(1,.32f,.04f,.8f),2.1f,Other);break;}
        FireTarget=D;FireWindupRemaining=Spec().FireWindup;FireClock=Spec().FireInterval;++FireAttackSerial;
        const FVector Start=GetActorLocation()+FVector(0,0,125),End=D->GetActorLocation()+FVector(0,0,75);
        Game->FX(TEXT("FireWarning"),Start,FLinearColor(1,.42f,.04f,.8f),.6f,this,End,D);
        Game->FX(TEXT("FireMark"),D->GetActorLocation()+FVector(0,0,10),FLinearColor(1,.32f,.04f,.8f),2.1f,D);
    }
}
APigstyFireCan::APigstyFireCan()
{
    PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("FireCanRoot")));
}
void APigstyFireCan::Configure(APigstyGameMode* InGame,APigstyDefense* Target,float Hit,float DPS,float Time,APigstyInvader* InThrower)
{
    Game=InGame;Victim=Target;Thrower=InThrower;Damage=Hit;Burn=DPS;Duration=Time;Start=GetActorLocation();End=Target->GetActorLocation()+FVector(0,0,70);
    if(FApp::CanEverRender())
    {
        if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Models/18_saboteur/FireCan.FireCan")))
        {
            auto* C=NewObject<UStaticMeshComponent>(this);C->SetupAttachment(RootComponent);C->SetStaticMesh(Mesh);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();
        }
        else
        {
            PigstyVisual::Part(this,RootComponent,TEXT("Cylinder"),FVector::ZeroVector,FVector(.22f,.22f,.3f),FLinearColor(1,.3f,.06f));
            PigstyVisual::Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,18),FVector(.14f,.14f,.07f),FLinearColor(.18f,.1f,.05f));
        }
    }
    SetLifeSpan(3);
}
void APigstyFireCan::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return;
    if(!Game || Game->State()->Phase!=EPigstyPhase::WaveActive){Destroy();return;}
    if(bReflected){auto* E=Thrower.Get();if(!E || !E->IsAlive()){Destroy();return;}End=E->GetActorLocation()+FVector(0,0,95);}
    Age+=Delta;const float T=FMath::Clamp(Age/.75f,0.f,1.f);
    SetActorLocation(FMath::Lerp(Start,End,T)+FVector(0,0,4*T*(1-T)*160));SetActorRotation(FRotator(Age*220,Age*170,0));
    TrailClock-=Delta;if(TrailClock<=0){TrailClock=.12f;Game->FX(TEXT("BottleTrail"),GetActorLocation(),bReflected ? FLinearColor(.2f,.85f,1,.55f) : FLinearColor(1,.4f,.1f,.4f),.25f);}
    if(T>=.7f && !bInterceptChecked){bInterceptChecked=true;APigstyDefense* Guard=nullptr;const int Outcome=Game->TryInterceptProjectile(GetActorLocation(),Victim.Get(),Thrower.Get(),Damage,Guard);
        GuardOutcome=Outcome;if(Outcome>0){ReflectingGuardian=Guard;ReflectedContext=PigstyTelemetry::Context(Guard,EPigstyHitStyle::Reflect);}}
    if(bReflected){auto* E=Thrower.Get();if(!E || !E->IsAlive()){Destroy();return;}End=E->GetActorLocation()+FVector(0,0,95);if(T>=1){E->ReceiveDamage(Damage,EPigstyDamage::Direct,false,false,0,ReflectedContext);if(auto* G=ReflectingGuardian.Get())G->RewardReflection();Game->FX(TEXT("FireImpact"),End,FLinearColor(.2f,.8f,1,.5f),.8f);Destroy();}return;}
    if(T<1)return;
    if(GuardOutcome>0){
        Game->PlaySound(TEXT("impact"),.18f);
        if(GuardOutcome==2 && Thrower.IsValid() && Thrower->IsAlive()){bReflected=true;Start=GetActorLocation();Age=0;return;}
        Destroy();return;
    }
    if(auto* D=Victim.Get())if(D->Health->IsAlive())
    {
        D->Health->ApplyDamage(Damage);if(D->Health->IsAlive())D->ApplyBurn(Burn,Duration);
    }
    if(BossOil && Thrower.IsValid() && Thrower->IsAlive())Game->AddBossOil(Thrower.Get(),End);else Game->IgniteOilAt(End);
    Game->FX(TEXT("FireImpact"),End,FLinearColor(1,.4f,.06f,.8f),1.3f);Game->PlaySound(TEXT("break"),.16f);Destroy();
}

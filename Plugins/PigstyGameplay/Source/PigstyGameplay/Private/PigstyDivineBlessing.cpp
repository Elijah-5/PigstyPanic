#include "PigstyWorld.h"
#include "Engine/World.h"

void APigstyInvader::GrantHolyBlessings()
{
    if(!Game || !IsAlive() || Kind!=EInvaderKind::Priest || !IsBoss())return;
    HolyBlessings=12;BlessingFlash=1;
    Game->FX(TEXT("DivineBlessing"),GetActorLocation()+FVector(0,0,12),FLinearColor(1,.77f,.84f,.6f),3,this);
    Game->PlaySound(TEXT("upgrade"),.35f);
}
bool APigstyGameMode::ApplyBlessedDamage(APigstyInvader* Target,float Damage)
{
    if(!Target || !Target->IsAlive() || Damage<=0 || Target->BlessingLockUntil>BattleTime || State()->Phase!=EPigstyPhase::WaveActive || GetWorld()->IsPaused())return false;
    APigstyInvader* Caster=nullptr;float Best=FMath::Square(PigstyRules::BlessingRadius)+1;
    for(APigstyInvader* P:Invaders)if(P && P!=Target && P->IsAlive() && P->Kind==EInvaderKind::Priest && P->IsBoss() && P->HolyBlessings>0 && P->WeakRemaining<=0){
        const float D=FVector::DistSquared2D(P->GetActorLocation(),Target->GetActorLocation());if(D<Best && D<=FMath::Square(PigstyRules::BlessingRadius)){Best=D;Caster=P;}
    }
    if(!Caster)return false;
    --Caster->HolyBlessings;Caster->BlessingFlash=.55f;Target->BlessingLockUntil=BattleTime+.8f;
    const float AfterHit=FMath::Max(0.f,Target->Health->Current-Damage);
    const float Healing=FMath::Min(FMath::Min(Target->Health->Maximum*PigstyRules::BlessingHealFraction,PigstyRules::BlessingHealCap)*(1-FMath::Clamp(Target->HealCut,0.f,1.f)),Target->Health->Maximum-AfterHit);
    if(Healing<=0)return false;
    // Resolve hit + reactive heal before broadcasting depletion: lethal hits can be rescued.
    Target->Health->Current=AfterHit+Healing;Target->Health->OnChanged.Broadcast(Target->Health->Current,Target->Health->Maximum);
    Target->LastHealed=GetWorld()->GetTimeSeconds();Target->LastHealAmount=Healing;Caster->RecordHealing(Healing);
    FX(TEXT("BlessedRescue"),Caster->GetActorLocation()+FVector(0,0,140),FLinearColor(1,.77f,.84f,.6f),1,Caster,Target->GetActorLocation()+FVector(0,0,95),Target);
    if(bSmoke)UE_LOG(LogTemp,Display,TEXT("PIGSTY_BLESSING remaining=%d heal=%.1f rescued=%d hp=%.1f"),Caster->HolyBlessings,Healing,AfterHit<=0,Target->Health->Current);
    return true;
}

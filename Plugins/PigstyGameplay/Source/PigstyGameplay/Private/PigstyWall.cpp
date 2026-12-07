#include "PigstyWorld.h"
#include "Engine/World.h"

void APigstyInvader::ApplyWallFatigue(int32 Cap,uint32 Source)
{
    if(!IsAlive() || Cap<=0)return;Cap=FMath::Min(Cap,3);
    if(FatigueStacks.Num()<Cap){FatigueStacks.Add({Cap,8,Source});return;}
    FPigstyFatigueState* Oldest=nullptr;
    for(auto& V:FatigueStacks)if(V.Cap<=Cap && (!Oldest || V.Remaining<Oldest->Remaining))Oldest=&V;
    // A fourth-tier wall cannot perpetually refresh three stacks left by a fifth-tier wall.
    if(Oldest){Oldest->Remaining=8;Oldest->Cap=Cap;Oldest->Source=Source;}
}
void APigstyInvader::RefreshBriar()
{
    BriarVulnerability=BriarRemaining=0;
    BriarSource=0;for(const auto& V:Briars){BriarVulnerability=FMath::Max(BriarVulnerability,V.Bonus);BriarRemaining=FMath::Max(BriarRemaining,V.Remaining);}
    for(const auto& V:Briars)if(V.Bonus==BriarVulnerability && V.Remaining>0 && !BriarSource)BriarSource=V.Source;
}
void APigstyInvader::ApplyBriarVulnerability(float Bonus,float Duration,uint32 Source)
{
    if(!IsAlive() || Bonus<=0 || Duration<=0)return;
    auto* Existing=Briars.FindByPredicate([&](const FPigstyBriarState& V){return FMath::IsNearlyEqual(V.Bonus,Bonus);});
    if(Existing){if(Duration>Existing->Remaining+.0001f || (FMath::IsNearlyEqual(Duration,Existing->Remaining) && Source && (!Existing->Source || Source<Existing->Source)))Existing->Source=Source;Existing->Remaining=FMath::Max(Existing->Remaining,Duration);}else Briars.Add({Bonus,Duration,Source});RefreshBriar();
}
void APigstyInvader::ApplyWallKnockback(float Distance)
{
    if(!IsAlive() || IsBoss() || IsRanged() || Distance<=0)return;
    const float Amount=Distance*(Tier>=3 ? .5f : 1.f);
    KnockbackDistance=FMath::Max(KnockbackDistance,Amount);KnockbackRemaining=.3f;
    bMeleeAuthorized=false;MeleeWall.Reset();
}
void APigstyDefense::ReceiveMeleeHit(APigstyInvader* Attacker,float Damage,bool BasicAttack)
{
    if(!Game || !Health->IsAlive() || !Attacker || !Attacker->IsAlive() || !Attacker->CanStrike(this))return;
    const auto V=Stats();const float Before=Health->Current;Health->ApplyDamage(Damage);const float Taken=FMath::Max(0.f,Before-Health->Current);
    if(Level>=4 && EvolutionHitFXClock<=0 && Taken>0){
        EvolutionHitFXClock=.65f;
        if(Branch==1)Game->FX(TEXT("ShieldHalo"),GetActorLocation()+FVector(0,0,75),FLinearColor(.35f,.85f,.58f,Level>=5 ? .40f : .20f),Level>=5 ? 1.55f : 1.15f,this);
        else Game->FX(TEXT("Leaf"),Attacker->GetActorLocation()+FVector(0,0,70),FLinearColor(.88f,.13f,.08f,Level>=5 ? .6f : .3f),Level>=5 ? .45f : .28f,this);
    }
    if(BasicAttack){
        if(V.FatigueMaxStacks>0)Attacker->ApplyWallFatigue(V.FatigueMaxStacks,PigstyTelemetry::Context(this).Source);
        if(V.Thorns>0){Attacker->ReceiveDamage(Taken*FMath::Clamp(V.Thorns,0.f,.45f),EPigstyDamage::Thorns,false,false,0,PigstyTelemetry::Context(this,EPigstyHitStyle::Thorns));Game->FX(TEXT("Leaf"),Attacker->GetActorLocation()+FVector(0,0,65),FLinearColor(.6f,.8f,.2f,.65f),.7f,this);}
        if(V.BriarVulnerability>0 && Attacker->IsAlive())Attacker->ApplyBriarVulnerability(V.BriarVulnerability,V.BriarDuration,PigstyTelemetry::Context(this).Source);
    }
    if(Health->IsAlive() && V.RepelDistance>0 && RepelCooldown<=0)RepelAttackers();
}
void APigstyDefense::RepelAttackers()
{
    const auto V=Stats();if(!Game || !Health->IsAlive() || V.RepelDistance<=0 || RepelCooldown>0)return;
    TArray<APigstyInvader*> Nearby;
    for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && !E->IsBoss() && !E->IsRanged() && E->Lane==Lane && E->ContactTarget.Get()==this && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=FMath::Square(280.f))Nearby.Add(E);
    Nearby.StableSort([](const APigstyInvader& A,const APigstyInvader& B){return A.bMeleeAuthorized!=B.bMeleeAuthorized ? A.bMeleeAuthorized : A.Progress==B.Progress ? A.SpawnOrder<B.SpawnOrder : A.Progress>B.Progress;});
    if(Nearby.IsEmpty())return;RepelCooldown=V.RepelInterval;FireKick=.8f;Game->PlaySound(TEXT("impact"),.3f);
    for(int I=0;I<FMath::Min(6,Nearby.Num());++I)Nearby[I]->ApplyWallKnockback(V.RepelDistance);
    // Existing pooled effects: no extra actors, lights or persistent per-enemy particles.
    Game->FX(TEXT("Ring"),GetActorLocation()+FVector(0,0,20),FLinearColor(1,.75f,.25f,.55f),2.5f,this);
    Game->FX(TEXT("Leaf"),GetActorLocation()+FVector(0,0,80),FLinearColor(.9f,.7f,.25f,.65f),1.4f,this);
}

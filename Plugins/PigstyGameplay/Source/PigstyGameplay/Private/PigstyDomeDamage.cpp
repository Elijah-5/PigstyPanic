#include "PigstyWorld.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"

void APigstyGameMode::SkillEvent(FName Name,APigstyInvader* Boss,AActor* Target,float Amount)
{
    if(!Recorder)return;auto O=MakeShared<FJsonObject>();
    O->SetNumberField(TEXT("boss"),Boss ? Boss->GetUniqueID() : 0);
    O->SetNumberField(TEXT("boss_kind"),Boss ? int(Boss->Kind) : -1);
    O->SetNumberField(TEXT("target"),Target ? Target->GetUniqueID() : 0);
    O->SetNumberField(TEXT("amount"),Amount);Recorder->Detail(Name,0,O);
}
bool APigstyGameMode::ReserveCriticalSkill(APigstyInvader* Boss)
{
    if(BattleTime<NextCriticalSkillAt)return false;
    NextCriticalSkillAt=BattleTime+5;return true;
}
void APigstyGameMode::ResolveAreaHits(const TArray<FAreaHit>& Hits,const FPigstyCombatContext& Context,uint64 ImpactID,bool Breaker)
{
    struct FEntry {FAreaHit Hit;float Adjusted=0;};
    TMap<APigstyInvader*,TArray<FEntry>> Groups;
    for(const auto& H:Hits)if(H.Target && H.Target->IsAlive()){
        auto* G=H.Target->Protector.Get();
        if(G && G->IsBoss() && G->DomeActive && H.Target->IsProtected()){
            const float Adjusted=H.Damage*(1+H.Target->DamageTakenBonus())*(FMath::Max(H.Target->RevivalGrace,H.Target->PortalGrace)>0 ? .5f : 1.f);
            Groups.FindOrAdd(G).Add({H,Adjusted});
        }else H.Target->ReceiveDamage(H.Damage,EPigstyDamage::Splash,false,false,Context.Attack,Context);
    }
    for(auto& Pair:Groups){auto* G=Pair.Key;float Sum=0,Peak=0;
        for(const auto& E:Pair.Value){Sum+=E.Adjusted;Peak=FMath::Max(Peak,E.Adjusted);}
        const FString Key=FString::Printf(TEXT("%llu:%u:%d"),ImpactID,G->GetUniqueID(),G->DomeGeneration);
        auto& History=DomeImpacts.FindOrAdd(Key);
        const float Old=History.Maximum+.25f*(History.Sum-History.Maximum);
        History.Sum+=Sum;History.Maximum=FMath::Max(History.Maximum,Peak);History.Last=BattleTime;
        const float BaseCost=FMath::Max(0.f,History.Maximum+.25f*(History.Sum-History.Maximum)-Old);
        const float Cost=BaseCost*(Breaker ? 3.f : 1.f),Spent=FMath::Min(G->Shield,Cost);
        const float Covered=Cost>0 ? FMath::Clamp(Spent/Cost,0.f,1.f) : 1.f;
        G->Shield=FMath::Max(0.f,G->Shield-Spent);G->ShieldFlash=.6f;
        DomeSpentTotal+=Spent;DomeProtectedTotal+=Sum*Covered;DomeBonusTotal+=FMath::Max(0.f,Spent-BaseCost*Covered);
        SkillEvent(TEXT("dome_impact"),G,nullptr,Spent);
        // Resolve every victim from the same shield snapshot before publishing a break.
        for(const auto& E:Pair.Value)if(E.Hit.Target->IsAlive()){
            auto C=Context;C.DomeResolved=true;C.DomeLifeFraction=1-Covered;C.DomeSpent=Sum>0 ? Spent*E.Adjusted/Sum : 0;
            E.Hit.Target->ReceiveDamage(E.Hit.Damage,EPigstyDamage::Splash,false,false,C.Attack,C);
        }
        if(G->IsAlive() && G->Shield<=.001f)G->BreakMechanic();
    }
    for(auto I=DomeImpacts.CreateIterator();I;++I)if(I.Value().Last<BattleTime-3)I.RemoveCurrent();
}

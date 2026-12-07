#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"

bool APigstyDefense::HasHolyControl(bool HardOnly) const
{
    if(HolyImmune())return false;
    for(const auto& C:HolyControls)if(C.Remaining>0 && C.Source.IsValid() && C.Source->IsAlive() && (!HardOnly || C.Paralysis))return true;
    return false;
}
float APigstyDefense::RecentDPS() const
{
    float Sum=0;if(!Game)return 0;
    for(auto V:RecentOutput)if(V.X>=Game->BattleTime-8)Sum+=V.Y;
    return Sum/8;
}
void APigstyDefense::UpdateHolyControl(float Delta)
{
    if(!Game || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive)return;
    HolyImmunity=FMath::Max(0.f,HolyImmunity-Delta);
    for(int I=HolyControls.Num()-1;I>=0;--I){auto& C=HolyControls[I];C.Remaining-=Delta;
        const bool Dead=!C.Source.IsValid() || !C.Source->IsAlive();
        if(C.Remaining<=0 || Dead || HolyImmune()){
            Game->SkillEvent(HolyImmune() ? TEXT("control_immunity") : Dead ? TEXT("control_source_died") : TEXT("control_expired"),C.Source.Get(),this,C.Remaining);
            HolyControls.RemoveAt(I);
        }
    }
    if(!HasHolyControl(true) && BeamAudio)BeamAudio->SetPaused(false);
    RecentOutput.RemoveAll([&](FVector2D V){return V.X<Game->BattleTime-8;});
}
void APigstyDefense::ApplyHolyControl(APigstyInvader* Source,bool Hard)
{
    if(!Source || !Source->IsAlive() || !IsAttackTower() || HolyImmune() || HolyImmunity>0 || !Health->IsAlive())return;
    auto* Old=HolyControls.FindByPredicate([&](const FPigstyHolyControl& C){return C.Source.Get()==Source && C.Paralysis==Hard;});
    const float Duration=Hard ? 60.f : 90.f;
    if(Old)Old->Remaining=Duration;else HolyControls.Add({Source,Duration,Hard});
    if(Hard){for(UStaticMeshComponent* M:BeamMeshes)if(M)M->SetVisibility(false);if(BeamAudio)BeamAudio->SetPaused(true);}
    Game->SkillEvent(Hard ? TEXT("holy_paralysis") : TEXT("holy_suppression"),Source,this,Duration);
    Game->FX(TEXT("HolySeal"),GetActorLocation()+FVector(0,0,15),FLinearColor(.95f,.8f,.35f,.35f),1.4f,this);
}
bool APigstyDefense::CleanseHoly(APigstyDefense* Source)
{
    if(!HasHolyControl())return false;
    for(const auto& C:HolyControls)Game->SkillEvent(TEXT("holy_cleansed"),C.Source.Get(),this,C.Remaining);
    HolyControls.Empty();HolyImmunity=6;if(BeamAudio)BeamAudio->SetPaused(false);
    if(Game->Recorder)Game->Recorder->Event(TEXT("holy_dispel"),Game->Recorder->Register(Source),1,this);
    Game->FX(TEXT("Cleanse"),GetActorLocation()+FVector(0,0,25),FLinearColor(.45f,1,.85f,.55f),1.4f,this);return true;
}
float APigstyDefense::HealAmountFor(const APigstyDefense* Target,bool Nectar) const
{
    if(!Target)return 0;const auto S=Stats();return (Nectar ? S.NectarFlat : S.HealFlat)+Target->Health->Maximum*(Nectar ? S.NectarFraction : S.HealFraction);
}

#include "PigstyWorld.h"
#include "Engine/World.h"
float APigstyDefense::PredictedSurvival() const
{
    if(!Game)return MAX_flt;float Damage=0;const float Now=GetWorld()->GetTimeSeconds();for(FVector2D V:RecentDamage)if(V.X>=Now-3)Damage+=V.Y;
    return Damage>0 ? Health->Current/(Damage/3) : MAX_flt;
}
void APigstyDefense::GrantMudCoat()
{
    if(!Game || Level<3 || MudCoatCooldown>0 || !Health->IsAlive())return;APigstyDefense* Best=nullptr;int BestClass=3;float Ratio=2;
    for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(GetActorLocation(),D->GetActorLocation())<=FMath::Square(Range())){
        bool Targeted=false;for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && E->Kind==EInvaderKind::Saboteur && E->FireWindupRemaining>0 && (E->FireTarget==D || E->FireExtraTargets.Contains(D))){Targeted=true;break;}
        const int Class=D->BurnRemaining>0 ? 0 : Targeted ? 1 : 3;const float R=D->Health->Current/D->Health->Maximum;
        if(Class<3 && (Class<BestClass || (Class==BestClass && R<Ratio))){Best=D;BestClass=Class;Ratio=R;}}
    if(!Best)return;MudCoatCooldown=8;Best->MudCoatRemaining=4;Best->MudCoatSource=PigstyTelemetry::Context(this).Source;
    const bool Cleanse=Best->BurnRemaining>0;Best->BurnRemaining=Best->BurnDPS=0;
    if(Game->Recorder){Game->Recorder->Event(TEXT("mud_coat"),Best->MudCoatSource,4,Best);if(Cleanse)Game->Recorder->Event(TEXT("cleanse"),Best->MudCoatSource,1,Best);}
    Game->FX(TEXT("MudJet"),GetActorLocation()+FVector(0,0,120),FLinearColor(.35f,.75f,.7f,.4f),.6f,this,Best->GetActorLocation()+FVector(0,0,60),Best);
    Game->FX(TEXT("Cleanse"),Best->GetActorLocation()+FVector(0,0,12),FLinearColor(.4f,.65f,.48f,.28f),.8f,Best);
}

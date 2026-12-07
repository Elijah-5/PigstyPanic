#include "PigstyWorld.h"
#include "PigstyBalanceAudit.h"
#include "Components/StaticMeshComponent.h"

void APigstyDefense::UpdateProduction(float Delta)
{
    if(!Game || Kind!=EDefenseKind::CornPatch || !Health->IsAlive() || Game->State()->Phase!=EPigstyPhase::WaveActive || GetWorld()->IsPaused())return;
    const auto V=Stats();if(V.Production<=0 || V.ProductionInterval<=0)return;
    ProductionProgress+=Delta/V.ProductionInterval;
    const int32 Cycles=FMath::FloorToInt(ProductionProgress+1.e-6f);if(Cycles<1)return;
    const int32 Amount=Cycles*Production();
    APigstyCorn* P=HarvestPile.Get();
    if(!P || P->IsCollected())
    {
        // Keep the pile beside the plot, within the same accessible ground cell.
        P=GetWorld()->SpawnActor<APigstyCorn>(GetActorLocation()+FVector(78,-75,8),FRotator::ZeroRotator);
        if(!P){ProductionProgress=FMath::Min(ProductionProgress,1.f);return;}
        P->Configure(Game,Amount);Game->Pickups.Add(P);HarvestPile=P;
    }
    else P->Value+=Amount;
    ProductionProgress=FMath::Max(0.f,ProductionProgress-Cycles);
    if(PigstyAudit::Enabled())PigstyAudit::Harvest(this,Amount);
    if(auto* R=PigstyTelemetry::Get(this)){R->Add(R->Register(this),EPigstyMetric::Corn,Amount);R->Event(TEXT("production"),R->Register(this),Amount,this);}
    HarvestPulse();Game->State()->OnPatchHarvested.Broadcast(this,Amount);
    Game->FX(TEXT("Leaf"),GetActorLocation()+FVector(0,0,125),FLinearColor(.65f,.9f,.2f),Level==1 ? .7f : 1.1f);
}
void APigstyDefense::UpdateHealing(float Delta)
{
    if(!Game || Kind!=EDefenseKind::CornPatch || !Health->IsAlive() || Game->State()->Phase!=EPigstyPhase::WaveActive || GetWorld()->IsPaused() || Delta<=0)return;
    const auto V=Stats();if(V.HealFraction<=0 || V.Interval<=0 || V.Range<=0)return;
    SupportClock=FMath::Max(0.f,SupportClock-Delta);if(SupportClock>0)return;
    APigstyDefense* Target=nullptr;float Lowest=1,Nearest=MAX_flt;
    for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive()){
        const float Distance=FVector::DistSquared2D(GetActorLocation(),D->GetActorLocation());if(Distance>FMath::Square(V.Range))continue;
        const float Ratio=D->Health->Current/D->Health->Maximum;
        if(Ratio<Lowest || (Target && FMath::IsNearlyEqual(Ratio,Lowest) && Distance<Nearest)){Target=D;Lowest=Ratio;Nearest=Distance;}
    }
    if(!Target)return;SupportClock=V.Interval;
    const float Restored=Target->Health->HealFrom((V.HealFlat+Target->Health->Maximum*V.HealFraction)*Target->FriendlyHealingFactor(),PigstyTelemetry::Context(this).Source);
    if(Restored>0){HarvestKick=1;Game->HealingFX(Target,Restored,false,this);Game->FX(TEXT("CastHeal"),GetActorLocation()+FVector(0,0,100),FLinearColor(.45f,1,.65f),1.1f,this);}
}
void APigstyDefense::RefreshGrowth()
{
    if(Kind!=EDefenseKind::CornPatch || !Game)return;
    if(MovingMesh){auto Scale=Spec().MeshScale;Scale.Z*=1+(Level-1)*.15f;MovingMesh->SetRelativeScale3D(Scale);}
    for(UStaticMeshComponent* C:UpgradeParts)if(C)C->DestroyComponent();UpgradeParts.Empty();
    if(auto* Corn=Game->Balance->CornPickupMesh.LoadSynchronous())for(int I=0;I<(Level-1)*2;++I)
    {
        auto* C=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),FVector(I%2 ? 40 : -40,I/2 ? 35 : -35,75+I*13),Game->Balance->CornPickupScale*.62f,FLinearColor::White,Game->Balance->CornPickupRotation);
        C->SetStaticMesh(Corn);C->SetMaterial(0,Corn->GetMaterial(0));UpgradeParts.Add(C);
    }
}

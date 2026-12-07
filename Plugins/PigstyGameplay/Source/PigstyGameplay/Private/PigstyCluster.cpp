#include "PigstyEffects.h"
#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void APigstyEffects::LaunchCluster(APigstyGameMode* Game,FVector Center,float Radius,int32 Count,float Damage,EPigstyPriority Priority,const FPigstyCombatContext& Context,APigstyInvader* Excluded)
{
    if(!Game || Count<=0 || Damage<=0)return;ClusterGame=Game;
    TArray<APigstyInvader*> Candidates;
    for(APigstyInvader* E:Game->Invaders)if(E && E!=Excluded && E->IsAlive() && FVector::DistSquared2D(E->GetActorLocation(),Center)<=FMath::Square(Radius))Candidates.Add(E);
    auto Score=[&](const APigstyInvader& E){
        float S=Game->Routes[E.Lane]->Length()-E.Progress;
        if(Priority==EPigstyPriority::LowestHealth)S=E.Health->Current/E.Health->Maximum*1.e6f;
        if(Priority==EPigstyPriority::Nearest)S=FVector::DistSquared2D(Center,E.GetActorLocation());
        if(Priority==EPigstyPriority::Heavy)S-=E.Health->Maximum*100;
        if(Priority==EPigstyPriority::Boss && E.IsBoss())S-=1.e8f;
        if(Priority==EPigstyPriority::Support)S-=(E.Kind==EInvaderKind::Priest ? 3 : E.Kind==EInvaderKind::Captain ? 2 : E.Kind==EInvaderKind::Slinger || E.Kind==EInvaderKind::Saboteur ? 1 : 0)*100000;
        return S;
    };
    Candidates.StableSort([&](const APigstyInvader& A,const APigstyInvader& B){const float X=Score(A),Y=Score(B);return X==Y ? A.SpawnOrder<B.SpawnOrder : X<Y;});
    if(FApp::CanEverRender() && !ClusterInstances){
        if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/PumpkinFruit.PumpkinFruit"))){
            ClusterInstances=NewObject<UInstancedStaticMeshComponent>(this);ClusterInstances->SetupAttachment(RootComponent);ClusterInstances->SetStaticMesh(Mesh);ClusterInstances->SetMobility(EComponentMobility::Movable);ClusterInstances->SetCollisionEnabled(ECollisionEnabled::NoCollision);ClusterInstances->SetGenerateOverlapEvents(false);ClusterInstances->SetCanEverAffectNavigation(false);ClusterInstances->SetCastShadow(false);ClusterInstances->bAffectDynamicIndirectLighting=false;ClusterInstances->bAffectDistanceFieldLighting=false;ClusterInstances->RegisterComponent();
            ClusterUsed.Init(false,128);for(int I=0;I<128;++I)ClusterInstances->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector));
        }
    }
    for(int I=0;I<FMath::Min(Count,Candidates.Num());++I){FPigstyMiniPumpkin P;P.CombatContext=Context;P.Target=Candidates[I];P.Start=Center+FVector(0,0,55);P.End=Candidates[I]->GetActorLocation()+FVector(0,0,60);P.Damage=Damage;
        if(ClusterInstances)for(int J=0;J<128;++J)if(!ClusterUsed[J]){ClusterUsed[J]=true;P.Instance=J;break;}
        MiniPumpkins.Add(P);
    }
}
void APigstyEffects::UpdateCluster(float Delta)
{
    auto* Game=ClusterGame.Get();if(!Game)return;
    const bool Active=Game->State()->Phase==EPigstyPhase::WaveActive;bool Dirty=false;
    for(int I=MiniPumpkins.Num()-1;I>=0;--I){auto& P=MiniPumpkins[I];P.Age=Active ? P.Age+Delta : .35f;const float T=FMath::Clamp(P.Age/.35f,0.f,1.f);
        if(auto* E=P.Target.Get())if(E->IsAlive())P.End=E->GetActorLocation()+FVector(0,0,60);
        if(ClusterInstances && P.Instance!=INDEX_NONE){const FVector Position=FMath::Lerp(P.Start,P.End,T)+FVector(0,0,4*T*(1-T)*120);ClusterInstances->UpdateInstanceTransform(P.Instance,FTransform(FRotator(T*260,T*190,0),Position-FRotator(T*260,T*190,0).RotateVector(ClusterInstances->GetStaticMesh()->GetBounds().Origin*.32f),FVector(.32f)),true,false,true);Dirty=true;}
        if(T>=1){if(Active)if(auto* E=P.Target.Get())if(E->IsAlive()){E->ReceiveDamage(P.Damage,EPigstyDamage::Splash,false,false,P.CombatContext.Attack,P.CombatContext);Game->FX(TEXT("Impact"),P.End,FLinearColor(1,.66f,.12f,.6f),.65f);}
            if(ClusterInstances && P.Instance!=INDEX_NONE){ClusterInstances->UpdateInstanceTransform(P.Instance,FTransform(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector),true,false,true);ClusterUsed[P.Instance]=false;}
            MiniPumpkins.RemoveAtSwap(I);
        }
    }
    if(Dirty && ClusterInstances)ClusterInstances->MarkRenderStateDirty();
}

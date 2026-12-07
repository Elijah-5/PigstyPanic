#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

APigstyHealingBottle::APigstyHealingBottle(){PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("HealingBottle")));}
void APigstyHealingBottle::Configure(APigstyGameMode* Mode,APigstyDefense* Source,APigstyDefense* Target,float Amount)
{
    Game=Mode;Caster=Source;Recipient=Target;Flat=Source ? Source->Stats().HealFlat : 0;Fraction=Amount;Start=Source->HealingBottleOrigin(Source->HealingCharges);SetActorLocation(Start);Duration=FMath::Clamp(FVector::Dist2D(Start,Target->GetActorLocation())/700,.65f,1.15f);SetLifeSpan(8);
    if(!FApp::CanEverRender())return;const auto* B=Mode->Balance.Get();
    if(auto* M=B->HealingBottleMesh.LoadSynchronous()){auto* V=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),B->HealingBottleOffset,B->HealingBottleScale,FLinearColor::White);V->SetStaticMesh(M);for(int I=0;I<M->GetStaticMaterials().Num();++I)V->SetMaterial(I,M->GetMaterial(I));}
    else{PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),FVector::ZeroVector,{.25f,.25f,.3f},FLinearColor(.3f,.8f,.6f));PigstyVisual::Part(this,RootComponent,TEXT("Cone"),{0,0,20},{.13f,.13f,.16f},FLinearColor(.9f,.97f,.76f));}
    Game->FX(TEXT("CastHeal"),Source->GetActorLocation()+FVector(0,0,9),FLinearColor(.3f,.9f,.6f,.6f),1,Source);
}
void APigstyHealingBottle::Refund(){if(auto* D=Caster.Get())if(D->Health->IsAlive()){D->HealingCharges=FMath::Min(3,D->HealingCharges+1);D->RefreshHealingChargeVisuals();}}
void APigstyHealingBottle::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return;
    if(!Game || !Game->IsPlayable()){Destroy();return;}auto* Target=Recipient.Get();if(!Target || !Target->Health->IsAlive()){Refund();Destroy();return;}
    Age+=Delta;const float T=FMath::Clamp(Age/Duration,0.f,1.f);const FVector Goal=Target->GetActorLocation()+FVector(0,0,75);SetActorLocation(FMath::Lerp(Start,Goal,T)+FVector(0,0,FMath::Sin(T*PI)*150));SetActorRotation(FRotator(T*300,0,T*45));
    TrailClock-=Delta;if(TrailClock<=0){TrailClock=.10f;Game->FX(TEXT("BottleTrail"),GetActorLocation(),FLinearColor(.035f,.8f,.16f,.65f),.36f);}
    if(T>=1){if(!Game->ResolveHiveBottle(Caster.Get(),Target,Fraction,Flat))Refund();Destroy();}
}

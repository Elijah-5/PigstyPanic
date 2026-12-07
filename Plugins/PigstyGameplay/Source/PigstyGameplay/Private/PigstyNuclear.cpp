#include "PigstyWorld.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"

UStaticMeshComponent* PigstyVisual::Warhead(AActor* Owner,USceneComponent* Parent,UPigstyBalance* Balance,FVector P,float Scale)
{
    UStaticMesh* M=Balance ? Balance->NuclearWarheadMesh.LoadSynchronous() : nullptr;
    auto* V=Part(Owner,Parent,TEXT("Sphere"),M ? P+Balance->NuclearWarheadOffset*Scale : P+FVector(0,0,32*Scale),M ? Balance->NuclearWarheadScale*Scale : FVector(.5f,.5f,.65f)*Scale,FLinearColor(1,.28f,.035f));
    if(M){V->SetStaticMesh(M);for(int I=0;I<M->GetStaticMaterials().Num();++I)V->SetMaterial(I,M->GetMaterial(I));}
    V->SetCastShadow(false);V->SetCanEverAffectNavigation(false);V->ComponentTags.Add(TEXT("NuclearWarhead"));return V;
}
EPigstyWarheadKind APigstyDefense::ClassifyWarhead(float Roll,const FDefenseStats& S)
{
    if(Roll<S.SuperChance)return EPigstyWarheadKind::Fusion;
    if(Roll<S.SuperChance+S.NuclearChance)return EPigstyWarheadKind::Fission;
    return EPigstyWarheadKind::Conventional;
}
EPigstyWarheadKind APigstyDefense::RollWarhead()
{
    return Kind==EDefenseKind::PumpkinMortar && Level>=4 && Branch==1 ? ClassifyWarhead(NuclearRandom.FRand(),Stats()) : EPigstyWarheadKind::Conventional;
}
bool APigstyDefense::RollNuclearShell(){return RollWarhead()!=EPigstyWarheadKind::Conventional;}
APigstyWarhead::APigstyWarhead(){PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("LandedNuclearPumpkin")));}
void APigstyWarhead::Configure(APigstyGameMode* Mode,float Damage,float Radius,float Delay,bool Fusion)
{
    bFusion=Fusion;Game=Mode;HitDamage=FMath::Max(0.f,Damage);BlastRadius=FMath::Max(1.f,Radius);Fuse=FMath::Max(.1f,Delay);SetLifeSpan(Fuse+3.7f);
    if(auto* R=PigstyTelemetry::Get(this)){auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("attack"),double(CombatContext.Attack));O->SetNumberField(TEXT("attack"),double(CombatContext.Attack));O->SetNumberField(TEXT("x"),GetActorLocation().X);O->SetNumberField(TEXT("y"),GetActorLocation().Y);O->SetNumberField(TEXT("fuse"),Fuse);R->Detail(TEXT("nuclear_landed"),CombatContext.Source,O);}
    Body=PigstyVisual::Warhead(this,RootComponent,Game->Balance,{0,0,4});
    if(bFusion)if(auto* Solar=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_SolarWarhead.M_SolarWarhead")))for(int I=0;I<Body->GetNumMaterials();++I)Body->SetMaterial(I,Solar);
    if(auto* M=Body->GetMaterial(0)){GlowMaterial=UMaterialInstanceDynamic::Create(M,this);GlowMaterial->SetScalarParameterValue(TEXT("Glow"),.08f);GlowMaterial->SetScalarParameterValue(TEXT("UseFuse"),1);GlowMaterial->SetScalarParameterValue(TEXT("Flash"),Flash);for(int I=0;I<Body->GetNumMaterials();++I)Body->SetMaterial(I,GlowMaterial);}
    Warning=PigstyVisual::Part(this,RootComponent,TEXT("Plane"),{0,0,8},FVector(BlastRadius/40,BlastRadius/40,1),FLinearColor::White);
    Warning->SetCastShadow(false);if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_Ring.M_Ring"))){WarningMaterial=UMaterialInstanceDynamic::Create(M,this);Warning->SetMaterial(0,WarningMaterial);WarningMaterial->SetVectorParameterValue(TEXT("Tint"),bFusion ? FLinearColor(1,.86f,.38f) : FLinearColor(1,.42f,.035f));WarningMaterial->SetScalarParameterValue(TEXT("Opacity"),.35f);WarningMaterial->SetScalarParameterValue(TEXT("Glow"),1.1f);WarningMaterial->SetScalarParameterValue(TEXT("Width"),.018f);WarningMaterial->SetScalarParameterValue(TEXT("FadeDistance"),3);}
    if(auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)SetActorRotation(FRotator(0,(PC->PlayerCameraManager->GetCameraLocation()-GetActorLocation()).Rotation().Yaw,0));
}
void APigstyWarhead::ApplyBand(int32 Index)
{
    const bool Candidate=!Game->Balance->CandidateVersion.IsEmpty();
    const float Radius=BlastRadius*(Index+1)/3.f,Scale=Index==0 ? 1.f : Index==1 ? .5f : .25f;
    if(Candidate && Index==0)for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive()){const float D=FVector::Dist2D(E->GetActorLocation(),GetActorLocation());if(D<=BlastRadius)DetonationDistances.Add(E,D);}
    TArray<APigstyGameMode::FAreaHit> Hits;const auto Targets=Game->Invaders;for(APigstyInvader* E:Targets)if(E && E->IsAlive() && !Struck.Contains(E)){
        const float* Saved=Candidate ? DetonationDistances.Find(E) : nullptr;
        if(Candidate && !Saved)continue;const float D=Saved ? *Saved : FVector::Dist2D(E->GetActorLocation(),GetActorLocation());if(D>Radius)continue;
        float Factor=Scale;if(Candidate){const float Core=bFusion ? 90 : 65;Factor=D<=Core ? 1.f : D<=200 ? .35f+.65f*FMath::Square(1-(D-Core)/(200-Core)) : .15f+.2f*FMath::Square(1-(D-200)/FMath::Max(1.f,BlastRadius-200));}
        if(auto* R=PigstyTelemetry::Get(this)){auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("attack"),double(CombatContext.Attack));O->SetNumberField(TEXT("target"),E->GetUniqueID());O->SetNumberField(TEXT("distance"),D);O->SetNumberField(TEXT("factor"),Factor);O->SetNumberField(TEXT("band"),Index);O->SetNumberField(TEXT("target_x"),E->GetActorLocation().X);O->SetNumberField(TEXT("target_y"),E->GetActorLocation().Y);R->Detail(TEXT("nuclear_hit"),CombatContext.Source,O);}Struck.Add(E);Hits.Add({E,HitDamage*Factor});
    }
    Game->ResolveAreaHits(Hits,CombatContext,GetUniqueID(),true);
    if(Index==0){if(auto* R=PigstyTelemetry::Get(this)){auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("attack"),double(CombatContext.Attack));O->SetNumberField(TEXT("x"),GetActorLocation().X);O->SetNumberField(TEXT("y"),GetActorLocation().Y);O->SetBoolField(TEXT("fusion"),bFusion);O->SetNumberField(TEXT("targets_in_radius"),DetonationDistances.Num());O->SetStringField(TEXT("miss_reason"),DetonationDistances.IsEmpty() ? TEXT("no_live_target_at_detonation") : TEXT(""));R->Detail(TEXT("nuclear_detonated"),CombatContext.Source,O);}Body->SetVisibility(false);Game->FX(TEXT("NuclearBlast"),GetActorLocation()+FVector(0,0,65),bFusion ? FLinearColor(1,.85f,.42f,.85f) : FLinearColor(1,.65f,.16f,.8f),bFusion ? 6.f : 4.2f);Game->PlaySound(bFusion ? TEXT("solar_blast") : TEXT("nuclear_blast"),bFusion ? .75f : .68f);
        if(FApp::CanEverRender())if(auto* M=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/FX/NuclearMushroom_Low.NuclearMushroom_Low"))){
            Cloud=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),FVector::ZeroVector,FVector(1),FLinearColor::White);Cloud->SetStaticMesh(M);Cloud->SetCastShadow(false);Cloud->SetCanEverAffectNavigation(false);Cloud->ComponentTags.Add(TEXT("NuclearCloud"));
            if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_NuclearSmoke.M_NuclearSmoke"))){CloudMaterial=UMaterialInstanceDynamic::Create(Mat,this);for(int I=0;I<Cloud->GetNumMaterials();++I)Cloud->SetMaterial(I,CloudMaterial);}
        }
    }
}
void APigstyWarhead::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused() || Delta<=0 || IsActorBeingDestroyed())return;
    const bool Active=Game && Game->State()->Phase==EPigstyPhase::WaveActive;
    if(!Game || (!Active && NextBand==0)){Destroy();return;}Age+=Delta;
    if(auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager){const FVector Facing=PC->PlayerCameraManager->GetCameraLocation()-GetActorLocation();if(!Facing.IsNearlyZero())SetActorRotation(FRotator(0,Facing.Rotation().Yaw,0));}
    if(Active){while(NextBand<3 && Age>=Fuse+NextBand*(Game->Balance->CandidateVersion.IsEmpty() ? .35f : .225f))ApplyBand(NextBand++);}
    else NextBand=3; // An exploded cloud may fade between waves, without damaging the next wave.
    if(NextBand==0){
        Flash=FMath::Fmod(Age*2+Age*Age/Fuse,1.f)<.32f ? 1.f : 0.f;
        const float Pulse=.18f+Flash*.42f;
        if(WarningMaterial)WarningMaterial->SetScalarParameterValue(TEXT("Opacity"),Pulse);
        if(GlowMaterial){GlowMaterial->SetScalarParameterValue(TEXT("Glow"),.08f+Age/Fuse*.10f);GlowMaterial->SetScalarParameterValue(TEXT("Flash"),Flash);}
        BeepClock-=Delta;if(BeepClock<=0){BeepClock=FMath::Lerp(.55f,.18f,Age/Fuse);Game->PlaySound(TEXT("click"),.12f);}
    }else{
        if(Cloud){const float Elapsed=Age-Fuse,C=FMath::Clamp(Elapsed/3.2f,0.f,1.f);Cloud->SetRelativeLocation(FVector(0,0,C*80));Cloud->SetRelativeScale3D(FVector((bFusion ? 1.45f : 1.f)*(1+FMath::Min(1.f,Elapsed/.65f)*.4f)));if(CloudMaterial)CloudMaterial->SetScalarParameterValue(TEXT("Opacity"),.78f*(1-FMath::Clamp((Elapsed-1)/2.2f,0.f,1.f)));}
        const float T=FMath::Clamp((Age-Fuse)/.7f,0.f,1.f),R=FMath::Lerp(BlastRadius/3,BlastRadius,T);Warning->SetRelativeScale3D(FVector(R/40,R/40,1));
        if(WarningMaterial){WarningMaterial->SetVectorParameterValue(TEXT("Tint"),bFusion ? FLinearColor(1,.77f,.23f) : FLinearColor(.12f,.9f,.2f));WarningMaterial->SetScalarParameterValue(TEXT("Opacity"),.55f*(1-FMath::Clamp((Age-Fuse-.7f)/.35f,0.f,1.f)));}
        if(Age>Fuse+1.05f)Warning->SetVisibility(false);
    }
    if(Age>=Fuse+3.4f)Destroy();
}

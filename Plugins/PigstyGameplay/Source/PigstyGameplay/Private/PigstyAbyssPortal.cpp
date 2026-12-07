#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"

APigstyAbyssPortal::APigstyAbyssPortal()
{
    PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("PortalRoot")));
}
void APigstyAbyssPortal::Configure(APigstyGameMode* Mode,APigstyInvader* Owner,int InLane,float InProgress,int Count)
{
    Game=Mode;Caster=Owner;Lane=InLane;Progress=InProgress;Remaining=Count;SourceName=Owner->Spec().Name.ToString();
    SetActorLocation(Game->Routes[Lane]->Position(Progress));
    if(FApp::CanEverRender()){
        Surface=NewObject<UStaticMeshComponent>(this);Surface->SetupAttachment(RootComponent);Surface->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")));Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);Surface->SetCastShadow(false);Surface->SetCanEverAffectNavigation(false);Surface->RegisterComponent();Surface->SetRelativeLocation({0,0,130});
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_AbyssPortal.M_AbyssPortal"));if(Base){Material=UMaterialInstanceDynamic::Create(Base,this);Surface->SetMaterial(0,Material);}Surface->SetWorldScale3D(FVector(.01f));
    }
}
void APigstyAbyssPortal::Tick(float Delta)
{
    Super::Tick(Delta);if(!Game || GetWorld()->IsPaused())return;Age+=Delta;
    if(!Caster.IsValid() || !Caster->IsAlive() || Remaining<=0 || Game->State()->Phase!=EPigstyPhase::WaveActive){if(CloseAge<0)CloseAge=0;}
    if(CloseAge>=0){CloseAge+=Delta;if(CloseAge>.7f){Destroy();return;}}
    const float Open=FMath::Clamp(Age/.55f,0.f,1.f),Fade=CloseAge>=0 ? 1-CloseAge/.7f : 1;
    if(Surface){FVector Normal(0,1,0);if(auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager)Normal=(PC->PlayerCameraManager->GetCameraLocation()-GetActorLocation()).GetSafeNormal2D();
        Surface->SetWorldRotation(FRotationMatrix::MakeFromZ(Normal).Rotator());Surface->SetWorldScale3D(FVector(2.45f*Open*Fade));if(Material)Material->SetScalarParameterValue(TEXT("Opacity"),.82f*Open*Fade);
    }
    if(FMath::FloorToInt((Age-Delta)*2)!=FMath::FloorToInt(Age*2) && CloseAge<0)Game->FX(TEXT("PortalSpark"),GetActorLocation()+FVector(0,0,15),FLinearColor(.6f,.3f,1,.5f),1,this);
}

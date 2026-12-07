#include "PigstyFrontend.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "PigstyWorld.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Animation/AnimationAsset.h"
#include "Input/Reply.h"
#include "ContentStreaming.h"
#include "Widgets/SWidget.h"

APigstyShowcase::APigstyShowcase()
{
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Stage"));
    Visual=CreateDefaultSubobject<USceneComponent>(TEXT("Display"));Visual->SetupAttachment(RootComponent);
    Capture=CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CatalogCamera"));Capture->SetupAttachment(RootComponent);
    Capture->bCaptureEveryFrame=false;Capture->bCaptureOnMovement=false;Capture->FOVAngle=35;
    Capture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Capture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Capture->PostProcessSettings.bOverride_AutoExposureMethod=true;Capture->PostProcessSettings.AutoExposureMethod=EAutoExposureMethod::AEM_Manual;
    Capture->PostProcessSettings.bOverride_AutoExposureBias=true;Capture->PostProcessSettings.AutoExposureBias=0;
    Capture->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;Capture->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
}
UStaticMeshComponent* APigstyShowcase::Piece(UStaticMesh* Mesh,FVector Offset,FVector Scale,FRotator Rotation)
{
    if(!Mesh)return nullptr;
    auto* C=NewObject<UStaticMeshComponent>(this);C->SetupAttachment(Visual);C->SetStaticMesh(Mesh);C->SetRelativeLocation(Offset);C->SetRelativeScale3D(Scale);C->SetRelativeRotation(Rotation);
    C->bForceMipStreaming=true;C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetVisibleInSceneCaptureOnly(true);C->RegisterComponent();Capture->ShowOnlyComponent(C);return C;
}
void APigstyShowcase::Present(UPigstyBalance* Data,int32 Entry,bool Character,int32 Tier,int32 Branch)
{
    Balance=Data;Item=Entry;Rank=Tier;bCharacter=Character;SetActorLocation(FVector(0,0,15000));
    if(!Target){Target=NewObject<UTextureRenderTarget2D>(this);Target->ClearColor=FLinearColor(.89f,.92f,.83f);Target->InitAutoFormat(1024,1024);Capture->TextureTarget=Target;}
    if(Character && Entry>0)
    {
        const auto& S=Data->Invader(static_cast<EInvaderKind>(Entry-1));
        if(Tier==5){auto* Crown=PigstyVisual::Part(this,Visual,TEXT("Cylinder"),{0,0,162},{.48f,.48f,.065f},FLinearColor(1,.72f,.2f));Crown->SetVisibleInSceneCaptureOnly(true);Capture->ShowOnlyComponent(Crown);}
        if(auto* M=S.Mesh.LoadSynchronous()){
            Skin=NewObject<USkeletalMeshComponent>(this);Skin->SetupAttachment(Visual);Skin->SetSkeletalMesh(M);Skin->SetRelativeTransform(FTransform(S.MeshRotation,S.MeshOffset,S.MeshScale));
            Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);Skin->bComponentUseFixedSkelBounds=true;Skin->bForceMipStreaming=true;Skin->SetVisibleInSceneCaptureOnly(true);Skin->RegisterComponent();Skin->SetComponentTickEnabled(false);Capture->ShowOnlyComponent(Skin);Pose(0);
        }else Piece(S.StaticMesh.LoadSynchronous(),S.MeshOffset,S.MeshScale,S.MeshRotation);
    }
    else if(Character)Piece(Data->PigStaticMesh.LoadSynchronous(),Data->PigMeshOffset,Data->PigMeshScale,Data->PigMeshRotation);
    else
    {
        const auto& S=Data->Defense(static_cast<EDefenseKind>(Entry));Piece(S.BaseMesh.LoadSynchronous(),S.MeshOffset,S.MeshScale,S.MeshRotation);
        auto Scale=S.MeshScale;if(Entry==0)Scale.Z*=1+(Tier-1)*.15f;
        auto* Main=Piece(S.Mesh.LoadSynchronous(),S.MeshOffset,Scale,S.MeshRotation);
        if(Main && Entry==5 && Tier>=3 && Branch==2)if(auto* M=LoadObject<UMaterialInterface>(nullptr,Tier>=5 ? TEXT("/Game/Pigsty/Materials/M_EmperorWax.M_EmperorWax") : Tier==4 ? TEXT("/Game/Pigsty/Materials/M_RoyalWax.M_RoyalWax") : TEXT("/Game/Pigsty/Materials/M_QueenWax.M_QueenWax")))Main->SetMaterial(0,M);
        if(Entry==2 && S.Mesh.IsNull())for(int Side:{-1,1}){
            auto* C=Piece(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")),FVector(Side*42,0,55),FVector(.8f,1.5f,1),FRotator::ZeroRotator);if(C)PigstyVisual::Tint(C,S.Color);
        }
        if(Entry==0 && Tier>1)for(int I=0;I<(Tier-1)*2;++I)Piece(Data->CornPickupMesh.LoadSynchronous(),FVector(I%2?40:-40,I/2?35:-35,75+I*13),Data->CornPickupScale*.62f,Data->CornPickupRotation);
        for(UStaticMeshComponent* Decor:PigstyVisual::TierDecor(this,Visual,Visual,static_cast<EDefenseKind>(Entry),Tier,Branch,&S)){Decor->SetVisibleInSceneCaptureOnly(true);Capture->ShowOnlyComponent(Decor);}
    }
    FBox Box(ForceInit);TArray<USceneComponent*> Children;Visual->GetChildrenComponents(true,Children);
    for(auto* Child:Children)if(auto* Primitive=Cast<UPrimitiveComponent>(Child))Box+=Primitive->CalcBounds(Primitive->GetComponentTransform()).GetBox();
    Focus=Box.IsValid ? Box.GetCenter() : GetActorLocation()+FVector(0,0,90);
    BaseDistance=FMath::Max(230.f,float(Box.GetExtent().Size())/FMath::Tan(FMath::DegreesToRadians(17.5f))*1.15f);
    auto* Floor=Piece(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder")),FVector(0,0,-5),FVector(2.5f,2.5f,.08f),FRotator::ZeroRotator);if(Floor)PigstyVisual::Tint(Floor,FLinearColor(.70f,.76f,.58f));
    Backdrop=Piece(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")),FVector::ZeroVector,FVector(20),FRotator::ZeroRotator);
    if(Backdrop){Backdrop->SetCastShadow(false);if(auto* Sky=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_Sky.M_Sky"))){auto* Background=UMaterialInstanceDynamic::Create(Sky,this);Background->SetVectorParameterValue(TEXT("SkyColor"),FLinearColor(.70f,.78f,.63f));Backdrop->SetMaterial(0,Background);}}
    ResetView();Step(.033f);
}
void APigstyShowcase::ResetView(){Yaw=bCharacter ? 0 : 20;Pitch=13;Distance=GoalDistance=BaseDistance;}
void APigstyShowcase::Orbit(FVector2D D){Yaw+=D.X*.45f;Pitch=FMath::Clamp(Pitch-D.Y*.3f,-10.f,55.f);}
void APigstyShowcase::Zoom(float D){GoalDistance=FMath::Clamp(GoalDistance*FMath::Exp(-D*.14f),BaseDistance*.65f,BaseDistance*1.8f);}
void APigstyShowcase::Pose(int32 I)
{
    if(!Skin || !Balance || Item<1)return;const auto& S=Balance->Invader(static_cast<EInvaderKind>(Item-1));auto* Clip=(I==1 ? S.Walk : I==2 ? S.Attack : I==3 ? S.Block : I==4 ? S.Run : I==5 ? S.BlockAlt : I==6 && !S.Skill.IsNull() ? S.Skill : S.Idle).LoadSynchronous();if(Clip)Skin->PlayAnimation(Clip,true);
}
void APigstyShowcase::Demo()
{
    DemoAge=0;Pose(2);
    if(!DemoPlane){DemoPlane=Piece(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")),FVector(0,0,8),FVector(3),FRotator::ZeroRotator);
        if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_FX.M_FX"))){DemoMaterial=UMaterialInstanceDynamic::Create(M,this);DemoPlane->SetMaterial(0,DemoMaterial);}}
    if(DemoMaterial){const bool Heal=bCharacter && Item==5;DemoMaterial->SetVectorParameterValue(TEXT("Tint"),Heal ? FLinearColor(.2f,.9f,.65f) : FLinearColor(1,.7f,.2f));
        if(auto* T=LoadObject<UTexture>(nullptr,Heal ? TEXT("/Game/Pigsty/FX/HealingSigil.HealingSigil") : TEXT("/Game/Pigsty/FX/ImpactBurst.ImpactBurst")))DemoMaterial->SetTextureParameterValue(TEXT("Mask"),T);}
}
void APigstyShowcase::Step(float Delta)
{
    if(Skin){Skin->TickAnimation(Delta,false);Skin->RefreshBoneTransforms();}
    DemoAge+=Delta;if(DemoPlane){DemoPlane->SetVisibility(DemoAge<2);if(DemoMaterial)DemoMaterial->SetScalarParameterValue(TEXT("Opacity"),FMath::Clamp(1-DemoAge/2,0.f,.65f));DemoPlane->SetRelativeScale3D(FVector(1+DemoAge));}
    Distance=FMath::FInterpTo(Distance,GoalDistance,Delta,10);
    const FVector Offset=FRotator(Pitch,Yaw,0).Vector()*Distance;Capture->SetWorldLocation(Focus+Offset);Capture->SetWorldRotation((-Offset).Rotation());
    if(Backdrop){const FVector Behind=Focus-Offset.GetSafeNormal()*250;Backdrop->SetWorldLocation(Behind);Backdrop->SetWorldRotation(FRotationMatrix::MakeFromZ(Focus+Offset-Behind).Rotator());Backdrop->SetWorldScale3D(FVector(BaseDistance*.025f));}
    IStreamingManager::Get().AddViewInformation(Focus+Offset,1024,1024/FMath::Tan(FMath::DegreesToRadians(17.5f)),1.f,false,.1f,this);
    Clock+=Delta;if(Clock>=1.f/30){Clock=0;Capture->CaptureScene();}
}
TSharedRef<SWidget> UPigstyModelView::RebuildWidget(){Image=WidgetTree->ConstructWidget<UImage>();WidgetTree->RootWidget=Image;return Super::RebuildWidget();}
void UPigstyModelView::Present(UPigstyBalance* B,int32 I,bool C,int32 T,int32 Branch)
{
    if(Showcase)Showcase->Destroy();Showcase=GetWorld()->SpawnActor<APigstyShowcase>();Showcase->Present(B,I,C,T,Branch);
    if(Image){FSlateBrush Brush;Brush.SetResourceObject(Showcase->Target);Brush.ImageSize=FVector2D(1024);Image->SetBrush(Brush);}
}
void UPigstyModelView::NativeTick(const FGeometry& G,float D){Super::NativeTick(G,D);if(Showcase)Showcase->Step(FMath::Clamp(float(FApp::GetDeltaTime()),0.f,.05f));}
void UPigstyModelView::NativeDestruct(){if(Showcase){Showcase->Destroy();Showcase=nullptr;}Super::NativeDestruct();}
FReply UPigstyModelView::NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent& E){if(E.GetEffectingButton()==EKeys::LeftMouseButton){bDragging=true;return FReply::Handled().CaptureMouse(TakeWidget());}return FReply::Unhandled();}
FReply UPigstyModelView::NativeOnMouseButtonUp(const FGeometry&,const FPointerEvent& E){if(E.GetEffectingButton()==EKeys::LeftMouseButton){bDragging=false;return FReply::Handled().ReleaseMouseCapture();}return FReply::Unhandled();}
FReply UPigstyModelView::NativeOnMouseMove(const FGeometry&,const FPointerEvent& E){if(bDragging && Showcase){Showcase->Orbit(E.GetCursorDelta());return FReply::Handled();}return FReply::Unhandled();}
FReply UPigstyModelView::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& E){if(Showcase)Showcase->Zoom(E.GetWheelDelta());return FReply::Handled();}

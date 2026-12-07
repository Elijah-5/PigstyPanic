#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/ComboBoxString.h"
#include "GameFramework/Actor.h"
#include "PigstyTypes.h"
#include "PigstyFrontend.generated.h"

class UBorder;class UVerticalBox;class UTextBlock;class UImage;class USceneCaptureComponent2D;class UTextureRenderTarget2D;class USkeletalMeshComponent;class USceneComponent;class UStaticMeshComponent;class UMaterialInstanceDynamic;
UENUM()
enum class EPigstyPage:uint8 {None,Home,Levels,Defenses,Characters};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyMapPreview:public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<UPigstyBalance> Data;
    int32 MapIndex=0;
    virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyShowcase:public AActor
{
    GENERATED_BODY()
public:
    APigstyShowcase();
    void Present(UPigstyBalance* Data,int32 Entry,bool Character,int32 Tier,int32 Branch);
    void Step(float Delta);
    void Orbit(FVector2D Delta);
    void Zoom(float Delta);
    void ResetView();
    void Pose(int32 Index);
    void Demo();
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Target;
private:
    UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Capture;
    UPROPERTY() TObjectPtr<USceneComponent> Visual;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Skin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DemoPlane;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Backdrop;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DemoMaterial;
    UPROPERTY() TObjectPtr<UPigstyBalance> Balance;
    int32 Item=0,Rank=1;bool bCharacter=false;
    FVector Focus;float BaseDistance=400,Distance=400,GoalDistance=400,Yaw=20,Pitch=13,Clock=0,DemoAge=10;
    UStaticMeshComponent* Piece(UStaticMesh* Mesh,FVector Offset,FVector Scale,FRotator Rotation);
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyModelView:public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<APigstyShowcase> Showcase;
    void Present(UPigstyBalance*,int32 Entry,bool Character,int32 Tier,int32 Branch);
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry&,float) override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnMouseMove(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnMouseWheel(const FGeometry&,const FPointerEvent&) override;
private:
    UPROPERTY() TObjectPtr<UImage> Image;
    bool bDragging=false;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyNavButton:public UButton
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<class UPigstyFrontend> OwnerPage;
    FName Action;int32 Value=0;
    UFUNCTION() void Choose();
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyPoseCombo:public UComboBoxString
{
    GENERATED_BODY()
public:
    UPigstyPoseCombo(const FObjectInitializer& Initializer);
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyFrontend:public UUserWidget
{
    GENERATED_BODY()
public:
    void Open(EPigstyPage Page);
    void Back();
    void HidePage(){Close();}
    void Choose(FName Action,int32 Value=0);
    UFUNCTION() void AnimationChosen(FString Option,ESelectInfo::Type Selection);
    bool IsOpen()const{return Page!=EPigstyPage::None;}
    EPigstyPage CurrentPage()const{return Page;}
    UPROPERTY() TObjectPtr<UPigstyModelView> ModelView;
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeDestruct() override;
private:
    EPigstyPage Page=EPigstyPage::None;
    TArray<EPigstyPage> BackStack;
    bool bPriorPause=false,bControls=false,bDetailsExpanded=false;
    int32 SelectedLevel=1,SelectedEntry=0,Tier=1,Branch=0;
    UPROPERTY() TObjectPtr<UBorder> Host;
    UPROPERTY() TObjectPtr<class UScaleBox> HomeArtwork;
    UPROPERTY() TObjectPtr<UTextBlock> Detail;
    void RenderHome();
    void Metric(class UPanelWidget*,FName Icon,const FString& Value,const FString& Hint);
    void Render();
    void Close();
    UTextBlock* Text(class UPanelWidget*,const FString&,int32 Size=16,FLinearColor Color=FLinearColor(.08f,.18f,.12f));
    UPigstyNavButton* Button(class UPanelWidget*,const FString&,FName,int32 Value=0,bool Enabled=true,bool Active=false);
    UWidget* Picture(FName,float Size,bool Silhouette=false);
};

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PigstyTelemetry.h"
#include "PigstyEffects.generated.h"
class APigstyGameMode;class APigstyInvader;enum class EPigstyPriority:uint8;
struct FPigstyMiniPumpkin {FPigstyCombatContext CombatContext;TWeakObjectPtr<APigstyInvader> Target;FVector Start,End;float Age=0,Damage=0;int32 Instance=INDEX_NONE;};
class UStaticMeshComponent;class UInstancedStaticMeshComponent;class UMaterialInstanceDynamic;class UMaterialInterface;class UStaticMesh;class USceneCaptureComponent2D;
USTRUCT()
struct FPigstyEffectSlot
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Material;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SpriteMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RingMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeamMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CrossMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShieldMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SigilMID;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> FractureMID;
    UPROPERTY() TWeakObjectPtr<AActor> Follow;
    UPROPERTY() TWeakObjectPtr<AActor> EndFollow;
    FName Kind;FVector Start,End,FollowOffset,EndOffset;float Age=100,Life=1,Size=1,Aspect=1,Opacity=1,Seed=0;uint8 Priority=0;bool bRing=false,bLink=false,bCross=false,bGround=false,bMote=false,bShield=false,bSigil=false,bFeather=false;
};
UCLASS()
class PIGSTYGAMEPLAY_API APigstyEffects:public AActor
{
    GENERATED_BODY()
public:
    APigstyEffects();
    void Emit(FName Kind,FVector Position,FLinearColor Color,float Size,AActor* Follow=nullptr,FVector End=FVector::ZeroVector,AActor* EndFollow=nullptr,float Delay=0);
    virtual void Tick(float Delta) override;
    int32 ActiveCount()const;
    // A shared, fixed ring for all queens; fade runs in the material, not on CPU per echo.
    void QueenEcho(const FTransform& Body,const FTransform& Stinger);
    void LaunchCluster(APigstyGameMode* Game,FVector Center,float Radius,int32 Count,float Damage,EPigstyPriority Priority,const FPigstyCombatContext& Context=FPigstyCombatContext(),APigstyInvader* Excluded=nullptr);
    void UpdateCluster(float Delta);
    int32 ClusterActiveCount() const {return MiniPumpkins.Num();}
    TArray<FPigstyMiniPumpkin> MiniPumpkins;
    TWeakObjectPtr<APigstyGameMode> ClusterGame;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> ClusterInstances;
    TBitArray<> ClusterUsed;
    int32 QueenEchoCapacity()const;
private:
    UPROPERTY() TArray<FPigstyEffectSlot> Slots;
    UPROPERTY() TObjectPtr<UStaticMesh> Plane;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UMaterialInterface> SpriteMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> RingMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> BeamMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> CrossMaterial;
    UPROPERTY() TObjectPtr<UStaticMesh> ShieldMesh;
    UPROPERTY() TObjectPtr<UMaterialInterface> ShieldMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> SigilMaterial;
    UPROPERTY() TObjectPtr<UMaterialInterface> FractureMaterial;
    int32 Serial=0;
    UPROPERTY() TMap<FName,TObjectPtr<class UTexture>> Textures;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> QueenBodies;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> QueenNeedles;
    int32 EchoCursor=0;
    float EchoUntil=0;
    bool bEchoDirty=false;
    bool bEchoVisible=false;
};

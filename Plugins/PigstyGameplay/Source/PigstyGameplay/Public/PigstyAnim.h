#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "PigstyAnim.generated.h"
class UAnimSequenceBase;
UCLASS(Transient)
class PIGSTYGAMEPLAY_API UPigstyHumanoidAnim : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> IdleClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> WalkClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> AttackClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> BaseAttackClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> SkillClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> BlockClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> BlockAltClip;
    UPROPERTY(Transient) TObjectPtr<UAnimSequenceBase> RunClip;
    float GroundSpeed=0,AttackPeriod=1.2f;
    bool Walking=false,Attacking=false,Blocking=false,AlternateBlock=false;
    bool UpperBodyOnly=false;
    int32 AttackSerial=0;
    virtual void NativeInitializeAnimation() override;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override;
};

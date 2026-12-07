#include "PigstyAnim.h"
#include "PigstyWorld.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_SequencePlayer.h"
#include "Animation/AnimSequenceBase.h"
#include "AnimNodes/AnimNode_TwoWayBlend.h"
#include "AnimNodes/AnimNode_LayeredBoneBlend.h"

struct FPigstyAnimProxy : FAnimInstanceProxy
{
    FAnimNode_SequencePlayer_Standalone Idle,Walk,Run,Attack,Block;
    FAnimNode_TwoWayBlend Gait,Locomotion,Root,Final;
    FAnimNode_LayeredBoneBlend Upper;
    bool WasBlocking=false,WasAttacking=false;
    int32 LastAttackSerial=0;
    FPigstyAnimProxy(UAnimInstance* Instance):FAnimInstanceProxy(Instance)
    {
        Locomotion.A.SetLinkNode(&Idle);Gait.A.SetLinkNode(&Walk);Gait.B.SetLinkNode(&Run);Locomotion.B.SetLinkNode(&Gait);Root.A.SetLinkNode(&Locomotion);Root.B.SetLinkNode(&Attack);Final.A.SetLinkNode(&Root);Final.B.SetLinkNode(&Block);
        Upper.BasePose.SetLinkNode(&Locomotion);Upper.BlendPoses.SetNum(1);Upper.BlendPoses[0].SetLinkNode(&Attack);Upper.BlendWeights.Init(0,1);
        FInputBlendPose Layer;FBranchFilter Filter;Filter.BoneName=TEXT("Spine");Filter.BlendDepth=2;Layer.BranchFilters.Add(Filter);Upper.LayerSetup.Add(Layer);Upper.bMeshSpaceRotationBlend=true;
    }
    virtual void Initialize(UAnimInstance* Instance) override
    {
        auto* A=CastChecked<UPigstyHumanoidAnim>(Instance);
        if(A->UpperBodyOnly)Final.A.SetLinkNode(&Upper);
        Idle.SetSequence(A->IdleClip);Walk.SetSequence(A->WalkClip);Run.SetSequence(A->RunClip ? A->RunClip : A->WalkClip);Attack.SetSequence(A->AttackClip);Block.SetSequence(A->BlockClip ? A->BlockClip : A->IdleClip);
        Idle.SetLoopAnimation(true);Walk.SetLoopAnimation(true);Run.SetLoopAnimation(true);Attack.SetLoopAnimation(true);Block.SetLoopAnimation(true);
        FAnimInstanceProxy::Initialize(Instance);
    }
    virtual void PreUpdate(UAnimInstance* Instance,float Delta) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Delta);auto* A=CastChecked<UPigstyHumanoidAnim>(Instance);
        Locomotion.Alpha=FMath::FInterpConstantTo(Locomotion.Alpha,A->Walking ? 1.f : 0.f,Delta,1/.15f);
        Root.Alpha=FMath::FInterpConstantTo(Root.Alpha,A->Attacking ? 1.f : 0.f,Delta,1/.15f);
        Upper.BlendWeights[0]=Root.Alpha;
        if(A->AttackSerial!=LastAttackSerial || (A->Attacking && !WasAttacking)){Attack.SetAccumulatedTime(0);LastAttackSerial=A->AttackSerial;}
        WasAttacking=A->Attacking;
        if(Idle.GetSequence()!=A->IdleClip)Idle.SetSequence(A->IdleClip);if(Walk.GetSequence()!=A->WalkClip)Walk.SetSequence(A->WalkClip);if(Attack.GetSequence()!=A->AttackClip)Attack.SetSequence(A->AttackClip);
        if(Run.GetSequence()!=(A->RunClip ? A->RunClip : A->WalkClip))Run.SetSequence(A->RunClip ? A->RunClip : A->WalkClip);
        const auto BlockSequence=A->AlternateBlock && A->BlockAltClip ? A->BlockAltClip : A->BlockClip ? A->BlockClip : A->IdleClip;
        if(Block.GetSequence()!=BlockSequence)Block.SetSequence(BlockSequence);
        Gait.Alpha=FMath::FInterpConstantTo(Gait.Alpha,A->GroundSpeed>155 && A->RunClip ? 1.f : 0.f,Delta,1/.18f);
        Run.SetPlayRate(FMath::Clamp(A->GroundSpeed/190.f,.01f,2.2f));
        if(A->AttackClip)Attack.SetPlayRate(FMath::Clamp(A->AttackClip->GetPlayLength()/FMath::Max(.2f,A->AttackPeriod),.25f,3.f));
        const bool Blocking=A->Blocking && A->BlockClip;if(Blocking && !WasBlocking)Block.SetAccumulatedTime(0);WasBlocking=Blocking;
        Final.Alpha=FMath::FInterpConstantTo(Final.Alpha,Blocking ? 1.f : 0.f,Delta,1/.15f);
        Walk.SetPlayRate(FMath::Clamp(A->GroundSpeed/120.f,.01f,2.2f));
    }
    virtual FAnimNode_Base* GetCustomRootNode() override{return &Final;}
    virtual void GetCustomNodes(TArray<FAnimNode_Base*>& Out) override{Out={&Idle,&Walk,&Run,&Attack,&Block,&Gait,&Locomotion,&Root,&Upper,&Final};}
};
void UPigstyHumanoidAnim::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();if(auto* E=Cast<APigstyInvader>(GetOwningActor()))
    {SkillClip=Cast<UAnimSequenceBase>(E->Spec().Skill.LoadSynchronous());UpperBodyOnly=E->Kind==EInvaderKind::Saboteur && !SkillClip;IdleClip=Cast<UAnimSequenceBase>(E->Spec().Idle.LoadSynchronous());WalkClip=Cast<UAnimSequenceBase>(E->Spec().Walk.LoadSynchronous());AttackClip=BaseAttackClip=Cast<UAnimSequenceBase>(E->Spec().Attack.LoadSynchronous());BlockClip=Cast<UAnimSequenceBase>(E->Spec().Block.LoadSynchronous());BlockAltClip=Cast<UAnimSequenceBase>(E->Spec().BlockAlt.LoadSynchronous());RunClip=Cast<UAnimSequenceBase>(E->Spec().Run.LoadSynchronous());}
}
FAnimInstanceProxy* UPigstyHumanoidAnim::CreateAnimInstanceProxy(){return new FPigstyAnimProxy(this);}
void UPigstyHumanoidAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* P){delete P;}

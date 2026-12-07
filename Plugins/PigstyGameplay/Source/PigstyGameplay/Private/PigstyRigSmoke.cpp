#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunRigChecks()
{
    if(SmokeScenario!=TEXT("rig-binding") && SmokeScenario!=TEXT("rig-preview"))return false;
    if(!Pig || SmokeAge<.3f)return true;
    if(SmokeScenario==TEXT("rig-binding"))
    {
        if(SmokeStep++)return true;bTestUnlocks=true;bool Hierarchy=true,Clips=true;float Worst=0;
        for(int K=0;K<6;++K){auto* Unit=SpawnInvader(static_cast<EInvaderKind>(K),0);auto* Skin=Unit->FindComponentByClass<USkeletalMeshComponent>();const auto& S=Unit->Spec();
            if(!Skin){Hierarchy=false;Clips=false;continue;}Hierarchy&=Skin->GetNumBones()>=72 && Skin->GetBoneIndex(TEXT("LeftFoot"))!=INDEX_NONE && Skin->GetBoneIndex(TEXT("RightFoot"))!=INDEX_NONE;
            for(auto Ref:{S.Idle,S.Walk,S.Run,S.Attack,S.Block,S.BlockAlt}){auto* Clip=Cast<UAnimSequenceBase>(Ref.LoadSynchronous());Clips&=Clip && Clip->GetSkeleton()==Skin->GetSkeletalMeshAsset()->GetSkeleton();}
            Skin->SetAnimationMode(EAnimationMode::AnimationSingleNode);Skin->PlayAnimation(S.Run.LoadSynchronous(),false);
            FQuat Previous[2];FVector Start[2];float Turn=0,Travel=0;const FName Feet[]={TEXT("LeftFoot"),TEXT("RightFoot")};
            for(int F=0;F<20;++F){Skin->SetPosition(F/30.f,false);Skin->TickAnimation(0,false);Skin->RefreshBoneTransforms();for(int Side=0;Side<2;++Side){const FQuat Q=Skin->GetBoneQuaternion(Feet[Side],EBoneSpaces::ComponentSpace);const FVector P=Skin->GetBoneLocation(Feet[Side],EBoneSpaces::WorldSpace);if(F==0)Start[Side]=P;else{Turn=FMath::Max(Turn,FMath::RadiansToDegrees(Previous[Side].AngularDistance(Q)));Travel=FMath::Max(Travel,FVector::Distance(P,Start[Side]));}Previous[Side]=Q;}}
            UE_LOG(LogTemp,Display,TEXT("PIGSTY_RIG_UNIT %d turn=%.2f world_travel=%.2f scale=%.3f"),K,Turn,Travel,S.MeshScale.X);Worst=FMath::Max(Worst,Turn);SmokeAssert(Turn>5 && Turn<75 && Travel>3,FString::Printf(TEXT("full-hierarchy unit %d runs with moving feet and no abrupt flips"),K));
        }
        SmokeAssert(Hierarchy,TEXT("all six models use the supplied full 72-bone hierarchy"));SmokeAssert(Clips,TEXT("all 36 full-amplitude clips match their model skeleton"));UE_LOG(LogTemp,Display,TEXT("PIGSTY_FULL_RIG_MAX_TURN %.2f"),Worst);FinishSmoke();return true;
    }
    auto* PC=Cast<APigstyController>(Pig->GetController());auto* UI=PC && PC->Interface ? PC->Interface->Frontend.Get() : nullptr;if(!UI)return true;
    auto Select=[&](int Entry){bTestUnlocks=true;UI->Open(EPigstyPage::Characters);UI->Choose(TEXT("Entry"),Entry);UI->Choose(TEXT("Pose"),4);};
    auto Capture=[&](const TCHAR* Name){FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(File)/(FString(Name)+TEXT(".png")),true,false);};
    if(SmokeStep==0){Select(1);++SmokeStep;}
    else if(SmokeStep==1 && SmokeAge>1.5f){Capture(TEXT("RigFarmhand1"));++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>1.8f){Capture(TEXT("RigFarmhand2"));++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>2.1f){Capture(TEXT("RigFarmhand3"));++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>2.4f){Select(2);++SmokeStep;}
    else if(SmokeStep==5 && SmokeAge>3.7f){Capture(TEXT("RigRunner1"));++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>4.f){Capture(TEXT("RigRunner2"));++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>4.3f){Capture(TEXT("RigRunner3"));++SmokeStep;}
    else if(SmokeStep==8 && SmokeAge>4.7f){SmokeAssert(UI->ModelView && UI->ModelView->Showcase,TEXT("supplied full rigs render in the character catalog"));FinishSmoke();}
    return true;
}

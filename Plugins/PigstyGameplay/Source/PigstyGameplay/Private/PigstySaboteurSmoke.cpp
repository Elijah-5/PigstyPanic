#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyAnim.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunSaboteurChecks()
{
    const bool Rules=SmokeScenario==TEXT("saboteur-rules"),Preview=SmokeScenario==TEXT("saboteur-preview");
    if(!Rules && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    if(SmokeStep==0)
    {
        ++SmokeStep;bTestUnlocks=true;State()->Corn=10000;State()->Wave=1;State()->RemainingToSpawn=1;SpawnClock=MAX_flt;State()->SetPhase(EPigstyPhase::Preparing);
        FString Error;auto Build=[&](EDefenseKind K,FIntPoint Cell){return Grid->TryBuild(K,Cell,PigstyRules::CellToWorld(Cell,Balance->CellSize),Error);};
        auto* Patch=Build(EDefenseKind::CornPatch,{3,16});auto* Wall=Build(EDefenseKind::HayBarricade,{2,15});
        SmokeAssert(Patch && Wall,TEXT("the fixture uses legal ground and a one-cell road barricade"));
        if(!Patch || !Wall){FinishSmoke();return true;}
        State()->SetPhase(EPigstyPhase::WaveActive);Patch->Health->Initialize(2000);Wall->Health->Initialize(20000);
        auto Place=[&](EInvaderKind K,float Progress){auto* E=SpawnInvader(K,0);if(E){E->Progress=Progress;E->SetActorLocation(Routes[0]->ColumnPosition(Progress,E->Column));}return E;};
        if(Preview)Place(EInvaderKind::Heavy,410);
        auto* E=Place(EInvaderKind::Saboteur,Preview ? 300 : 350);
        if(Preview)Place(EInvaderKind::Priest,180);
        SmokeAssert(E && !E->Spec().Mesh.IsNull() && !E->Spec().Idle.IsNull() && !E->Spec().Run.IsNull() && !E->Spec().Attack.IsNull(),TEXT("the new enemy has its rig and six original-amplitude action bindings"));
        if(!E){FinishSmoke();return true;}
        if(Preview){
            auto* Skin=E->FindComponentByClass<USkeletalMeshComponent>();SmokeAssert(Skin && Skin->GetBoneIndex(TEXT("LeftLeg"))!=INDEX_NONE && Skin->GetBoneIndex(TEXT("RightLeg"))!=INDEX_NONE && Skin->GetBoneIndex(TEXT("RightHand"))!=INDEX_NONE,TEXT("the rendered saboteur has both leg chains and a throwing hand"));
            SmokeBoneMotion={E->Progress};Pig->SetActorLocation(E->GetActorLocation()+FVector(150,120,50));Pig->CameraBoom->TargetArmLength=1050;
            if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedInvader=E;
            return true;
        }
        SmokeAssert(E->FindFireTarget()==Patch,TEXT("the saboteur selects a nearby economic building without leaving its route"));
        E->FireClock=0;E->UpdateFireThrow(.01f);
        SmokeAssert(E->FireWindupRemaining==1 && E->FireTarget.Get()==Patch && E->FireThrows==0,TEXT("a one-second warning precedes the first throw"));
        const float Clock=E->FireClock;UGameplayStatics::SetGamePaused(this,true);E->UpdateFireThrow(2);Patch->ApplyBurn(6,4);const float HP=Patch->Health->Current;Patch->UpdateBurn(2);
        SmokeAssert(E->FireClock==Clock && E->FireWindupRemaining==1 && Patch->Health->Current==HP && Patch->BurnRemaining==4,TEXT("pause freezes warning, cooldown and building burn damage"));UGameplayStatics::SetGamePaused(this,false);Patch->BurnRemaining=Patch->BurnDPS=0;
        E->UpdateFireThrow(.5f);SmokeAssert(E->FireThrows==0,TEXT("no damage or projectile is dealt halfway through the warning"));E->UpdateFireThrow(.51f);
        APigstyFireCan* Can=nullptr;for(TActorIterator<APigstyFireCan> It(GetWorld());It;++It)Can=*It;
        SmokeAssert(Can && E->FireThrows==1 && Patch->Health->Current==HP,TEXT("a physical can launches without instantaneous building damage"));
        if(Can){Can->Tick(.74f);SmokeAssert(Patch->Health->Current==HP,TEXT("the can travels before its impact"));Can->Tick(.02f);}
        SmokeAssert(FMath::IsNearlyEqual(Patch->Health->Current,HP-18,.01f) && Patch->BurnDPS==6 && Patch->BurnRemaining==4,TEXT("impact deals 18 damage and applies six DPS for four seconds"));
        Patch->UpdateBurn(1);const float BurnHP=Patch->Health->Current;Patch->ApplyBurn(6,4);Patch->UpdateBurn(1);
        SmokeAssert(FMath::IsNearlyEqual(BurnHP-Patch->Health->Current,6,.01f) && Patch->BurnRemaining==3,TEXT("repeated same-strength fire refreshes duration and never doubles damage"));
        const float BeforeExpiry=Patch->Health->Current;Patch->UpdateBurn(10);
        SmokeAssert(FMath::IsNearlyEqual(BeforeExpiry-Patch->Health->Current,18,.01f) && Patch->BurnRemaining==0 && Patch->BurnDPS==0,TEXT("a large timestep clips burn damage to its remaining lifetime"));
        E->FireClock=0;E->UpdateFireThrow(.01f);Patch->Health->ApplyDamage(10000);E->UpdateFireThrow(2);
        SmokeAssert(E->FireThrows==1 && !E->FireTarget.IsValid() && E->FireWindupRemaining==0,TEXT("destroying the warned building cancels that throw safely"));
        auto* Second=Build(EDefenseKind::CornPatch,{3,16});if(Second){E->FireClock=0;E->UpdateFireThrow(.01f);E->Health->ApplyDamage(10000);E->UpdateFireThrow(2);SmokeAssert(E->FireThrows==1,TEXT("killing the saboteur during windup interrupts its attack"));Second->ApplyBurn(6,4);const float Before=Second->Health->Current;State()->SetPhase(EPigstyPhase::Preparing);Second->UpdateBurn(1);SmokeAssert(Second->Health->Current==Before && Second->BurnRemaining==0,TEXT("burns stop when the wave ends"));}
        const auto& Base=Balance->Invader(EInvaderKind::Saboteur);const auto Rank=PigstyRules::Ranked(Base,3);
        SmokeAssert(Base.MaxHealth==230 && FMath::IsNearlyEqual(Rank.FireDamage,23.4f,.01f) && FMath::IsNearlyEqual(Rank.BurnDPS,7.8f,.01f),TEXT("ranked saboteurs use the existing health and damage growth rules"));
        bool Counts=true,Intro=true,Escorts=true;int Total=0;
        for(int L=0;L<Balance->Levels.Num();++L)for(int W=0;W<Balance->Levels[L].Waves.Num();++W){const auto& Wave=Balance->Levels[L].Waves[W];int Fire=0;for(const auto& S:Wave.Spawns)if(S.Kind==EInvaderKind::Saboteur){++Fire;Intro&=L>7 || (L==7 && W>=3);const FPigstySpawn* First=Wave.Spawns.FindByPredicate([&](const FPigstySpawn& Other){return Other.Squad==S.Squad;});Escorts&=First && First->Kind==EInvaderKind::Heavy;}Counts&=Fire==Wave.Saboteurs && Wave.Total()==Wave.Spawns.Num() && (!Wave.Recovery || Fire==0);Total+=Fire;}
        SmokeAssert(Counts && Intro && Escorts && Total==32 && Balance->Levels[7].Waves[3].Saboteurs==1,TEXT("32 replacements enter sixteen late waves, first at level eight wave four, with guarded escorts and no breather raids"));
        const TArray<int32> Old={1,2,3,1,2,3};ProgressSave->HighestSeenTier=Old;MarkSeen(EInvaderKind::Saboteur,2);bool Kept=ProgressSave->HighestSeenTier.Num()==PigstyInvaderCount;for(int I=0;I<Old.Num();++I)Kept&=ProgressSave->HighestSeenTier[I]==Old[I];
        SmokeAssert(Kept && ProgressSave->HighestSeenTier[int(EInvaderKind::Saboteur)]==2,TEXT("six-entry discovery progress expands without overwriting earlier characters"));
        FinishSmoke();return true;
    }
    if(Preview && SmokeStep==1 && SmokeAge>4.15f)
    {
        APigstyInvader* E=nullptr;APigstyDefense* Patch=nullptr;for(APigstyInvader* U:Invaders)if(U->Kind==EInvaderKind::Saboteur)E=U;for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::CornPatch)Patch=D;
        auto* Skin=E ? E->FindComponentByClass<USkeletalMeshComponent>() : nullptr;auto* Anim=Skin ? Cast<UPigstyHumanoidAnim>(Skin->GetAnimInstance()) : nullptr;
        SmokeAssert(E && E->FireThrows>0 && Patch && Patch->Health->Current<2000 && Patch->BurnRemaining>0,TEXT("the live throw lands and a real building visibly burns"));
        SmokeAssert(E && E->Progress>SmokeBoneMotion[0]+40 && Anim && Anim->UpperBodyOnly,TEXT("the unit advances on its route and uses an upper-body throw over locomotion"));
        bool Finite=true;if(Skin)for(const FName Bone:{FName(TEXT("LeftFoot")),FName(TEXT("RightFoot")),FName(TEXT("Head")),FName(TEXT("RightHand"))})Finite&=!Skin->GetSocketLocation(Bone).ContainsNaN();SmokeAssert(Skin && Finite,TEXT("the rendered leg, head and hand poses remain finite"));
        FString Shot;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Shot);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Shot)/TEXT("Saboteur.png"),true,false);++SmokeStep;
    }
    if(Preview && SmokeStep==2 && SmokeAge>4.5f)FinishSmoke();
    return true;
}

#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunGuardianProjectileChecks()
{
    if(SmokeScenario!=TEXT("guardian-fire-live"))return false;
    if(!Pig || SmokeAge<.3f)return true;
    FString Requested;const bool Render=FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Requested);
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=20000;State()->SetPhase(EPigstyPhase::Preparing);SpawnClock=MAX_flt;State()->RemainingToSpawn=1;
        const float Ref=FMath::Max(1000.f,Routes[0]->Length()-1800);const FVector Center=Routes[0]->Position(Ref);
        auto Build=[&](EDefenseKind K,FIntPoint C){FString Error;const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);return Grid->TryBuild(K,C,P+FVector(180,0,0),Error);};
        float Best=MAX_flt;FIntPoint CrowCell;
        for(int X=1;X<23;++X)for(int Y=4;Y<19;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);const float D=FVector::DistSquared2D(P,Center+FVector(200,0,0));if(D<Best && Grid->ValidatePlacement(EDefenseKind::Scarecrow,C,P+FVector(180,0,0)).IsEmpty()){Best=D;CrowCell=C;}}
        auto* Crow=Best<MAX_flt ? Build(EDefenseKind::Scarecrow,CrowCell) : nullptr;
        if(!Crow){SmokeAssert(false,TEXT("live-fire guardian builds on a legal ground cell"));FinishSmoke();return true;}
        FString Error;Crow->TryUpgrade(Crow->GetActorLocation(),Error);
        Best=MAX_flt;FIntPoint VictimCell;float FireProgress=0;
        for(int X=1;X<23;++X)for(int Y=4;Y<19;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);const float D=FVector::Dist2D(P,Crow->GetActorLocation());
            if(D<=600 || D>700 || !Grid->ValidatePlacement(EDefenseKind::PumpkinMortar,C,P+FVector(180,0,0)).IsEmpty())continue;
            for(float T=100;T<Routes[0]->Length()-200;T+=50){const FVector F=Routes[0]->Position(T);const float Shot=FVector::Dist2D(F,P);
                if(Shot<450 || Shot>900 || FVector::Dist2D(F,Crow->GetActorLocation())<=1000)continue;
                const float Score=FMath::Abs(T-(Ref-800))+FVector::Dist2D(P,Center)*.1f;if(Score<Best){Best=Score;VictimCell=C;FireProgress=T;}
            }
        }
        auto* Victim=Best<MAX_flt ? Build(EDefenseKind::PumpkinMortar,VictimCell) : nullptr;
        if(!Victim){SmokeAssert(false,TEXT("live fire fixture finds a legal tower in the level-two extended cover"));FinishSmoke();return true;}
        Victim->TryUpgrade(Victim->GetActorLocation(),Error);Victim->Specialize(1,Victim->GetActorLocation(),Error);Victim->Evolve(Victim->GetActorLocation(),Error);
        // Keep this non-attacking target at its purchased normal health to isolate protection.
        Victim->SetActorTickEnabled(false);
        auto* Fire=SpawnInvader(EInvaderKind::Saboteur,0,1);Fire->Progress=FireProgress;Fire->SetActorLocation(Routes[0]->Position(FireProgress));
        State()->SetPhase(EPigstyPhase::WaveActive);
        SmokeAssert(Fire->FindFireTarget()==Victim && !Fire->TauntTarget(),TEXT("a real unchanged thrower targets the ally from outside the guardian's taunt and throw range"));
        SmokeAssert(FVector::Dist2D(Crow->GetActorLocation(),Victim->GetActorLocation())>600 && Crow->Stats().ProtectionRange==700 && Crow->Stats().GuardInterval==1.2f,TEXT("the live victim is beyond level-one cover and inside the upgraded seven-meter circle"));
        SmokeGuardShots={TEXT("time,throw,blocked,target_hp_at_launch,target_hp_after,guard_hp_at_launch,guard_hp_after,burn_remaining,cover_distance,guard_cooldown")};
        Pig->SetActorLocation((Crow->GetActorLocation()+Victim->GetActorLocation())*.5f+FVector(0,0,60));Pig->CameraBoom->TargetArmLength=1550;
        if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedDefense=Crow;
        return true;
    }
    APigstyDefense* Crow=nullptr;APigstyDefense* Victim=nullptr;APigstyInvader* Fire=nullptr;
    for(APigstyDefense* D:Defenses)if(D && D->Health->IsAlive()){if(D->Kind==EDefenseKind::Scarecrow)Crow=D;else Victim=D;}
    for(APigstyInvader* E:Invaders)if(E && E->IsAlive())Fire=E;
    if(!Crow || !Victim || !Fire){SmokeAssert(false,TEXT("normal-health live fire participants remain alive"));FinishSmoke();return true;}
    Victim->UpdateBurn(GetWorld()->GetDeltaSeconds());
    if(Fire->FireThrows>SmokeGuardThrows){SmokeGuardThrows=Fire->FireThrows;SmokeGuardTargetHP=Victim->Health->Current;SmokeGuardHP=Crow->Health->Current;}
    bool Flying=false;for(TActorIterator<APigstyFireCan> I(GetWorld());I;++I)Flying|=!I->IsActorBeingDestroyed();
    if(Render && !SmokeGuardFlightCaptured && Crow->GuardBlockCount>0){
        if(SmokeInspectCooldown<=0)SmokeInspectCooldown=SmokeAge;
        if(SmokeAge-SmokeInspectCooldown>.055f){
            FString Suffix;if(GEngine && GEngine->GameViewport){FVector2D Size;GEngine->GameViewport->GetViewportSize(Size);Suffix=FString::Printf(TEXT("_%dx%d"),int(Size.X),int(Size.Y));}
            FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Requested)/(TEXT("Guardian_ShieldThrow")+Suffix+TEXT(".png")),true,false);SmokeGuardFlightCaptured=true;
        }
    }
    if(!Flying && SmokeGuardProcessed<SmokeGuardThrows){
        const bool Blocked=Crow->GuardBlockCount>SmokeGuardBlocks;SmokeGuardBlocks=Crow->GuardBlockCount;SmokeGuardProcessed=SmokeGuardThrows;
        SmokeGuardShots.Add(FString::Printf(TEXT("%.3f,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f"),SmokeAge,SmokeGuardThrows,Blocked,SmokeGuardTargetHP,Victim->Health->Current,SmokeGuardHP,Crow->Health->Current,Victim->BurnRemaining,FVector::Dist2D(Crow->GetActorLocation(),Victim->GetActorLocation()),Crow->InterceptCooldown));
        if(Blocked)SmokeAssert(FMath::IsNearlyEqual(SmokeGuardTargetHP,Victim->Health->Current,.01f) && Victim->BurnRemaining==0 && FMath::IsNearlyEqual(SmokeGuardHP-Crow->Health->Current,12.f,.01f),TEXT("an actual thrown fire can is blocked: ally loses no life, gains no burn, guardian spends twelve durability"));
        if(Blocked && Render && SmokeStep==1){
            if(auto* PC=Cast<APigstyController>(Pig->GetController()))if(auto* UI=PC->Interface.Get()){
                const auto& Bar=UI->Toolbar->GetCachedGeometry();bool Fits=Bar.GetLocalSize().X>0;float LastRight=-1;
                for(UButton* Button:UI->BuildButtons){const auto& G=Button->GetCachedGeometry();const FVector2D A=Bar.AbsoluteToLocal(G.LocalToAbsolute(FVector2D::ZeroVector)),B=Bar.AbsoluteToLocal(G.LocalToAbsolute(G.GetLocalSize()));Fits&=A.X>=-.5f && A.Y>=-.5f && B.X<=Bar.GetLocalSize().X+.5f && B.Y<=Bar.GetLocalSize().Y+.5f && A.X>=LastRight-.5f;LastRight=B.X;}
                SmokeAssert(Fits,TEXT("all seven button hit areas fit inside the toolbar without overlap"));
            }
            SmokeStep=2;SmokeInspectProgress=SmokeAge;Fire->SetActorTickEnabled(false);
        }
    }
    if(Render && SmokeStep==2 && SmokeAge-SmokeInspectProgress>.08f){
        FString Suffix=TEXT("");if(GEngine && GEngine->GameViewport){FVector2D Size;GEngine->GameViewport->GetViewportSize(Size);Suffix=FString::Printf(TEXT("_%dx%d"),int(Size.X),int(Size.Y));}
        FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Requested)/(TEXT("Guardian_FireBlocked")+Suffix+TEXT(".png")),true,false);SmokeStep=3;
    }
    if((!Render && SmokeGuardProcessed>=8) || (Render && SmokeStep==3 && SmokeAge-SmokeInspectProgress>.65f) || SmokeAge>75){
        SmokeAssert(Crow->GuardBlockCount>0 && Crow->GuardRollCount==SmokeGuardThrows,TEXT("every actual incoming fire can inside cover gets one probability roll; unchanged probabilities produce real blocks"));
        FFileHelper::SaveStringToFile(FString::Join(SmokeGuardShots,TEXT("\n"))+TEXT("\n"),*(FPaths::ProjectSavedDir()/TEXT("Validation/GuardianFireShots.csv")));FinishSmoke();
    }
    return true;
}

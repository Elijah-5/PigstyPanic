#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Sound/SoundBase.h"

bool APigstyGameMode::RunNuclearChecks()
{
    const bool Preview=SmokeScenario==TEXT("nuclear-preview");if(!Preview && SmokeScenario!=TEXT("nuclear-rules"))return false;if(!Pig || SmokeAge<.3f)return true;
    static TWeakObjectPtr<APigstyProjectile> Shot;static TWeakObjectPtr<APigstyWarhead> Bomb;
    auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+TEXT(".png")),true,false);};
    auto FindBomb=[&](){TArray<AActor*> Found;UGameplayStatics::GetAllActorsOfClass(this,APigstyWarhead::StaticClass(),Found);for(auto* A:Found)if(!A->IsActorBeingDestroyed())return Cast<APigstyWarhead>(A);return static_cast<APigstyWarhead*>(nullptr);};
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=10000;FString Error;const FIntPoint Cell(8,13);const FVector P=PigstyRules::CellToWorld(Cell,200);auto* Mortar=Grid->TryBuild(EDefenseKind::PumpkinMortar,Cell,P+FVector(220,0,0),Error);
        bool Built=Mortar && Mortar->TryUpgrade(P,Error) && Mortar->Specialize(1,P,Error);const bool LowerLocked=Built && !Mortar->RollNuclearShell();
        const double Wallet=State()->Corn;Built=Built && Mortar->Evolve(P,Error);
        SmokeAssert(Built && LowerLocked && State()->Corn==Wallet-280,TEXT("only the Heavy specialty evolves through the real interface for 280 corn"));if(!Built){FinishSmoke();return true;}Mortar->SetActorTickEnabled(false);
        const auto S=Mortar->Stats();SmokeAssert(S.NuclearChance==.25f && S.NuclearDamage==600 && S.NuclearDelay==2.5f && S.NuclearRadius==700 && S.Damage==150 && S.Interval==6 && Mortar->Spec().EvolutionPrice(2)==0,TEXT("25-percent nuclear shells use increased fourth-tier base damage and retain the Heavy interval; Scatter has no fourth tier"));
        const auto& Spec=Mortar->Spec();SmokeAssert(Spec.Stats(1,0).Damage==50 && Spec.Stats(2,0).Damage==60 && Spec.Stats(3,1).Damage==100 && Spec.Stats(3,2).Damage==45 && S.Damage==150 && Spec.Stats(3,1).MidDamage==.6f && Spec.Stats(3,2).EdgeDamage==.5f,TEXT("all mortar stages are stronger and fourth-tier ordinary shells exceed Heavy level three without changing falloff"));
        auto* Boom=LoadObject<USoundBase>(nullptr,TEXT("/Game/Pigsty/Audio/nuclear_blast.nuclear_blast"));auto* Dash=LoadObject<USoundBase>(nullptr,TEXT("/Game/Pigsty/Audio/queen_dash.queen_dash"));auto* Sting=LoadObject<USoundBase>(nullptr,TEXT("/Game/Pigsty/Audio/queen_sting.queen_sting"));SmokeAssert(Boom && Dash && Sting && Boom->GetDuration()>3 && Dash->GetDuration()<.12f && Sting->GetDuration()<.2f && Boom->ConcurrencySet.Num()==1 && Sting->ConcurrencySet.Num()==1,TEXT("dedicated deep nuclear and fast queen audio assets are loaded with bounded voice concurrency"));
        int Rolled=0;for(int I=0;I<400;++I)Rolled+=Mortar->RollNuclearShell();SmokeAssert(Rolled>60 && Rolled<140,TEXT("the tower rolls nuclear ammunition per shot rather than firing every shell as nuclear"));
        State()->Wave=1;State()->SetPhase(EPigstyPhase::WaveActive);const FVector Center=Routes[0]->Position(2000);TArray<APigstyInvader*> Targets;
        for(float Progress:{2000.f,2350.f,2640.f,3000.f}){auto* E=SpawnInvader(EInvaderKind::Farmhand,0);E->Health->Initialize(10000);E->SetActorTickEnabled(false);E->Progress=Progress;E->SetActorLocation(Routes[0]->Position(Progress));Targets.Add(E);}
        auto* Flight=GetWorld()->SpawnActor<APigstyProjectile>(P+FVector(0,0,140),FRotator::ZeroRotator);Flight->Configure(this,Targets[0],true,S.Damage,S.Radius,false,4,1,S.MidDamage,S.EdgeDamage,&S);Flight->SetActorTickEnabled(false);Shot=Flight;
        if(Preview){Flight->SetLifeSpan(0);Pig->SetActorLocation(Center+FVector(200,350,50));Pig->CameraBoom->TargetArmLength=1850;auto* PC=Cast<APigstyController>(Pig->GetController());PC->SelectedDefense=Mortar;return true;}
        auto* Ordinary=GetWorld()->SpawnActor<APigstyProjectile>(P+FVector(0,0,140),FRotator::ZeroRotator);Ordinary->Configure(this,Targets[0],true,S.Damage,S.Radius,false,4,1,S.MidDamage,S.EdgeDamage);Ordinary->SetActorTickEnabled(false);Ordinary->Tick(1.61f);SmokeAssert(Targets[0]->Health->Current==9850,TEXT("a real non-nuclear fourth-tier shell deals 150 central damage"));Targets[0]->Health->Initialize(10000);
        Flight->Tick(1.61f);auto* Landed=FindBomb();SmokeAssert(Landed && Targets[0]->Health->Current==10000 && !Balance->NuclearWarheadMesh.IsNull(),TEXT("a real nuclear projectile lands as the supplied warhead without applying ordinary impact damage"));if(!Landed){FinishSmoke();return true;}Landed->SetActorTickEnabled(false);
        Landed->Tick(.1f);const float Bright=Landed->FlashIntensity();Landed->Tick(.2f);const float Dim=Landed->FlashIntensity();UGameplayStatics::SetGamePaused(this,true);Landed->Tick(.5f);const bool FlashPaused=Landed->FlashIntensity()==Dim;UGameplayStatics::SetGamePaused(this,false);SmokeAssert(Bright==1 && Dim==0 && FlashPaused,TEXT("the landed shell visibly alternates full flash and dark states and freezes its flash on pause"));
        Landed->Tick(2.19f);const bool Waited=Landed->AppliedBands()==0 && Targets[0]->Health->Current==10000;UGameplayStatics::SetGamePaused(this,true);Landed->Tick(1);const bool Paused=Landed->AppliedBands()==0;UGameplayStatics::SetGamePaused(this,false);Landed->Tick(.02f);
        SmokeAssert(Waited && Paused && Targets[0]->Health->Current==9400 && Targets[1]->Health->Current==10000,TEXT("the 2.5-second fuse freezes on pause and starts with only the central blast"));
        Landed->Tick(.35f);const bool Middle=Targets[1]->Health->Current==9700 && Targets[2]->Health->Current==10000;Landed->Tick(.35f);
        SmokeAssert(Middle && Targets[0]->Health->Current==9400 && Targets[1]->Health->Current==9700 && Targets[2]->Health->Current==9850 && Targets[3]->Health->Current==10000,TEXT("outward waves deal 100 / 50 / 25 percent once per enemy and do not hit outside seven meters"));
        SmokeAssert(Mortar->Health->Current==Mortar->Health->Maximum && Sty->Health->Current==Sty->Health->Maximum,TEXT("nuclear blasts do not damage friendly defenses or the pigsty"));
        Landed->Destroy();for(APigstyInvader* E:Invaders)E->Destroy();Invaders.Empty();auto* Guard=SpawnInvader(EInvaderKind::Heavy,0);Guard->SetActorTickEnabled(false);Guard->SetActorLocation(Routes[0]->Position(2280));auto* Ally=SpawnInvader(EInvaderKind::Farmhand,0);Ally->SetActorTickEnabled(false);Ally->Health->Initialize(10000);Ally->SetActorLocation(Center);UpdateProtection();auto* Shared=GetWorld()->SpawnActor<APigstyWarhead>(Center+FVector(0,0,1),FRotator::ZeroRotator);Shared->Configure(this,600,700,2.5f);Shared->Tick(2.51f);
        SmokeAssert(Guard->Shield==0 && Ally->Health->Current==9640,TEXT("nuclear damage consumes the same finite shared shield through the common splash-damage entry"));
        State()->SetPhase(EPigstyPhase::Preparing);Shared->Tick(.1f);const bool Fading=!Shared->IsActorBeingDestroyed() && Shared->AppliedBands()==3 && Ally->Health->Current==9640;auto* Unspent=GetWorld()->SpawnActor<APigstyWarhead>(Center,FRotator::ZeroRotator);Unspent->Configure(this,600,700,2.5f);Unspent->Tick(.1f);SmokeAssert(Fading && Unspent->IsActorBeingDestroyed(),TEXT("exploded clouds finish fading after a wave while unexploded shells clear without new damage"));FinishSmoke();return true;
    }
    if(SmokeStep==1 && SmokeAge>2){if(Shot.IsValid())Shot->Tick(.8f);Capture(TEXT("NuclearFlight"));++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>2.4f){if(Shot.IsValid())Shot->Tick(.81f);Bomb=FindBomb();if(Bomb.IsValid()){Bomb->SetLifeSpan(0);Bomb->SetActorTickEnabled(false);Bomb->Tick(.08f);}Invaders[0]->SetActorLocation(Routes[0]->Position(2050));Pig->SetActorLocation(Routes[0]->Position(2000)+FVector(0,260,50));Pig->CameraBoom->TargetArmLength=1000;++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>2.7f){Capture(TEXT("NuclearArmed"));++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>3){if(Bomb.IsValid())Bomb->Tick(.2f);++SmokeStep;}
    else if(SmokeStep==5 && SmokeAge>3.15f){Capture(TEXT("NuclearArmedDim"));++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>3.4f){Pig->SetActorLocation(Routes[0]->Position(2000)+FVector(200,-250,50));Pig->CameraBoom->TargetArmLength=1850;if(Bomb.IsValid())Bomb->Tick(2.23f);++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>3.6f){Capture(TEXT("NuclearBlast"));++SmokeStep;}
    else if(SmokeStep==8 && SmokeAge>3.85f){if(Bomb.IsValid())Bomb->Tick(.35f);++SmokeStep;}
    else if(SmokeStep==9 && SmokeAge>4){Capture(TEXT("NuclearRadiation"));++SmokeStep;}
    else if(SmokeStep==10 && SmokeAge>4.2f){if(Bomb.IsValid())Bomb->Tick(.5f);++SmokeStep;}
    else if(SmokeStep==11 && SmokeAge>4.35f){Capture(TEXT("NuclearCloud"));++SmokeStep;}
    else if(SmokeStep==12 && SmokeAge>4.8f){
        bool Cheap=false;TArray<UStaticMeshComponent*> Parts;if(Bomb.IsValid())Bomb->GetComponents(Parts);
        for(auto* C:Parts)if(C->ComponentHasTag(TEXT("NuclearCloud"))){UStaticMesh* M=C->GetStaticMesh();float Opacity=0;auto* MID=Cast<UMaterialInstanceDynamic>(C->GetMaterial(0));Cheap=M && M->GetRenderData() && M->GetRenderData()->LODResources[0].GetNumTriangles()<=700 && !C->CastShadow && MID && MID->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Opacity")),Opacity) && Opacity>.7f;}
        SmokeAssert(Cheap,TEXT("the clear single-surface mushroom cloud holds its stronger opacity with at most seven hundred triangles and no shadow"));
        SmokeAssert(Bomb.IsValid() && Bomb->AppliedBands()==3 && Effects && Effects->ActiveCount()<=64,TEXT("the preview renders the full delayed blast and radiation within the bounded effect pool"));FinishSmoke();}
    return true;
}

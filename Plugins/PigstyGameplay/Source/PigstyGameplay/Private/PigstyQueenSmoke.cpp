#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "StaticMeshResources.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunQueenChecks()
{
    const bool Rules=SmokeScenario==TEXT("queen-blink-rules"),Preview=SmokeScenario==TEXT("queen-blink-preview");
    if(!Rules && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    auto MakeFlight=[&](bool Royal){
        APigstyDefense* Hive=Defenses[0];TArray<APigstyInvader*> Targets;for(APigstyInvader* E:Invaders)if(E && E->IsAlive())Targets.Add(E);
        auto* Bee=GetWorld()->SpawnActor<APigstyBee>();Bee->ConfigureChain(this,Hive,Targets,Hive->Stats().StingDPS,1,.3f,4,Royal);Bee->SetActorTickEnabled(false);if(Preview)Bee->SetLifeSpan(0);Hive->ActiveQueen=Bee;return Bee;
    };
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=1000;FString Error;APigstyDefense* Hive=nullptr;float Best=MAX_flt;FIntPoint Cell;
        for(int X=1;X<23;++X)for(int Y=4;Y<19;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,200);
            if(Grid->ValidatePlacement(EDefenseKind::Beehive,C,P+FVector(220,0,0)).IsEmpty() && P.SizeSquared2D()<Best){Best=P.SizeSquared2D();Cell=C;}}
        if(Best<MAX_flt){const FVector P=PigstyRules::CellToWorld(Cell,200);Hive=Grid->TryBuild(EDefenseKind::Beehive,Cell,P+FVector(220,0,0),Error);}
        SmokeAssert(Hive && Hive->TryUpgrade(Hive->GetActorLocation(),Error) && Hive->Specialize(2,Hive->GetActorLocation(),Error) && Hive->Evolve(Hive->GetActorLocation(),Error),TEXT("royal queen uses the actual purchase / specialty / evolution interfaces"));
        if(!Hive){FinishSmoke();return true;}Hive->SetActorTickEnabled(false);StartNextWave();SpawnClock=MAX_flt;
        for(int I=0;I<4;++I){auto* E=SpawnInvader(EInvaderKind::Farmhand,0);E->SetActorTickEnabled(false);E->Health->Initialize(10000);E->SetActorLocation(Hive->GetActorLocation()+FVector(350+(I%2)*170,-180+(I/2)*270,0));E->SetActorRotation(FRotator(0,45,0));}
        if(Preview){Pig->SetActorLocation(Hive->GetActorLocation()+FVector(220,100,50));Pig->CameraBoom->TargetArmLength=1000;auto* PC=Cast<APigstyController>(Pig->GetController());PC->SelectedDefense=Hive;
            if(Effects)Effects->QueenEcho(FTransform(FQuat::Identity,FVector(0,0,-10000),FVector(.001f)),FTransform(FQuat::Identity,FVector(0,0,-10000),FVector(.001f)));
            MakeFlight(false);return true;}
        const auto& S=Hive->Spec();SmokeAssert(FMath::IsNearlyEqual(S.Stats(4,2).StingDPS,10.78f,.0001f) && FMath::IsNearlyEqual(S.Stats(3,2).StingDPS,10.5f) && S.Stats(4,1).StingDPS==6 && FMath::IsNearlyEqual(S.Stats(4,2).Interval,2.2f) && FMath::IsNearlyEqual(S.Stats(3,2).Interval,3.f) && S.EvolutionPrice(2)==240,TEXT("royal poison is reduced thirty percent with longer queen intervals while other branches and price remain unchanged"));
        auto* Bee=MakeFlight(true);const FVector Begin=Bee->GetActorLocation();Bee->Tick(.06f);bool Early=true;for(APigstyInvader* E:Invaders)Early&=E->Health->Current==10000 && E->StingDPS==0;
        SmokeAssert(Early && !Bee->GetActorLocation().Equals(Begin,.01f),TEXT("queen traverses the short blink before delivering its first sting"));
        Bee->Tick(.07f);const float First=10000-Invaders[0]->Health->Current;
        SmokeAssert(FMath::IsNearlyEqual(First,(22*30*.33f+10.78f*2)*1.3f,.01f) && Invaders[1]->Health->Current==10000,TEXT("first actual contact deals an immediate burst reduced another forty-five percent through vulnerability"));
        const FVector Paused=Bee->GetActorLocation();UGameplayStatics::SetGamePaused(this,true);Bee->Tick(1);SmokeAssert(Bee->GetActorLocation().Equals(Paused,.001f) && Invaders[1]->Health->Current==10000,TEXT("pause freezes blink position, contact hold and the next strike"));UGameplayStatics::SetGamePaused(this,false);
        for(int I=0;I<3;++I)Bee->Tick(.26f);const float Multipliers[]={30,20,15,8};bool Damage=true,Venom=true;
        for(int I=0;I<4;++I){const float Expected=(22*Multipliers[I]*.33f*(I==0 ? 1.f : .5f)+10.78f*(I==0 ? 2 : 1))*1.3f;Damage&=FMath::IsNearlyEqual(10000-Invaders[I]->Health->Current,Expected,.02f);Venom&=FMath::IsNearlyEqual(Invaders[I]->StingDPS,10.78f,.0001f) && Invaders[I]->StingRemaining==(I==0 ? 4 : 2);UE_LOG(LogTemp,Display,TEXT("Queen contact %d: damage %.4f expected %.4f, DPS %.5f remaining %.4f"),I+1,10000-Invaders[I]->Health->Current,Expected,Invaders[I]->StingDPS,Invaders[I]->StingRemaining);}
        SmokeAssert(Damage,TEXT("first strike has two ticks; later strikes have one tick and half their enchanted bonus"));SmokeAssert(Venom,TEXT("all targets retain reduced DPS with four seconds on the first and two seconds on later targets"));Bee->Tick(.5f);SmokeAssert(Bee->IsActorBeingDestroyed(),TEXT("four-hit sortie returns after about 1.24 seconds with readable dash and contact timing"));
        const float PoisonBefore=Invaders[0]->Health->Current;Invaders[0]->AdvanceStatuses(1);SmokeAssert(FMath::IsNearlyEqual(PoisonBefore-Invaders[0]->Health->Current,10.78f*1.3f,.02f),TEXT("one real second of enchanted poison uses the thirty-percent reduction, not the burst multiplier"));
        for(APigstyInvader* E:Invaders){E->Health->Initialize(10000);E->Venoms.Empty();E->RefreshVenom();}
        auto* Normal=MakeFlight(false);Normal->Tick(.75f);int Poisoned=0;bool NormalHealth=true;for(int I=0;I<Invaders.Num();++I){auto* E=Invaders[I].Get();Poisoned+=E->StingDPS>0;NormalHealth&=FMath::IsNearlyEqual(10000-E->Health->Current,I<2 ? 10.78f*(I==0 ? 2 : 1)*1.3f : 0,.02f);}
        SmokeAssert(Poisoned==2 && NormalHealth && Invaders[0]->StingRemaining==4 && Invaders[1]->StingRemaining==2 && Normal->IsActorBeingDestroyed(),TEXT("ordinary royal queen blink reaches two targets and applies two immediate ticks to the first target and one to the second"));
        auto* Refresh=MakeFlight(false);Invaders[0]->AdvanceStatuses(1);Refresh->Tick(.75f);SmokeAssert(Invaders[0]->Venoms.Num()==1 && FMath::IsNearlyEqual(Invaders[0]->StingDPS,10.78f,.0001f) && Invaders[0]->StingRemaining==4,TEXT("repeat hits from one hive refresh a single four-second poison without stacking its DPS"));
        auto* Probe=Invaders[3].Get();Probe->Health->Initialize(10000);Probe->Venoms.Empty();Probe->RefreshVenom();Hive->Level=3;
        auto* Third=GetWorld()->SpawnActor<APigstyBee>();Third->ConfigureChain(this,Hive,{Probe},10.5f,1,.3f,4,false);Third->SetActorTickEnabled(false);Third->Tick(.5f);SmokeAssert(FMath::IsNearlyEqual(10000-Probe->Health->Current,10.5f*2*1.3f,.02f),TEXT("level-three queen delivers two immediate poison ticks"));
        Probe->Health->Initialize(10000);Probe->Venoms.Empty();Probe->RefreshVenom();Hive->Level=2;Hive->Branch=1;
        auto* Worker=GetWorld()->SpawnActor<APigstyBee>();Worker->Configure(this,Hive,Probe);Worker->SetActorTickEnabled(false);Worker->Tick(.79f);const bool Waited=Probe->Health->Current==10000;Worker->Tick(.02f);SmokeAssert(Waited && FMath::IsNearlyEqual(10000-Probe->Health->Current,8.f,.02f) && Probe->StingDPS==8,TEXT("ordinary worker delivers one immediate poison tick only on actual contact"));Worker->Destroy();Hive->Level=4;Hive->Branch=2;
        for(APigstyInvader* E:Invaders){E->Health->Initialize(10000);E->Venoms.Empty();E->RefreshVenom();}
        auto* Skip=MakeFlight(true);auto* Next=Invaders[1].Get();Skip->Tick(.06f);Invaders[0]->ReceiveDamage(20000);Skip->Tick(.15f);
        SmokeAssert(FMath::IsNearlyEqual(10000-Next->Health->Current,(22*30*.33f+10.78f*2)*1.3f,.02f),TEXT("a target dying mid-blink is skipped without consuming the reduced first hit"));Skip->Destroy();
        FinishSmoke();return true;
    }
    auto* Hive=Defenses[0].Get();auto* Bee=Hive->ActiveQueen.Get();
    auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+TEXT(".png")),true,false);};
    if(SmokeStep==1 && SmokeAge>2){if(Bee)Bee->Tick(.13f);SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>SmokeInspectProgress+.05f){Capture(TEXT("QueenBlinkNormal"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>SmokeInspectProgress+.10f){if(Bee)Bee->Destroy();MakeFlight(true);SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>SmokeInspectProgress+.4f){
        if(Bee)Bee->Tick(.13f);TArray<UStaticMeshComponent*> Parts;if(Bee)Bee->GetComponents(Parts);bool Purple=true,Stinger=false;int Count=0;
        for(auto* C:Parts){for(int I=0;I<C->GetNumMaterials();++I){auto* M=C->GetMaterial(I);Purple&=M && (M->GetName().StartsWith(TEXT("M_QueenEmpowered")) || M->GetName()==TEXT("M_QueenStinger"));++Count;}
            if(C->ComponentHasTag(TEXT("QueenStinger"))){UStaticMesh* Mesh=C->GetStaticMesh();Stinger=Mesh && Mesh->GetRenderData() && Mesh->GetRenderData()->LODResources[0].GetNumTriangles()==32;
                const FVector Tip=C->GetComponentTransform().TransformPosition({0,0,38});SmokeAssert(FVector::Dist(Tip,Invaders[0]->GetActorLocation()+FVector(0,0,95))<12,TEXT("purple tail tip faces and contacts the victim while the body stays beside it"));}}
        SmokeAssert(Purple && Count>=5,TEXT("empowered body, both wings, crown and stinger are all purple"));SmokeAssert(Stinger,TEXT("the original large stinger uses only thirty-two triangles"));SmokeAssert(Effects && Effects->ActiveCount()<=64,TEXT("blink traces share the bounded effect pool"));
        bool Crown=false,Mask=false;for(auto* C:Parts){Crown|=C->ComponentHasTag(TEXT("QueenCrown"));Mask|=C->ComponentHasTag(TEXT("QueenMask"));}
        SmokeAssert(Crown && !Mask,TEXT("the queen wears its original crown with no extra face mask"));
        TArray<UInstancedStaticMeshComponent*> Echoes;if(Effects)Effects->GetComponents(Echoes);int Triangles=0;bool Cheap=true;
        for(auto* C:Echoes){UStaticMesh* Mesh=C->GetStaticMesh();Cheap&=C->GetInstanceCount()==18 && !C->CastShadow && C->GetCollisionEnabled()==ECollisionEnabled::NoCollision;
            if(Mesh && Mesh->GetRenderData())Triangles+=Mesh->GetRenderData()->LODResources[0].GetNumTriangles()*C->GetInstanceCount();else Cheap=false;}
        SmokeAssert(Cheap && Echoes.Num()==2 && Triangles<=4896 && Effects->QueenEchoCapacity()==18,TEXT("all queen echoes share two shadowless instanced meshes, eighteen slots and at most 4896 triangles"));
        SmokeInspectProgress=SmokeAge;++SmokeStep;
    }else if(SmokeStep==5 && SmokeAge>SmokeInspectProgress+.05f){Capture(TEXT("QueenBlinkEmpowered"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>SmokeInspectProgress+.15f)FinishSmoke();
    return true;
}

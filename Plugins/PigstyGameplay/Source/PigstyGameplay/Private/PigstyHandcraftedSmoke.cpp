#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/HUD.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"

bool APigstyGameMode::RunHandcraftedChecks()
{
    const bool Preview=SmokeScenario==TEXT("handcrafted-preview");if(!Preview && SmokeScenario!=TEXT("handcrafted-rules"))return false;if(!Pig || SmokeAge<.4f)return true;
    static TArray<TWeakObjectPtr<AActor>> Display;
    auto* PC=CastChecked<APigstyController>(Pig->GetController());
    auto Clear=[&](){for(auto A:Display)if(A.IsValid())A->Destroy();Display.Empty();for(auto D:Defenses)if(D)D->Destroy();Defenses.Empty();PC->SelectedDefense=nullptr;};
    auto Tower=[&](EDefenseKind K,int Tier,int Branch,FVector P){auto* D=GetWorld()->SpawnActor<APigstyDefense>(P,FRotator::ZeroRotator);D->Configure(this,K,PigstyRules::WorldToCell(P,Balance->CellSize));D->Level=Tier;D->Branch=Branch;D->Health->Initialize(D->Stats().Health);D->RefreshStyle();D->SetActorTickEnabled(false);Defenses.AddUnique(D);return D;};
    auto Count=[](APigstyDefense* D,const TCHAR* Tag){TArray<UStaticMeshComponent*> C;D->GetComponents(C);int N=0;for(auto P:C)N+=P->ComponentHasTag(Tag);return N;};
    auto View=[&](float Arm){Pig->SetActorLocation({0,900,100});Pig->CameraBoom->TargetArmLength=Arm;Pig->CameraBoom->TargetOffset=FVector::ZeroVector;};
    auto Capture=[&](const TCHAR* Name){FString P;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),P);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(P)/(FString(Name)+TEXT(".png")),false,false);};
    auto Prop=[&](const TCHAR* Asset,FVector P,float Scale,FRotator R){auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(P,R);auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Asset));C->SetCollisionEnabled(ECollisionEnabled::NoCollision);A->SetActorScale3D(FVector(Scale));Display.Add(A);return A;};
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->SetPhase(EPigstyPhase::Preparing);State()->Corn=10000;Pig->SetActorHiddenInGame(true);if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;
        TArray<TSharedPtr<FJsonValue>> Rows;bool Valid=true;
        for(auto Name:{TEXT("FarmShield"),TEXT("PumpkinPod"),TEXT("PumpkinReactor"),TEXT("PumpkinFruit"),TEXT("FarmShieldGhost")}){
            auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Accessories/Handcrafted/%s.%s"),Name,Name));Valid&=M && M->GetNumTriangles(0)>0 && M->GetNumTriangles(0)<=350;
            if(M){auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("name"),Name);O->SetNumberField(TEXT("triangles"),M->GetNumTriangles(0));O->SetNumberField(TEXT("materials"),M->GetStaticMaterials().Num());Rows.Add(MakeShared<FJsonValueObject>(O));}
        }
        for(auto Name:{TEXT("LeafFocus"),TEXT("RepeatBarrel"),TEXT("BriarRail")}){
            auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Accessories/MeshyKit/%s.%s"),Name,Name));Valid&=M && M->GetNumTriangles(0)>0 && M->GetNumTriangles(0)<=1300;
            if(M){auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("name"),Name);O->SetNumberField(TEXT("triangles"),M->GetNumTriangles(0));Rows.Add(MakeShared<FJsonValueObject>(O));}
        }
        SmokeAssert(Valid,TEXT("authored meshes keep their triangle budgets; supplied Meshy accessories use reduced render geometry"));
        auto Root=MakeShared<FJsonObject>();Root->SetArrayField(TEXT("meshes"),Rows);FString JSON;auto W=TJsonWriterFactory<>::Create(&JSON);FJsonSerializer::Serialize(Root,W);FString Report;FParse::Value(FCommandLine::Get(),TEXT("PigstyReport="),Report);FFileHelper::SaveStringToFile(JSON,*(FPaths::GetPath(Report)/TEXT("HandcraftedAssets.json")));
        auto* IV=Tower(EDefenseKind::PumpkinMortar,4,2,{-220,900,0});auto* V=Tower(EDefenseKind::PumpkinMortar,5,2,{220,900,0});
        SmokeAssert(Count(IV,TEXT("HandcraftedClusterPod"))==4 && Count(V,TEXT("HandcraftedClusterPod"))==6,TEXT("cluster IV/V duplicate one authored pumpkin pod four/six times"));Clear();
        IV=Tower(EDefenseKind::PumpkinMortar,4,1,{-220,900,0});V=Tower(EDefenseKind::PumpkinMortar,5,1,{220,900,0});SmokeAssert(Count(IV,TEXT("HandcraftedReactor"))==1 && Count(V,TEXT("HandcraftedReactor"))==1,TEXT("heavy IV/V share one seed reactor, with separated green and solar materials"));Clear();
        IV=Tower(EDefenseKind::HayBarricade,4,1,{-220,900,0});V=Tower(EDefenseKind::HayBarricade,5,1,{220,900,0});SmokeAssert(Count(IV,TEXT("HandcraftedShield"))==2 && Count(V,TEXT("HandcraftedShield"))==2,TEXT("fortified walls reuse two authored front/rear shield panels"));Clear();
        V=Tower(EDefenseKind::Scarecrow,4,2,{0,900,0});SmokeAssert(Count(V,TEXT("HandcraftedShield"))==1,TEXT("upgraded scarecrow reuses the same shield geometry"));Clear();
        IV=Tower(EDefenseKind::CornLauncher,4,2,{-220,900,0});V=Tower(EDefenseKind::CornLauncher,5,2,{220,900,0});SmokeAssert(Count(IV,TEXT("MeshyRepeatBarrel"))==2 && Count(V,TEXT("MeshyRepeatBarrel"))==3,TEXT("supplied reduced corn barrel repeats two/three times without the old centre barrel"));Clear();
        V=Tower(EDefenseKind::CornLauncher,5,1,{0,900,0});SmokeAssert(Count(V,TEXT("MeshyFocus"))==1,TEXT("preferred 832-triangle leaf focus medallion is mounted on the beam cannon"));Clear();
        IV=Tower(EDefenseKind::HayBarricade,4,2,{-220,900,0});V=Tower(EDefenseKind::HayBarricade,5,2,{220,900,0});SmokeAssert(Count(IV,TEXT("MeshyBriarRail"))==2 && Count(V,TEXT("MeshyBriarRail"))==4,TEXT("briar IV/V reuse one reduced crescent rail in two/four front-back placements"));Clear();
        if(!Preview){FinishSmoke();return true;}
        View(850);
        for(float X:{-220.f,0.f,220.f}){auto* Stand=GetWorld()->SpawnActor<AActor>(FVector(X,900,12),FRotator::ZeroRotator);auto* RootC=NewObject<USceneComponent>(Stand);Stand->SetRootComponent(RootC);RootC->RegisterComponent();Stand->SetActorLocation({X,900,12});PigstyVisual::Part(Stand,RootC,TEXT("Cube"),FVector::ZeroVector,{1.6f,1.45f,.24f},FLinearColor(.36f,.24f,.13f));Display.Add(Stand);}
        Prop(TEXT("/Game/Pigsty/Accessories/Handcrafted/FarmShield.FarmShield"),{-220,900,87},1.25f,FRotator(0,90,0));
        Prop(TEXT("/Game/Pigsty/Accessories/Handcrafted/PumpkinPod.PumpkinPod"),{0,900,24},1.4f,FRotator::ZeroRotator);
        Prop(TEXT("/Game/Pigsty/Accessories/Handcrafted/PumpkinReactor.PumpkinReactor"),{220,900,24},1.20f,FRotator(0,90,0));return true;
    }
    if(SmokeStep==1 && SmokeAge>1.6f){Capture(TEXT("Kit_Props"));++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>2.0f){Clear();Tower(EDefenseKind::PumpkinMortar,4,1,{-220,900,0});Tower(EDefenseKind::PumpkinMortar,5,1,{220,900,0});View(1100);++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>2.6f){Capture(TEXT("Kit_Heavy"));++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>3.0f){Clear();Tower(EDefenseKind::PumpkinMortar,4,2,{-220,900,0});Tower(EDefenseKind::PumpkinMortar,5,2,{220,900,0});View(1100);++SmokeStep;}
    else if(SmokeStep==5 && SmokeAge>3.6f){Capture(TEXT("Kit_Cluster"));++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>4.0f){Clear();Tower(EDefenseKind::HayBarricade,4,1,{-330,900,0});Tower(EDefenseKind::HayBarricade,5,1,{0,900,0});Tower(EDefenseKind::Scarecrow,4,2,{330,900,0});View(1200);++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>4.6f){Capture(TEXT("Kit_Shields"));++SmokeStep;}
    else if(SmokeStep==8 && SmokeAge>5.0f){Clear();Tower(EDefenseKind::CornLauncher,4,1,{-220,900,0});Tower(EDefenseKind::CornLauncher,5,2,{220,900,0});View(1100);++SmokeStep;}
    else if(SmokeStep==9 && SmokeAge>5.6f){Capture(TEXT("Kit_Corn"));++SmokeStep;}
    else if(SmokeStep==10 && SmokeAge>6.0f){Clear();Tower(EDefenseKind::HayBarricade,4,2,{-220,900,0});Tower(EDefenseKind::HayBarricade,5,2,{220,900,0});View(1100);++SmokeStep;}
    else if(SmokeStep==11 && SmokeAge>6.6f){Capture(TEXT("Kit_Briar"));++SmokeStep;}
    else if(SmokeStep==12 && SmokeAge>7.0f){Clear();auto* Crow=Tower(EDefenseKind::Scarecrow,4,2,{-180,900,0});auto* Ally=Tower(EDefenseKind::PumpkinMortar,4,2,{180,900,0});View(1000);if(!Effects)Effects=GetWorld()->SpawnActor<APigstyEffects>();if(Effects){Effects->SetActorTickEnabled(false);FX(TEXT("GuardShieldMirror"),Crow->GetActorLocation()+FVector(0,0,110),FLinearColor(.4f,.7f,1),1.f,Crow,Ally->GetActorLocation()+FVector(0,0,110),Ally);Effects->Tick(.13f);}++SmokeStep;}
    else if(SmokeStep==13 && SmokeAge>7.2f){Capture(TEXT("Kit_GhostShield"));++SmokeStep;}
    else if(SmokeStep==14 && SmokeAge>7.6f)FinishSmoke();
    return true;
}

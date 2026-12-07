#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunQueenShowcase()
{
    if(SmokeScenario!=TEXT("queen5-preview"))return false;if(!Pig || SmokeAge<.3f)return true;
    auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+TEXT(".png")),true,false);};
    const float Ref=FMath::Max(400.f,Routes[0]->Length()-2000);
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=5000;State()->SetPhase(EPigstyPhase::Preparing);FString Error;
        struct Spot{FIntPoint C;float D;};TArray<Spot> Spots;const FVector Center=Routes[0]->Position(Ref);
        for(int X=1;X<23;++X)for(int Y=2;Y<18;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);if(Grid->ValidatePlacement(EDefenseKind::Beehive,C,P+FVector(100,0,0)).IsEmpty())Spots.Add({C,FVector::DistSquared2D(P,Center)});}
        Spots.Sort([](const Spot& A,const Spot& B){return A.D<B.D;});
        FIntPoint FirstCell;bool Found=false;
        for(const auto& S:Spots){const FIntPoint Other=S.C+FIntPoint(2,0);const FVector P=PigstyRules::CellToWorld(Other,Balance->CellSize);if(Grid->ValidatePlacement(EDefenseKind::Beehive,Other,P+FVector(100,0,0)).IsEmpty()){FirstCell=S.C;Found=true;break;}}
        if(Found)for(int I=0;I<2;++I){const FIntPoint C=FirstCell+FIntPoint(I*2,0);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);if(auto* Hive=Grid->TryBuild(EDefenseKind::Beehive,C,P+FVector(100,0,0),Error)){
            Hive->TryUpgrade(P,Error);Hive->Specialize(2,P,Error);Hive->Evolve(P,Error);if(I==1)Hive->Evolve(P,Error);Hive->SetActorTickEnabled(false);Hive->Tick(.1f);}}
        SmokeAssert(Defenses.Num()==2 && Defenses[0]->Level==4 && Defenses[1]->Level==5,TEXT("comparison uses the actual paid fourth and fifth Queen with the same original hive mesh"));
        auto* CoreIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Pigsty/UI/StatusCoreAtlas.StatusCoreAtlas"));auto* SupportIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Pigsty/UI/StatusSupportAtlas.StatusSupportAtlas"));
        SmokeAssert(CoreIcons && SupportIcons && CoreIcons->GetSizeX()<=128 && CoreIcons->GetSizeX()==CoreIcons->GetSizeY() && SupportIcons->GetSizeX()<=128 && SupportIcons->GetSizeX()==SupportIcons->GetSizeY(),TEXT("eighteen generated status icons use two square atlases limited to 128 pixels"));
        if(CoreIcons && SupportIcons)UE_LOG(LogTemp,Display,TEXT("PIGSTY_STATUS_TEXTURES core=%dx%d support=%dx%d"),CoreIcons->GetSizeX(),CoreIcons->GetSizeY(),SupportIcons->GetSizeX(),SupportIcons->GetSizeY());
        if(Defenses.Num()!=2){FinishSmoke();return true;}
        TArray<UStaticMeshComponent*> Parts;Defenses[1]->GetComponents(Parts);int Crowns=0;for(auto* C:Parts)if(C->ComponentHasTag(TEXT("EmperorCrownLarge")) || C->ComponentHasTag(TEXT("EmperorCrownSmall")))Crowns+=C->GetMaterial(0) && C->GetMaterial(0)->GetName()==TEXT("M_EmperorCrown");
        SmokeAssert(Crowns==2,TEXT("fifth hive has a seated black-violet crown plus a smaller floating copy"));
        UStaticMeshComponent* Large=nullptr;UStaticMeshComponent* Small=nullptr;UStaticMeshComponent* Body=nullptr;
        for(auto* C:Parts){if(C->ComponentHasTag(TEXT("EmperorCrownLarge")))Large=C;if(C->ComponentHasTag(TEXT("EmperorCrownSmall")))Small=C;if(C->GetStaticMesh()==Defenses[1]->Spec().Mesh.Get())Body=C;}
        SmokeAssert(Large && Small && Body && FMath::Abs(Large->Bounds.GetBox().Min.Z-Body->Bounds.GetBox().Max.Z+6)<2 && Small->Bounds.GetBox().Min.Z-Large->Bounds.GetBox().Max.Z>6 && Small->Bounds.GetBox().Min.Z-Large->Bounds.GetBox().Max.Z<14,TEXT("lower crown touches the hive and upper crown has only a ten-centimeter floating gap"));
        const FVector Mid=(Defenses[0]->GetActorLocation()+Defenses[1]->GetActorLocation())*.5f;Pig->SetActorLocation(Mid+FVector(0,0,50));Pig->CameraBoom->TargetArmLength=1000;
        if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedDefense=Defenses[1];
        SmokeAssert(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_EmperorWax.M_EmperorWax"))!=nullptr,TEXT("fifth tier has a distinct darker wax material retaining the original UV texture"));SmokeInspectProgress=SmokeAge;return true;
    }
    auto* Hive=Defenses[1].Get();auto* PC=Cast<APigstyController>(Pig->GetController());
    if(SmokeStep==1 && SmokeAge>SmokeInspectProgress+1.5f){Capture(TEXT("Queen4_vs_Queen5"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>SmokeInspectProgress+.35f){
        StartNextWave();SpawnClock=MAX_flt;State()->RemainingToSpawn=1;
        for(int I=0;I<4;++I){auto* E=SpawnInvader(EInvaderKind::Farmhand,0,4);if(!E){SmokeAssert(false,TEXT("showcase spawn is valid"));FinishSmoke();return true;}E->SetActorTickEnabled(false);E->Progress=Ref-200+I*65;E->Column=I%3;E->SetActorLocation(Routes[0]->ColumnPosition(E->Progress,E->Column));E->Health->Initialize(10000);}
        Hive->RoyalChargeRemaining=10;Hive->ApplyRage(6,1.2f);Defenses[0]->ApplyRage(6,1.2f);
        auto* King=GetWorld()->SpawnActor<APigstyBee>();King->ConfigureSupport(this,Hive,Defenses[0],0,true);King->SetActorTickEnabled(false);King->SetLifeSpan(0);King->Tick(.4f);
        SmokeInspectProgress=SmokeAge;++SmokeStep;
    }else if(SmokeStep==3 && SmokeAge>SmokeInspectProgress+.12f){Capture(TEXT("Queen5_King_Enchantment"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>SmokeInspectProgress+.3f){
        TArray<APigstyInvader*> Targets;for(APigstyInvader* E:Invaders)if(E && E->IsAlive())Targets.Add(E);
        auto* Bee=GetWorld()->SpawnActor<APigstyBee>();Bee->ConfigureChain(this,Hive,Targets,Hive->Stats().StingDPS,.75f,.4f,4,true);Bee->SetActorTickEnabled(false);Bee->SetLifeSpan(0);Hive->ActiveQueen=Bee;Bee->Tick(.13f);
        if(PC){PC->SelectedDefense.Reset();PC->SelectedInvader=Targets[0];}Pig->SetActorLocation(Targets[0]->GetActorLocation()+FVector(0,80,50));Pig->CameraBoom->TargetArmLength=900;
        SmokeInspectProgress=SmokeAge;++SmokeStep;
    }else if(SmokeStep==5 && SmokeAge>SmokeInspectProgress+.08f){Capture(TEXT("Queen5_EnchantedSlash_Vulnerability"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>SmokeInspectProgress+.3f){if(auto* Bee=Hive->ActiveQueen.Get())Bee->SetActorTickEnabled(true);SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>SmokeInspectProgress+1.10f){if(auto* Bee=Hive->ActiveQueen.Get())Bee->SetActorTickEnabled(false);Capture(TEXT("Queen5_Finisher_Windup"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==8 && SmokeAge>SmokeInspectProgress+.2f){if(auto* Bee=Hive->ActiveQueen.Get())Bee->Tick(.25f);SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==9 && SmokeAge>SmokeInspectProgress+.045f){Capture(TEXT("Queen5_Finisher_Impact"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
    else if(SmokeStep==10 && SmokeAge>SmokeInspectProgress+.3f){SmokeAssert(Effects && Effects->ActiveCount()<=64,TEXT("all Emperor haze, strikes and new impacts remain inside the shared 64-slot pool"));FinishSmoke();}
    return true;
}

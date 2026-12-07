#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunHealingStorageChecks()
{
    const bool Preview=SmokeScenario==TEXT("healing-storage-preview");
    if(!Preview && SmokeScenario!=TEXT("healing-storage-rules"))return false;if(!Pig || SmokeAge<.3f)return true;
    static TWeakObjectPtr<APigstyHealingBottle> Flight;
    auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+TEXT(".png")),true,false);};
    auto VialCount=[](APigstyDefense* D,bool Charged){TArray<UStaticMeshComponent*> Parts;D->GetComponents(Parts);for(auto* C:Parts)if(C->ComponentHasTag(TEXT("LotusHealingRack"))){int Full=0;for(int I=0;I<3;++I){const int S=C->GetMaterialIndex(FName(*FString::Printf(TEXT("Glass%d"),I)));if(S<0 || !C->GetMaterial(S))return -1;Full+=C->GetMaterial(S)->GetName()==TEXT("M_LotusGlassFilled");}return Charged ? Full : 3;}int N=0;for(auto* C:Parts){bool Vial=false;for(FName Tag:C->ComponentTags)Vial|=Tag.ToString().StartsWith(TEXT("HealingVial"));if(Vial){auto* M=C->GetMaterial(0);const bool Full=M && M->GetName()!=TEXT("M_HealingBottleEmpty");N+=Charged ? Full : 1;}}return N;};
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->SetPhase(EPigstyPhase::Preparing);State()->Corn=10000;FString Error;
        FIntPoint First(4,2);bool SiteFound=false;
        for(int Y=3;Y<17 && !SiteFound;++Y)for(int X=3;X<16 && !SiteFound;++X){bool Free=true;for(int DX:{0,2,4})Free&=Grid->CellKind({X+DX,Y})==EFarmCellKind::Ground;Free&=Grid->CellKind({X+3,Y-1})==EFarmCellKind::Ground;if(Free){First={X,Y};SiteFound=true;}}
        TArray<APigstyDefense*> Hives;for(int X:{0,2,4}){FIntPoint C=First+FIntPoint(X,0);FVector P=PigstyRules::CellToWorld(C,200);auto* D=Grid->TryBuild(EDefenseKind::Beehive,C,P+FVector(220,0,0),Error);
            if(D && D->TryUpgrade(P,Error) && D->Specialize(1,P,Error) && D->Evolve(P,Error)){Hives.Add(D);D->SetActorTickEnabled(false);}}
        SmokeAssert(Hives.Num()==3,TEXT("healing apiaries build through the actual upgrade and evolution interfaces"));if(Hives.Num()!=3){FinishSmoke();return true;}
        auto* Healer=Hives[1];bool States=true;for(int I=0;I<=3;++I){Healer->HealingCharges=I;Healer->RefreshHealingChargeVisuals();States&=VialCount(Healer,false)==3 && VialCount(Healer,true)==I;}
        SmokeAssert(States,TEXT("zero through three stored charges show exactly that many green vessels on the original lotus rack; remaining bodies are translucent grey"));
        // Existing vertices/UVs are retained, with true glass isolated from opaque wood/lids.
        bool Independent=true;TArray<UStaticMeshComponent*> Components;Healer->GetComponents(Components);
        UStaticMeshComponent* Rack=nullptr;int Racks=0;
        for(auto* C:Components)if(C->ComponentHasTag(TEXT("LotusHealingRack"))){++Racks;Rack=C;Independent&=C->GetStaticMesh()->GetName()==TEXT("LotusHealing_Sectioned");}
        bool Plumbing=true;
        for(int H=0;H<=3;++H)for(int N=0;N<=2;++N){
            Healer->HealingCharges=H;Healer->NectarCharges=N;Healer->RefreshHealingChargeVisuals();
            for(int I=0;I<3;++I){const int G=Rack ? Rack->GetMaterialIndex(FName(*FString::Printf(TEXT("Glass%d"),I))) : -1,L=Rack ? Rack->GetMaterialIndex(FName(*FString::Printf(TEXT("Lotus%d"),I))) : -1;
                Independent&=G>=0 && L>=0 && Rack->GetMaterial(G) && Rack->GetMaterial(L);
                if(G>=0 && L>=0)Independent&=(Rack->GetMaterial(G)->GetName()==TEXT("M_LotusGlassFilled"))==(I<H) && (Rack->GetMaterial(L)->GetName()==TEXT("M_LotusPetalCharged"))==(I<N);
            }
            for(const TCHAR* Name:{TEXT("Frame"),TEXT("Pipe"),TEXT("Fitting"),TEXT("Mark")}){const int S=Rack ? Rack->GetMaterialIndex(FName(Name)) : -1;auto* M=S>=0 ? Rack->GetMaterial(S) : nullptr;Plumbing&=M && M->GetBlendMode()==BLEND_Opaque;}
        }
        SmokeAssert(Independent && Racks==1,TEXT("same 1800-triangle lotus shape independently controls three true glass bodies and three opaque lotus heads; no dither"));
        SmokeAssert(Plumbing,TEXT("wood base, green pipes, brass collars and emblem stay opaque for every healing and nectar stock combination"));
        Healer->NectarCharges=0;
        const FIntPoint TargetCell=First+FIntPoint(3,-1);const FVector TargetP=PigstyRules::CellToWorld(TargetCell,200);auto* Target=Grid->TryBuild(EDefenseKind::CornLauncher,TargetCell,TargetP+FVector(220,0,0),Error);
        if(!Target){SmokeAssert(false,TEXT("healing target fixture builds"));FinishSmoke();return true;}Target->SetActorTickEnabled(false);
        if(Preview){Pig->SetActorHiddenInGame(true);Hives[2]->Level=5;Hives[2]->RefreshStyle();Hives[0]->HealingCharges=0;Hives[0]->NectarCharges=0;Hives[1]->HealingCharges=1;Hives[1]->NectarCharges=2;Hives[2]->HealingCharges=3;Hives[2]->NectarCharges=3;for(auto* D:Hives)D->RefreshHealingChargeVisuals();
            Pig->SetActorLocation(Hives[1]->GetActorLocation()+FVector(0,0,50));Pig->CameraBoom->TargetArmLength=900;auto* PC=Cast<APigstyController>(Pig->GetController());PC->SelectedDefense=Hives[1];
            auto* Dummy=SpawnInvader(EInvaderKind::Farmhand,0);Dummy->SetActorTickEnabled(false);Dummy->SetActorHiddenInGame(true);Dummy->SetActorLocation({-2200,-1600,0});return true;}
        Healer->HealingCharges=0;Healer->RefreshHealingChargeVisuals();State()->SetPhase(EPigstyPhase::WaveActive);Healer->Tick(60);
        SmokeAssert(Healer->HealingCharges==3 && VialCount(Healer,true)==3,TEXT("sixty combat seconds fill three visually distinct stored charges"));
        Target->Health->ApplyDamage(150);const float Before=Target->Health->Current;Healer->Tick(.01f);
        TArray<AActor*> Bottles;UGameplayStatics::GetAllActorsOfClass(this,APigstyHealingBottle::StaticClass(),Bottles);auto* Bottle=Bottles.Num()==1 ? Cast<APigstyHealingBottle>(Bottles[0]) : nullptr;
        SmokeAssert(Bottle && Healer->HealingCharges==2 && VialCount(Healer,true)==2,TEXT("automatic healing consumes one green vial immediately and launches its bottle"));
        if(Bottle){Bottle->SetActorTickEnabled(false);const FVector Start=Bottle->GetActorLocation();UGameplayStatics::SetGamePaused(this,true);Bottle->Tick(1);const bool Paused=Bottle->GetActorLocation().Equals(Start);UGameplayStatics::SetGamePaused(this,false);Bottle->Tick(2);
            SmokeAssert(Paused && FMath::IsNearlyEqual(Target->Health->Current-Before,Target->Health->Maximum*.36f,.02f),TEXT("healing flight freezes on pause and restores thirty-six percent maximum health on contact"));}
        Target->Health->Heal(10000);const int Count=Healer->HealingCharges;--Healer->HealingCharges;Healer->RefreshHealingChargeVisuals();auto* Refund=GetWorld()->SpawnActor<APigstyHealingBottle>();Refund->Configure(this,Healer,Target,.36f);Refund->Tick(2);
        SmokeAssert(Healer->HealingCharges==Count && VialCount(Healer,true)==Count,TEXT("a wasted full-health delivery refunds both the charge and green-vial visual"));FinishSmoke();return true;
    }
    if(SmokeStep==1 && SmokeAge>2){Capture(TEXT("HealingStorage"));++SmokeStep;}
    else if(SmokeStep==2 && SmokeAge>2.4f){auto* Source=Defenses[2].Get();auto* Target=Defenses[3].Get();Target->Health->ApplyDamage(150);State()->Wave=1;State()->SetPhase(EPigstyPhase::WaveActive);--Source->HealingCharges;Source->RefreshHealingChargeVisuals();auto* Bottle=GetWorld()->SpawnActor<APigstyHealingBottle>();Bottle->Configure(this,Source,Target,.36f);Bottle->SetActorTickEnabled(false);Flight=Bottle;for(float D:{.1f,.1f,.15f})Bottle->Tick(D);++SmokeStep;}
    else if(SmokeStep==3 && SmokeAge>2.55f){Capture(TEXT("HealingFlight"));++SmokeStep;}
    else if(SmokeStep==4 && SmokeAge>3){if(Flight.IsValid())Flight->Tick(1);++SmokeStep;}
    else if(SmokeStep==5 && SmokeAge>3.15f){Capture(TEXT("HealingImpact"));++SmokeStep;}
    else if(SmokeStep==6 && SmokeAge>3.6f){SmokeAssert(Effects && Effects->ActiveCount()<=64,TEXT("clearer healing effects remain within the shared sixty-four-slot pool"));Pig->SetActorLocation(Defenses[2]->GetActorLocation()+FVector(0,70,50));Pig->CameraBoom->TargetArmLength=600;auto* PC=Cast<APigstyController>(Pig->GetController());PC->SelectedDefense=Defenses[2];++SmokeStep;}
    else if(SmokeStep==7 && SmokeAge>4.1f){Capture(TEXT("LotusDetail"));++SmokeStep;}
    else if(SmokeStep==8 && SmokeAge>4.6f){Pig->SetActorLocation(Defenses[0]->GetActorLocation()+FVector(0,70,50));auto* PC=Cast<APigstyController>(Pig->GetController());PC->SelectedDefense=Defenses[0];++SmokeStep;}
    else if(SmokeStep==9 && SmokeAge>5.1f){Capture(TEXT("LotusEmpty"));++SmokeStep;}
    else if(SmokeStep==10 && SmokeAge>5.6f)FinishSmoke();
    return true;
}

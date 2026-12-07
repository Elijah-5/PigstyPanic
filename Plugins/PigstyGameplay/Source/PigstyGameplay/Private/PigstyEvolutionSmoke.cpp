#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Components/StaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/HUD.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"

bool APigstyGameMode::RunEvolutionVisualChecks()
{
    const bool Preview=SmokeScenario==TEXT("evolution-preview");if(!Preview && SmokeScenario!=TEXT("evolution-rules"))return false;if(!Pig || SmokeAge<.4f)return true;
    struct FCase{EDefenseKind Kind;int Branch;const TCHAR* Name;const TCHAR* IV;const TCHAR* V;};
    static const FCase Cases[]={
        {EDefenseKind::CornLauncher,1,TEXT("Evolution_Solar"),TEXT("M_IVSolarBody"),TEXT("M_SolarBody")},
        {EDefenseKind::CornLauncher,2,TEXT("Evolution_Harvest"),nullptr,nullptr},
        {EDefenseKind::PumpkinMortar,1,TEXT("Evolution_Corona"),TEXT("M_IVCoronaBody"),TEXT("M_CoronaBody")},
        {EDefenseKind::PumpkinMortar,2,TEXT("Evolution_Flower"),TEXT("M_IVFlowerBody"),TEXT("M_FlowerBody")},
        {EDefenseKind::HayBarricade,1,TEXT("Evolution_Bulwark"),TEXT("M_IVBulwarkStraw"),TEXT("M_BulwarkStraw")},
        {EDefenseKind::HayBarricade,2,TEXT("Evolution_Briar"),TEXT("M_IVBriarStraw"),TEXT("M_BriarStraw")},
        {EDefenseKind::Beehive,1,TEXT("Evolution_Sanctuary"),TEXT("M_IVSanctuaryBody"),TEXT("M_SanctuaryBody")}
    };
    auto* PC=CastChecked<APigstyController>(Pig->GetController());
    auto Clear=[&](){for(auto D:Defenses)if(D)D->Destroy();Defenses.Empty();PC->SelectedDefense=nullptr;};
    auto Show=[&](int Index){Clear();const auto& Test=Cases[Index];
        for(int Tier:{4,5}){auto* D=GetWorld()->SpawnActor<APigstyDefense>(FVector(Tier==4 ? -190 : 190,900,0),FRotator::ZeroRotator);D->Configure(this,Test.Kind,PigstyRules::WorldToCell(D->GetActorLocation(),200));D->Level=Tier;D->Branch=Test.Branch;D->Health->Initialize(D->Stats().Health);D->HealingCharges=3;D->NectarCharges=Tier==4 ? 2 : 3;D->RefreshStyle();D->SetActorTickEnabled(false);Defenses.Add(D);
            bool Material=!Test.IV;TArray<UStaticMeshComponent*> Components;D->GetComponents(Components);int Lights=0;TArray<ULightComponent*> LightComponents;D->GetComponents(LightComponents);Lights=LightComponents.Num();bool NonBlocking=true;int AccentCount=0;
            for(auto* C:Components){for(int I=0;I<C->GetNumMaterials();++I)if(C->GetMaterial(I) && (Tier==4 ? Test.IV : Test.V))Material|=C->GetMaterial(I)->GetName()==(Tier==4 ? Test.IV : Test.V);
                if(C->ComponentHasTag(TEXT("EvolutionAccent")) || C->ComponentTags.ContainsByPredicate([](const FName& N){return N.ToString().StartsWith(TEXT("Evolution"));})){NonBlocking&=C->GetCollisionEnabled()==ECollisionEnabled::NoCollision;++AccentCount;}
                if(C->ComponentHasTag(TEXT("LotusHealingRack"))){int S=C->GetMaterialIndex(TEXT("Pipe"));NonBlocking&=S>=0 && C->GetMaterial(S)->GetBlendMode()==BLEND_Opaque;}
            }
            SmokeAssert(Material && NonBlocking && Lights==0,FString::Printf(TEXT("%s tier %d has its shared theme material, non-blocking accents and zero local lights"),Test.Name,Tier));
            if(Test.Kind==EDefenseKind::Beehive && Tier==5){int Cells=0;bool Outward=true;float YMin=10000,YMax=-10000;
                for(auto* C:Components)if(C->ComponentHasTag(TEXT("EvolutionHoneyCell"))){++Cells;const FVector Radial=(C->GetComponentLocation()-D->GetActorLocation()).GetSafeNormal2D(),Facing=C->GetUpVector().GetSafeNormal2D();Outward&=FVector::DotProduct(Radial,Facing)>.99f;const float Y=C->GetRelativeLocation().Y;YMin=FMath::Min(YMin,Y);YMax=FMath::Max(YMax,Y);}
                SmokeAssert(Cells==5 && Outward && YMax-YMin>20,TEXT("five honeycomb cells wrap the hive curve with individual outward-facing normals"));}
            D->UpdateEvolutionVisuals(.01f);
        }
    };
    if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->SetPhase(EPigstyPhase::Preparing);Pig->SetActorHiddenInGame(true);if(PC->GetHUD())PC->GetHUD()->bShowHUD=false;Pig->SetActorLocation({0,900,80});Pig->CameraBoom->TargetArmLength=740;Pig->CameraBoom->bEnableCameraLag=false;Pig->CameraBoom->SetRelativeRotation(FRotator(-32,-115,0));
        bool Assets=true;for(const TCHAR* N:{TEXT("EvolutionLeaf"),TEXT("CalyxLeaf"),TEXT("RootStone"),TEXT("SolarHalo"),TEXT("HoneyRiver")}){auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Evolution/%s.%s"),N,N));Assets&=M && M->GetNumTriangles(0)<=100;}
        SmokeAssert(Assets,TEXT("all five original accessory types stay at or below 100 triangles"));
        if(!Preview){for(int I=0;I<7;++I)Show(I);FinishSmoke();return true;}Show(0);return true;
    }
    const int Index=(SmokeStep-1)/2;
    if(SmokeStep%2==1 && SmokeAge>.85f+Index*.8f){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Cases[Index].Name)+TEXT(".png")),false,false);++SmokeStep;}
    else if(SmokeStep%2==0 && SmokeAge>1.15f+Index*.8f){if(Index>=6){SmokeAssert(!Effects || Effects->ActiveCount()<=64,TEXT("decorative motes use the existing bounded effect pool"));FinishSmoke();}else {Show(Index+1);++SmokeStep;}}
    return true;
}

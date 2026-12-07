#include "PigstyWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace {
#include "PigstyHiveMounts.inl"
UMaterialInterface* EvolutionMaterial(const TCHAR* Name){return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Evolution/M_%s.M_%s"),Name,Name));}
void Surface(UStaticMeshComponent* C,const TCHAR* Name){if(C)if(auto* M=EvolutionMaterial(Name))for(int I=0;I<C->GetNumMaterials();++I)C->SetMaterial(I,M);}
}
void APigstyDefense::ApplyEvolutionStyle()
{
    if(Level<4 || !Branch || !Game)return;
    const bool V=Level>=5;
    if(Kind!=EDefenseKind::CornLauncher && Kind!=EDefenseKind::PumpkinMortar && Kind!=EDefenseKind::HayBarricade && !(Kind==EDefenseKind::Beehive && Branch==1))return;
    const TCHAR* Body=nullptr,*Wood=nullptr;
    if(Kind==EDefenseKind::CornLauncher){Body=V ? Branch==1 ? TEXT("SolarBody") : TEXT("HarvestBody") : Branch==1 ? TEXT("IVSolarBody") : nullptr;Wood=V ? Branch==1 ? TEXT("SolarBase") : TEXT("HarvestBase") : Branch==1 ? TEXT("IVSolarBase") : nullptr;}
    if(Kind==EDefenseKind::PumpkinMortar){Body=V ? Branch==1 ? TEXT("CoronaBody") : TEXT("FlowerBody") : Branch==1 ? TEXT("IVCoronaBody") : TEXT("IVFlowerBody");Wood=V ? Branch==1 ? TEXT("CoronaBase") : TEXT("FlowerBase") : nullptr;}
    if(Kind==EDefenseKind::HayBarricade)Wood=V ? Branch==1 ? TEXT("BulwarkWood") : TEXT("BriarWood") : TEXT("IVWallWood");
    if(Kind==EDefenseKind::Beehive){Body=V ? TEXT("SanctuaryBody") : TEXT("IVSanctuaryBody");Wood=V ? TEXT("SanctuaryWood") : nullptr;}
    // Only tagged original components are changed; charge-dependent glass and lids
    // retain their independent, opaque-pipe material assignments.
    TArray<UStaticMeshComponent*> Components;GetComponents(Components);
    for(auto* C:Components){
        if(C->ComponentHasTag(TEXT("FarmPad")))Surface(C,TEXT("DarkWood"));
        if(Body && C->ComponentHasTag(TEXT("FarmBody")))Surface(C,Body);
        if(Wood && (C->ComponentHasTag(TEXT("FarmBase")) || C->ComponentHasTag(TEXT("WallBand"))))Surface(C,Wood);
        if(C->ComponentHasTag(TEXT("WallStraw")))Surface(C,V ? Branch==1 ? TEXT("BulwarkStraw") : TEXT("BriarStraw") : Branch==1 ? TEXT("IVBulwarkStraw") : TEXT("IVBriarStraw"));
        if(Kind==EDefenseKind::HayBarricade && C->ComponentHasTag(TEXT("TierStructure")) && !C->ComponentHasTag(TEXT("WallStraw")) && !C->ComponentHasTag(TEXT("HandcraftedShield")) && !C->ComponentHasTag(TEXT("MeshyBriarRail")))Surface(C,Wood);
        if(V && C->ComponentHasTag(TEXT("MeshyFocus")))Surface(C,TEXT("FocusSolar"));
        if(V && C->ComponentHasTag(TEXT("MeshyRepeatBarrel")))Surface(C,TEXT("RepeatHarvest"));
        if(V && C->ComponentHasTag(TEXT("MeshyBriarRail")))Surface(C,TEXT("BriarHook"));
        if(V && C->ComponentHasTag(TEXT("HandcraftedClusterPod"))){
            for(const TCHAR* Slot:{TEXT("PumpkinOrange"),TEXT("PumpkinShade")}){int I=C->GetMaterialIndex(Slot);if(I>=0)C->SetMaterial(I,EvolutionMaterial(TEXT("PumpkinAmber")));}
            for(const TCHAR* Slot:{TEXT("LeafGreen"),TEXT("LeafEdge")}){int I=C->GetMaterialIndex(Slot);if(I>=0)C->SetMaterial(I,EvolutionMaterial(TEXT("Calyx")));}
        }
    }
    auto Piece=[&](const TCHAR* Name,FVector P,FVector S,FRotator R,const TCHAR* Material,bool Moving,const TCHAR* Tag){
        auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Evolution/%s.%s"),Name,Name));if(!M)return (UStaticMeshComponent*)nullptr;
        auto* Parent=Moving ? Turret.Get() : RootComponent.Get();auto* C=PigstyVisual::Part(this,Parent,TEXT("Cube"),P-(Moving ? Turret->GetRelativeLocation() : FVector::ZeroVector),S,FLinearColor::White,R);C->SetStaticMesh(M);
        for(int I=0;I<M->GetStaticMaterials().Num();++I)C->SetMaterial(I,M->GetMaterial(I));if(Material)Surface(C,Material);
        C->SetCastShadow(false);C->SetCanEverAffectNavigation(false);C->bAffectDynamicIndirectLighting=false;C->bAffectDistanceFieldLighting=false;C->ComponentTags.Add(Tag);TierParts.Add(C);
        if(Moving && MovingMesh)C->AttachToComponent(MovingMesh,FAttachmentTransformRules::KeepWorldTransform);
        return C;
    };
    auto Simple=[&](const TCHAR* Shape,FVector P,FVector S,FRotator R,const TCHAR* Mat,bool Moving){
        auto* Parent=Moving ? Turret.Get() : RootComponent.Get();auto* C=PigstyVisual::Part(this,Parent,Shape,P-(Moving ? Turret->GetRelativeLocation() : FVector::ZeroVector),S,FLinearColor::White,R);Surface(C,Mat);C->SetCastShadow(false);C->ComponentTags.Add(TEXT("EvolutionAccent"));TierParts.Add(C);return C;
    };
    if(Kind==EDefenseKind::CornLauncher){
        if(Branch==1){
            Piece(TEXT("SolarHalo"),{116,0,132},FVector(V ? 1.03f : .89f),FRotator::ZeroRotator,V ? TEXT("SolarHalo") : TEXT("IVHalo"),true,TEXT("EvolutionSolarHalo"));
            if(V){Piece(TEXT("EvolutionLeaf"),{111,0,115},FVector(.5f),FRotator(0,90,0),TEXT("GoldCrystal"),true,TEXT("EvolutionSolarCore"));for(int Side:{-1,1})Piece(TEXT("EvolutionLeaf"),{96,Side*23.f,135},FVector(.38f),FRotator(0,0,Side*52.f),TEXT("GoldCrystal"),true,TEXT("EvolutionLeafCrystal"));}
        }else {
            Simple(TEXT("Cylinder"),{-15,0,124},{.80f,.80f,.45f},FRotator(90,0,0),V ? TEXT("Copper") : TEXT("DarkWood"),true);
            if(V)for(int Side:{-1,1})for(float Z:{116.f,132.f})Simple(TEXT("Cube"),{-32,Side*39.f,Z},{.39f,.05f,.065f},FRotator::ZeroRotator,TEXT("VentEnergy"),true);
        }return;
    }
    if(Kind==EDefenseKind::PumpkinMortar && V){
        if(Branch==1){for(int Side:{-1,1})Piece(TEXT("EvolutionLeaf"),{-79,-47+Side*25.f,75},FVector(.95f),FRotator(0,0,Side*24.f),TEXT("GoldCrystal"),false,TEXT("EvolutionReactorFin"));}
        else {for(int I=0;I<3;++I)Piece(TEXT("CalyxLeaf"),{-45,(I-1)*35.f,52},FVector(.92f),FRotator(0,(I-1)*38.f,0),nullptr,false,TEXT("EvolutionCalyx"));}
        return;
    }
    if(Kind==EDefenseKind::HayBarricade && V){
        if(Branch==1){for(int Side:{-1,1})Piece(TEXT("RootStone"),{Side*59.f,76,8},{.95f,.95f,1.2f},FRotator::ZeroRotator,nullptr,false,TEXT("EvolutionButtress"));}
        else {for(int Side:{-1,1})Piece(TEXT("CalyxLeaf"),{Side*62.f,76,10},{.55f,.55f,.65f},FRotator(0,Side*45.f,Side*24.f),TEXT("Calyx"),false,TEXT("EvolutionRootClasp"));}
        return;
    }
    if(Kind==EDefenseKind::Beehive && V){
        Piece(TEXT("HoneyRiver"),FVector::ZeroVector,FVector(1),FRotator::ZeroRotator,TEXT("HoneyAmber"),false,TEXT("EvolutionHoneyRiver"));
        for(int Side:{-1,1})Piece(TEXT("EvolutionLeaf"),{Side*60.f,65,12},FVector(1.1f),FRotator(Side*25.f,0,0),nullptr,false,TEXT("EvolutionSanctuaryLeaf"));
        // Existing forty-triangle honeycomb socket is re-used as warm wax inlays.
        if(auto* Hex=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/EmperorHive/EmperorHexSocket.EmperorHexSocket")))for(int I=0;I<5;++I){
            const auto& Mount=PigstyHiveMounts[I];
            auto* C=Simple(TEXT("Cube"),Mount.Position,Mount.Scale,FRotationMatrix::MakeFromZ(Mount.Normal).Rotator(),TEXT("HoneyCell"),false);C->SetStaticMesh(Hex);for(int J=0;J<Hex->GetStaticMaterials().Num();++J)C->SetMaterial(J,EvolutionMaterial(Hex->GetStaticMaterials()[J].MaterialSlotName.ToString().Contains(TEXT("Energy")) ? TEXT("HoneyAmber") : TEXT("HoneyGold")));C->ComponentTags.Add(TEXT("EvolutionHoneyCell"));
        }
        auto* Aura=Simple(TEXT("Plane"),{0,0,18},{2.5f,2.5f,1},FRotator::ZeroRotator,TEXT("SanctuaryAura"),false);Aura->ComponentTags.Add(TEXT("EvolutionSanctuaryAura"));
    }
}
void APigstyDefense::UpdateEvolutionVisuals(float Delta)
{
    EvolutionHitFXClock=FMath::Max(0.f,EvolutionHitFXClock-Delta);
    if(Level<4 || !Game || !Game->IsPlayable() || IsBarricade())return;
    EvolutionFXClock-=Delta;if(EvolutionFXClock>0)return;EvolutionFXClock=Level>=5 ? 2.2f : 4.f;
    const bool V=Level>=5;const FVector P=GetActorLocation();
    if(Kind==EDefenseKind::PumpkinMortar && Branch==1 && V)Game->FX(TEXT("UpgradeMote"),P+FVector(-55,-47,146),FLinearColor(1,.78f,.23f,.5f),.14f,this);
    if(Kind==EDefenseKind::PumpkinMortar && Branch==2){Game->FX(TEXT("Leaf"),P+FVector(-35,42,105),FLinearColor(1,.61f,.10f,V ? .45f : .22f),V ? .18f : .12f,this);}
    if(Kind==EDefenseKind::Beehive && Branch==1){Game->FX(TEXT("Honey"),P+FVector(52,24,134),FLinearColor(.6f,1,.45f,V ? .35f : .16f),V ? .2f : .12f,this);}
}

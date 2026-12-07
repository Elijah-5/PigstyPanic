#include "PigstyWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

TArray<TObjectPtr<UStaticMeshComponent>> PigstyVisual::TierDecor(AActor* Owner,USceneComponent* Base,USceneComponent* Turret,EDefenseKind Kind,int32 Level,int32 Branch,const FDefenseSpec* Style)
{
    TArray<TObjectPtr<UStaticMeshComponent>> Parts;if(Level<2)return Parts;
    const FLinearColor Steel(.12f,.18f,.17f),Oak(.34f,.18f,.07f),Brass(.78f,.48f,.12f),Gold(1,.65f,.12f),Teal(.12f,.62f,.58f),Leaf(.2f,.48f,.12f);
    const FLinearColor Accent=Branch==2 ? Teal : Gold;
    auto Add=[&](bool Moving,const TCHAR* Shape,FVector P,FVector S,FLinearColor C,FRotator R=FRotator::ZeroRotator){auto* Parent=Moving ? Turret : Base;auto* V=Part(Owner,Parent,Shape,P-(Parent==Base ? FVector::ZeroVector : Parent->GetRelativeLocation()),S,C,R);V->ComponentTags.Add(TEXT("TierStructure"));Parts.Add(V);return V;};
    if(Level==2)for(int X:{-1,1})for(int Y:{-1,1})Add(false,TEXT("Cube"),{X*72.f,Y*72.f,18},{.18f,.18f,.16f},Brass);
    if(Level==2 && Kind==EDefenseKind::Beehive){
        for(int Y:{-1,1}){Add(false,TEXT("Sphere"),{59,Y*32.f,116},{.10f,.23f,.23f},Steel);Add(false,TEXT("Cube"),{57,Y*32.f,142},{.16f,.45f,.11f},Gold);}
    }
    if(Level<3)return Parts;
    if(Level>=5 && Kind==EDefenseKind::Beehive && Branch==2){
        const FLinearColor Black(.015f,.008f,.025f);FBox Body(FVector(-70,-70,15),FVector(70,70,155));
        if(Style)if(auto* HiveMesh=Style->Mesh.LoadSynchronous())Body=HiveMesh->GetBounds().GetBox().TransformBy(FTransform(Style->MeshRotation,Style->MeshOffset,Style->MeshScale));
        const FVector Center=Body.GetCenter(),Extent=Body.GetExtent();const float Height=Body.Max.Z-Body.Min.Z;
        // Put each cone's actual mesh bottom deep inside the hive, rather than guessing its pivot.
        auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
        if(Cone)for(int I=0;I<6;++I){const float A=I*PI/3;const FVector Axis(FMath::Cos(A)*.8f,FMath::Sin(A)*.8f,.6f);
            const FVector SpikeBase(Center.X+FMath::Cos(A)*Extent.X*.25f,Center.Y+FMath::Sin(A)*Extent.Y*.25f,Body.Min.Z+Height*.50f);
            const float Length=FMath::Max(50.f,FMath::Max(Extent.X,Extent.Y)*1.35f);const FVector Scale(.23f,.23f,Length/FMath::Max(1.f,Cone->GetBounds().BoxExtent.Z*2));const FRotator R=FRotationMatrix::MakeFromZ(Axis).Rotator();
            Add(false,TEXT("Cone"),SpikeBase-R.RotateVector(FVector(0,0,(Cone->GetBounds().Origin.Z-Cone->GetBounds().BoxExtent.Z)*Scale.Z)),Scale,Black,R);
        }
        // Reuse one forty-triangle socket to give the old hive a readable honeycomb silhouette.
        if(auto* Cell=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/EmperorHive/EmperorHexSocket.EmperorHexSocket"))){
            for(int Row=0;Row<2;++Row)for(int I=0;I<8;++I){const float H=Row==0 ? .25f : .55f,A=I*PI/4+Row*PI/8,Radius=1.12f-.45f*H;const FVector Normal(FMath::Cos(A),FMath::Sin(A),0);
                const FVector P(Center.X+FMath::Cos(A)*Extent.X*Radius,Center.Y+FMath::Sin(A)*Extent.Y*Radius,Body.Min.Z+Height*H);
                auto* C=Add(false,TEXT("Cube"),P,FVector(.95f),Black,FRotationMatrix::MakeFromZ(Normal).Rotator());C->SetStaticMesh(Cell);for(int M=0;M<Cell->GetStaticMaterials().Num();++M)C->SetMaterial(M,Cell->GetMaterial(M));
            }
        }
        if(auto* G=Cast<APigstyGameMode>(Owner->GetWorld()->GetAuthGameMode()))if(auto* Crown=G->Balance->QueenAccessory.LoadSynchronous()){
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_EmperorCrown.M_EmperorCrown"));float Bottom=Body.Max.Z-6;
            for(int I=0;I<2;++I){const FRotator R(0,0,0);const FBox Rotated=Crown->GetBounds().GetBox().TransformBy(FTransform(R));const float DesiredHeight=I==0 ? 64.f : 36.f;const float Scale=DesiredHeight/FMath::Max(1.f,Rotated.Max.Z-Rotated.Min.Z);const FBox Bounds=Rotated.TransformBy(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(Scale)));
                const FVector P(Center.X-Bounds.GetCenter().X,Center.Y-Bounds.GetCenter().Y,Bottom-Bounds.Min.Z);
                auto* C=Add(false,TEXT("Cube"),P,FVector(Scale),Black,R);C->SetStaticMesh(Crown);if(Mat)for(int M=0;M<Crown->GetStaticMaterials().Num();++M)C->SetMaterial(M,Mat);C->ComponentTags.Add(I==0 ? TEXT("EmperorCrownLarge") : TEXT("EmperorCrownSmall"));Bottom+=DesiredHeight+10;
            }
        }
        return Parts;
    }
    auto KitPart=[&](const TCHAR* Name,FVector P,float Scale,FRotator R,const TCHAR* Tag){
        auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Accessories/Handcrafted/%s.%s"),Name,Name));if(!M)return (UStaticMeshComponent*)nullptr;
        auto* C=Add(false,TEXT("Cube"),P,FVector(Scale),FLinearColor::White,R);C->SetStaticMesh(M);for(int I=0;I<M->GetStaticMaterials().Num();++I)C->SetMaterial(I,M->GetMaterial(I));C->ComponentTags.Add(Tag);return C;
    };
    if(Kind==EDefenseKind::PumpkinMortar && Level>=4 && LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/PumpkinPod.PumpkinPod"))){
        if(Branch==1){
            auto* Reactor=KitPart(TEXT("PumpkinReactor"),{-55,-47,48},Level>=5 ? 1.02f : .84f,FRotator(0,90,0),TEXT("HandcraftedReactor"));
            if(Reactor && Level>=5)for(auto Pair:{TPair<const TCHAR*,const TCHAR*>(TEXT("ReactorSeed"),TEXT("SolarSeed")),TPair<const TCHAR*,const TCHAR*>(TEXT("ReactorEnergy"),TEXT("SolarEnergy"))}){
                const int Slot=Reactor->GetMaterialIndex(Pair.Key);if(Slot>=0)if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Accessories/Handcrafted/M_Kit%s.M_Kit%s"),Pair.Value,Pair.Value)))Reactor->SetMaterial(Slot,Mat);
            }
            for(int Y:{-1,1})Add(false,TEXT("Cube"),{-20,Y*57.f,29},{.75f,.14f,.16f},Brass);
            Add(false,TEXT("Cube"),{-54,72,25},{.7f,.35f,.14f},Oak);
            if(auto* G=Cast<APigstyGameMode>(Owner->GetWorld()->GetAuthGameMode())){const FVector P(-54,72,34);const FRotator R(0,90,0);auto* W=Warhead(Owner,Base,G->Balance,P,.57f);W->SetRelativeRotation(R);W->SetRelativeLocation(P+R.RotateVector(G->Balance->NuclearWarheadOffset*.57f));Parts.Add(W);}
        }else{
            const int PerSide=Level>=5 ? 3 : 2;
            for(int Y:{-1,1})for(int I=0;I<PerSide;++I){const float X=PerSide==3 ? (I-1)*62.f : (I-.5f)*78;KitPart(TEXT("PumpkinPod"),{X,Y*66.f,36},Level>=5 ? .66f : .72f,FRotator(0,Y*18.f,0),TEXT("HandcraftedClusterPod"));}
        }
        return Parts;
    }
    if(Kind==EDefenseKind::HayBarricade && Branch==1 && Level>=4 && LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/FarmShield.FarmShield"))){
        Add(false,TEXT("Cube"),{0,0,14},{1.85f,1.75f,.18f},Oak);
        for(int X:{-1,1})for(int Y:{-1,1})Add(false,TEXT("Cube"),{X*76.f,Y*68.f,Level>=5 ? 76.f : 65.f},{.13f,.13f,Level>=5 ? 1.30f : 1.10f},Oak);
        for(int Y:{-1,1}){
            for(float Z:{35.f,Level>=5 ? 128.f : 108.f})Add(false,TEXT("Cube"),{0,Y*79.f,Z},{1.7f,.10f,.12f},Brass);
            KitPart(TEXT("FarmShield"),{0,Y*83.f,Level>=5 ? 94.f : 86.f},Level>=5 ? 1.04f : .88f,FRotator(0,Y*90.f,0),TEXT("HandcraftedShield"));
        }
        if(Level>=5)for(int X:{-1,1})Add(false,TEXT("Cube"),{X*40.f,0,117},{.72f,1.48f,.30f},Style ? Style->Color : Gold)->ComponentTags.Add(TEXT("WallStraw"));
        return Parts;
    }
    if(Kind==EDefenseKind::Scarecrow && Level>=3 && LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/FarmShield.FarmShield"))){
        const bool Wide=Branch==1;const auto C=Wide ? Teal : FLinearColor(.45f,.7f,1);
        for(int Side:{-1,1})Add(false,TEXT("Cylinder"),{Side*69.f,0,22},{.26f,.26f,.08f},C);
        KitPart(TEXT("FarmShield"),{0,57,66},Level>=4 ? .63f : .46f,FRotator(0,90,0),TEXT("HandcraftedShield"));
        return Parts;
    }
    auto MeshyPart=[&](const TCHAR* Name,bool Moving,FVector Anchor,FVector Scale,FRotator R,const TCHAR* Tag){
        auto* M=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/Accessories/MeshyKit/%s.%s"),Name,Name));if(!M)return (UStaticMeshComponent*)nullptr;
        auto* C=Add(Moving,TEXT("Cube"),Anchor-R.RotateVector(M->GetBounds().Origin*Scale),Scale,FLinearColor::White,R);C->SetStaticMesh(M);for(int I=0;I<M->GetStaticMaterials().Num();++I)C->SetMaterial(I,M->GetMaterial(I));C->ComponentTags.Add(Tag);return C;
    };
    if(Kind==EDefenseKind::CornLauncher && Level>=4 && LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/MeshyKit/LeafFocus.LeafFocus"))){
        UStaticMeshComponent* Primary=nullptr;if(Style)for(USceneComponent* Child:Turret->GetAttachChildren())if(auto* C=Cast<UStaticMeshComponent>(Child))if(C->GetStaticMesh()==Style->Mesh.LoadSynchronous()){Primary=C;break;}
        if(Primary)Primary->SetVisibility(Branch!=2,false);
        if(Branch==1){
            auto* C=MeshyPart(TEXT("LeafFocus"),true,{90,0,132},FVector(Level>=5 ? 1.06f : .92f),FRotator(0,90,0),TEXT("MeshyFocus"));
            if(C && Primary)C->AttachToComponent(Primary,FAttachmentTransformRules::KeepWorldTransform);
        }else{
            const int N=Level>=5 ? 3 : 2;
            for(int I=0;I<N;++I){const float Y=N==3 ? (I==0 ? 0.f : I==1 ? -22.f : 22.f) : (I-.5f)*37;const float Z=N==3 ? (I==0 ? 152.f : 117.f) : 128.f;auto* C=MeshyPart(TEXT("RepeatBarrel"),true,{67,Y,Z},{1.30f,.53f,.53f},FRotator::ZeroRotator,TEXT("MeshyRepeatBarrel"));if(C && Primary)C->AttachToComponent(Primary,FAttachmentTransformRules::KeepWorldTransform);}
            Add(true,TEXT("Cylinder"),{0,0,91},{1.1f,1.1f,.14f},Steel);
            Add(true,TEXT("Cube"),{-25,0,100},{.50f,.96f,.12f},Oak);
        }
        return Parts;
    }
    if(Kind==EDefenseKind::HayBarricade && Branch==2 && Level>=4 && LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/MeshyKit/BriarRail.BriarRail"))){
        Add(false,TEXT("Cube"),{0,0,14},{1.85f,1.75f,.18f},Oak);
        for(int X:{-1,1})for(int Y:{-1,1})Add(false,TEXT("Cube"),{X*76.f,Y*67.f,Level>=5 ? 76.f : 65.f},{.13f,.13f,Level>=5 ? 1.30f : 1.10f},Leaf);
        if(Level>=5)for(int X:{-1,1})Add(false,TEXT("Cube"),{X*40.f,0,117},{.72f,1.48f,.30f},Style ? Style->Color : Gold)->ComponentTags.Add(TEXT("WallStraw"));
        for(int Y:{-1,1}){MeshyPart(TEXT("BriarRail"),false,{0,Y*83.f,84},FVector(1.62f),FRotator(0,Y>0 ? 180 : 0,0),TEXT("MeshyBriarRail"));if(Level>=5)MeshyPart(TEXT("BriarRail"),false,{0,Y*83.f,133},FVector(1.62f),FRotator(0,Y>0 ? 180 : 0,0),TEXT("MeshyBriarRail"));}
        return Parts;
    }
    if(Style){
        const bool Healing=Level>=3 && Kind==EDefenseKind::Beehive && Branch==1;
        auto Ref=Level>=4 ? Healing ? Style->TierFourAAccessory : Style->TierFourAccessory : Branch==1 ? Style->BranchAAccessory : Style->BranchBAccessory;
        if(auto* M=Ref.LoadSynchronous()){
            if(Healing)if(auto* Sectioned=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/LotusHealing/LotusHealing_Sectioned.LotusHealing_Sectioned")))M=Sectioned;
            FVector P=Healing ? Style->EvolutionAOffset : Style->AccessoryOffset;FRotator R=Healing ? Style->EvolutionARotation : Style->AccessoryRotation;
            // Keep all three lids visible at the foot of the hive, facing the gameplay camera.
            if(Healing){P.X=0;P.Y=85;R=FRotator::ZeroRotator;}
            auto* V=Add(Kind==EDefenseKind::CornLauncher || Kind==EDefenseKind::PumpkinMortar || Kind==EDefenseKind::MudSprinkler,TEXT("Cube"),P,Healing ? Style->EvolutionAScale : Style->AccessoryScale,FLinearColor::White,R);
            V->SetStaticMesh(M);for(int I=0;I<M->GetStaticMaterials().Num();++I)V->SetMaterial(I,M->GetMaterial(I));
            if(Healing){V->ComponentTags.Add(TEXT("LotusHealingRack"));V->SetCastShadow(false);}return Parts;
        }
    }
    // Each silhouette uses its own farm material and function, rather than a shared crown.
    if(Level>=3 && Kind==EDefenseKind::Beehive && Branch==1){
        Add(false,TEXT("Cube"),{0,78,23},{1.7f,.42f,.12f},Oak);
        for(int X:{-1,1})Add(false,TEXT("Cube"),{X*70.f,78,12},{.12f,.32f,.24f},Brass);
        Add(false,TEXT("Cube"),{0,57,42},{1.65f,.08f,.16f},Oak);
        if(Level>=5)for(int X:{-1,0,1}){Add(false,TEXT("Sphere"),{X*40.f,-62,92},{.22f,.18f,.26f},Gold);Add(false,TEXT("Cone"),{X*40.f,-62,115},{.13f,.12f,.22f},Leaf);}
        return Parts;
    }
    if(Kind==EDefenseKind::CornPatch)
    {
        if(Branch==2){Add(false,TEXT("Cube"),{0,-62,34},{.78f,.46f,.46f},Oak);Add(false,TEXT("Cube"),{0,-62,57},{.83f,.5f,.06f},Brass);Add(false,TEXT("Cylinder"),{-60,0,92},{.055f,.055f,1.4f},Steel);Add(false,TEXT("Cube"),{-60,0,140},{.08f,.62f,.30f},Leaf,FRotator(0,0,25));}
        else {for(int X:{-1,1}){Add(false,TEXT("Cylinder"),{X*52.f,-42,95},{.045f,.045f,1.45f},Leaf);Add(false,TEXT("Sphere"),{X*52.f,-42,142},{.28f,.22f,.47f},Gold);Add(false,TEXT("Cube"),{X*52.f,-42,80},{.65f,.06f,.10f},Leaf,FRotator(0,0,X*25));}Add(false,TEXT("Cube"),{0,65,42},{.65f,.3f,.52f},Oak);Add(false,TEXT("Cube"),{55,-58,140},{.14f,.55f,.14f},Teal);Add(false,TEXT("Cube"),{55,-58,140},{.14f,.14f,.55f},Teal);}
    }
    else if(Kind==EDefenseKind::CornLauncher)
    {
        if(Level<4){
        const int Count=Branch==2 ? 2 : 1;
        for(int I=0;I<Count;++I){const float Y=Count==1 ? 0 : I==0 ? -29 : 29;Add(true,TEXT("Cylinder"),{68,Y,132},Branch==2 ? FVector(.25f,.25f,1.12f) : FVector(.39f,.39f,1.3f),Steel,FRotator(-90,0,0));Add(true,TEXT("Cylinder"),{Branch==2 ? 126.f : 134.f,Y,132},Branch==2 ? FVector(.27f,.27f,.1f) : FVector(.41f,.41f,.1f),Accent,FRotator(-90,0,0));Add(true,TEXT("Cylinder"),{Branch==2 ? 132.f : 140.f,Y,132},Branch==2 ? FVector(.20f,.20f,.02f) : FVector(.32f,.32f,.02f),FLinearColor(.025f,.04f,.03f),FRotator(-90,0,0));}
        Add(true,TEXT("Cube"),{-45,0,70},{.45f,1.1f,.55f},Oak);
        for(int Y:{-1,1}){Add(true,TEXT("Cube"),{25,Y*48.f,112},{.95f,.08f,.26f},Leaf,FRotator(0,0,Y*24));}


        }else{
        if(Level>=4 && Branch==1){
            Add(true,TEXT("Cylinder"),{96,0,132},{.5f,.5f,.16f},Brass,FRotator(-90,0,0));
            for(int I=0;I<(Level>=5 ? 6 : 4);++I){const float A=I*2*PI/(Level>=5 ? 6 : 4);Add(true,TEXT("Cone"),{110,FMath::Cos(A)*30,132+FMath::Sin(A)*30},{.17f,.17f,.55f},Leaf,FRotationMatrix::MakeFromZ(FVector(.6f,FMath::Cos(A),FMath::Sin(A))).Rotator());}
            Add(true,TEXT("Sphere"),{113,0,132},FVector(Level>=5 ? .22f : .16f),FLinearColor(1,.94f,.45f));
            if(Level>=5)for(int Y:{-1,1}){Add(false,TEXT("Cylinder"),{-48,Y*52.f,90},{.22f,.22f,.85f},Leaf);Add(false,TEXT("Sphere"),{-48,Y*52.f,140},{.29f,.29f,.2f},Gold);}
        }else{
            const int Count=Level>=5 ? 3 : Branch==2 ? 2 : 1;
            for(int I=0;I<Count;++I){const float Y=(I-(Count-1)*.5f)*29;Add(true,TEXT("Cylinder"),{68,Y,132},{.23f,.23f,1.12f},Steel,FRotator(-90,0,0));Add(true,TEXT("Cylinder"),{126,Y,132},{.27f,.27f,.1f},Accent,FRotator(-90,0,0));Add(true,TEXT("Cylinder"),{132,Y,132},{.20f,.20f,.02f},FLinearColor(.025f,.04f,.03f),FRotator(-90,0,0));}
            if(Level>=4)for(int Y:{-1,1})Add(true,TEXT("Cylinder"),{-28,Y*58.f,95},{.4f,.4f,.8f},Gold,FRotator(90,0,0));
        }
        Add(true,TEXT("Cube"),{-45,0,70},{.45f,1.1f,.55f},Oak);for(int Y:{-1,1})Add(true,TEXT("Cube"),{25,Y*48.f,112},{.95f,.08f,.26f},Leaf,FRotator(0,0,Y*24));

        }
    }
    else if(Kind==EDefenseKind::HayBarricade)
    {
        if(Level>=4){
            Add(false,TEXT("Cube"),{0,0,14},{1.85f,1.75f,.18f},Oak);
            for(int X:{-1,1})Add(false,TEXT("Cube"),{X*76.f,0,78},{.20f,1.65f,1.42f},Branch==1 ? Oak : Leaf);
            if(Branch==1){for(int Y:{-1,1}){Add(false,TEXT("Cube"),{0,Y*80.f,80},{1.68f,.12f,.24f},Steel);Add(false,TEXT("Cube"),{0,Y*84.f,98},{.76f,.14f,.48f},Brass);}if(Level>=5){for(int X:{-1,0,1})Add(false,TEXT("Cube"),{X*58.f,0,147},{.36f,1.35f,.38f},Oak);Add(false,TEXT("Cube"),{0,0,124},{1.85f,.2f,.18f},Brass);}}
            else {for(int Y:{-1,1})for(int X:{-1,0,1}){Add(false,TEXT("Cylinder"),{X*48.f,Y*68.f,90},{.10f,.10f,1.20f},Leaf,FRotator(0,0,25));if(Level>=5)Add(false,TEXT("Cone"),{X*49.f,Y*77.f,130},{.28f,.28f,.62f},Brass,FRotator(0,0,Y*50));}}
        }
        if(Branch==1){for(int X:{-1,1})for(int Y:{-1,1})Add(false,TEXT("Cube"),{X*69.f,Y*69.f,69},{.17f,.17f,1.36f},Steel);for(int Y:{-1,1})for(float Z:{35.f,94.f})Add(false,TEXT("Cube"),{0,Y*81.f,Z},{1.7f,.09f,.14f},Brass);}
        else {for(int Y:{-1,1})for(int X:{-1,0,1})Add(false,TEXT("Cone"),{X*51.f,Y*80.f,66},{.22f,.22f,.7f},Steel,FRotator(0,0,Y*63));Add(false,TEXT("Cube"),{0,0,112},{1.7f,.2f,.12f},Teal);}
    }
    else if(Kind==EDefenseKind::PumpkinMortar)
    {
        if(Level>=4 && Branch==2)for(int I=0;I<(Level>=5 ? 6 : 4);++I){const float A=I*PI/3;Add(false,TEXT("Sphere"),{-35+FMath::Cos(A)*48,FMath::Sin(A)*62,85},{.34f,.34f,.32f},Gold);Add(false,TEXT("Cone"),{-35+FMath::Cos(A)*48,FMath::Sin(A)*62,106},{.13f,.13f,.22f},Leaf);}
        if(Level>=5 && Branch==1){auto* Reactor=Add(false,TEXT("Cylinder"),{-48,0,125},{.55f,.55f,.95f},Steel);if(auto* M=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_SolarReactor.M_SolarReactor")))Reactor->SetMaterial(0,M);for(int I=0;I<4;++I){const float A=I*PI/2;Add(false,TEXT("Cube"),{-48+FMath::Cos(A)*29,FMath::Sin(A)*29,130},{.10f,.10f,.68f},Gold);}Add(false,TEXT("Sphere"),{-48,0,179},FVector(.33f),FLinearColor(1,.88f,.43f));}

        if(Level>=4 && Branch==1){
            Add(false,TEXT("Cube"),{-54,78,25},{.7f,.35f,.14f},Oak);
            if(auto* G=Cast<APigstyGameMode>(Owner->GetWorld()->GetAuthGameMode())){const FVector P(-54,78,34);const FRotator R(0,90,0);auto* W=Warhead(Owner,Base,G->Balance,P,.65f);W->SetRelativeRotation(R);W->SetRelativeLocation(P+R.RotateVector(G->Balance->NuclearWarheadOffset*.65f));Parts.Add(W);}
        }
        if(Branch==1){for(int Y:{-1,1}){Add(true,TEXT("Cube"),{0,Y*58.f,91},{.65f,.18f,1.1f},FLinearColor(.64f,.26f,.055f),FRotator(-18,0,0));Add(false,TEXT("Sphere"),{-52,Y*43.f,58},{.53f,.53f,.46f},Gold);Add(false,TEXT("Cylinder"),{-52,Y*43.f,85},{.08f,.08f,.2f},Leaf);}Add(true,TEXT("Cube"),{0,0,31},{1.25f,1.45f,.22f},Brass);}
        else {for(int I=0;I<3;++I){Add(true,TEXT("Cylinder"),{55,(I-1)*32.f,158},{.25f,.25f,.65f},Steel,FRotator(-40,0,0));Add(true,TEXT("Cylinder"),{77,(I-1)*32.f,184},{.27f,.27f,.07f},Teal,FRotator(-40,0,0));Add(true,TEXT("Cylinder"),{80,(I-1)*32.f,187},{.21f,.21f,.015f},FLinearColor(.025f,.04f,.03f),FRotator(-40,0,0));Add(false,TEXT("Sphere"),{-48,(I-1)*45.f,61},{.33f,.33f,.32f},Gold);}Add(true,TEXT("Cube"),{18,0,143},{.28f,1.4f,.16f},Leaf);}
    }
    else if(Kind==EDefenseKind::MudSprinkler)
    {
        if(Branch==1){for(int Y:{-1,1}){Add(false,TEXT("Cylinder"),{-48,Y*46.f,78},{.38f,.38f,1.25f},Teal);Add(false,TEXT("Cylinder"),{-48,Y*46.f,144},{.4f,.4f,.11f},Brass);}Add(true,TEXT("Cylinder"),{0,0,165},{.17f,.17f,.55f},Steel);}
        else {Add(true,TEXT("Cube"),{0,0,165},{1.75f,.12f,.13f},Steel);Add(true,TEXT("Cube"),{0,0,165},{.12f,1.75f,.13f},Steel);for(int I=0;I<4;++I){const float A=I*PI/2;Add(true,TEXT("Sphere"),{FMath::Cos(A)*80,FMath::Sin(A)*80,163},{.23f,.23f,.18f},Teal);}}
    }
    else if(Kind==EDefenseKind::Scarecrow){
        const bool Wide=Branch==1;const auto GuardianAccent=Wide ? Teal : FLinearColor(.45f,.7f,1);
        for(int Side:{-1,1}){Add(false,TEXT("Cylinder"),{Side*69.f,0,22},{.26f,.26f,.08f},GuardianAccent);if(Level==4)Add(false,TEXT("Cube"),{Side*62.f,0,130},{.14f,.14f,.3f},GuardianAccent,FRotator(0,0,25));}
        Add(false,TEXT("Sphere"),{0,0,190},Level==4 ? FVector(.18f) : FVector(.12f),GuardianAccent);
    }
    else if(Kind==EDefenseKind::Beehive)
    {
        // Six-sided wax entrances make the swarm branch read as a honeycomb nursery.
        const int Hives=1;
        for(int H=0;H<Hives;++H){const float Y=(H-(Hives-1)*.5f)*52;
            Add(false,TEXT("Sphere"),{63,Y,122},{.12f,.35f,.35f},Steel);
            for(int I=0;I<6;++I){const float A=I*PI/3;Add(false,TEXT("Cube"),{68,Y+FMath::Cos(A)*26,122+FMath::Sin(A)*26},{.13f,.32f,.10f},Gold,FRotator(0,0,I*60.f+90));}}
        if(Branch==1){for(int Y:{-1,1}){Add(false,TEXT("Sphere"),{-10,Y*65.f,138},{.45f,.45f,.37f},Gold);Add(false,TEXT("Sphere"),{12,Y*65.f,138},{.04f,.18f,.16f},Steel);}}
        if(Branch==2){
            for(int Y:{-1,1}){Add(false,TEXT("Sphere"),{-12,Y*65.f,185},{.26f,.72f,.13f},FLinearColor(.88f,.93f,.69f),FRotator(0,Y*24.f,0));Add(false,TEXT("Cylinder"),{15,Y*25.f,196},{.05f,.05f,.54f},Steel,FRotator(Y*25.f,0,0));Add(false,TEXT("Sphere"),{15,Y*36.f,222},{.15f,.15f,.15f},Gold);}
            Add(false,TEXT("Cone"),{70,0,173},{.20f,.20f,.51f},FLinearColor(.45f,.13f,.56f),FRotator(48,0,0));
            if(Level==4){for(int I=0;I<6;++I){const float A=I*PI/3;Add(false,TEXT("Cube"),{FMath::Cos(A)*39,FMath::Sin(A)*39,196},{.45f,.12f,.16f},Gold,FRotator(0,I*60.f+90,0));}Add(false,TEXT("Sphere"),{48,0,208},{.22f,.27f,.28f},FLinearColor(.62f,.16f,.72f));}
        }
    }
    return Parts;
}
void APigstyDefense::RefreshStyle()
{
    for(UStaticMeshComponent* Part:TierParts)if(Part)Part->DestroyComponent();TierParts.Empty();HealingVials.Empty();LotusRack=nullptr;VisibleNectarCharges=INDEX_NONE;VisibleHealingCharges=INDEX_NONE;HealingVialPulseRemaining=0;
    TierParts=PigstyVisual::TierDecor(this,RootComponent,Turret,Kind,Level,Branch,&Spec());
    for(UStaticMeshComponent* C:TierParts)if(C && C->ComponentHasTag(TEXT("LotusHealingRack"))){
        LotusRack=C;
    }
    if(Kind==EDefenseKind::Beehive && Level>=3 && Branch==1 && Stats().HealFraction>0 && Game && !LotusRack){
        if(auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_Farm.M_Farm"))){ChargedVialMaterial=UMaterialInstanceDynamic::Create(Base,this);ChargedVialMaterial->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.035f,.48f,.16f));ChargedVialMaterial->SetVectorParameterValue(TEXT("Color"),FLinearColor(.035f,.48f,.16f));}
        auto* Mesh=Game->Balance->HealingBottleMesh.LoadSynchronous();
        for(int I=0;I<3;++I){const FVector P((I-1)*52.f,78,58);const FVector Offset=Mesh ? Game->Balance->HealingBottleOffset*1.5f : FVector::ZeroVector;const FVector Scale=Mesh ? Game->Balance->HealingBottleScale*1.5f : FVector(.34f,.34f,.54f);
            auto* V=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),P+Offset,Scale,FLinearColor(.23f,.78f,.56f));
            if(Mesh){V->SetStaticMesh(Mesh);for(int Slot=0;Slot<Mesh->GetStaticMaterials().Num();++Slot)V->SetMaterial(Slot,Mesh->GetMaterial(Slot));}
            V->SetCastShadow(false);V->SetCanEverAffectNavigation(false);V->ComponentTags.Add(FName(*FString::Printf(TEXT("HealingVial%d"),I)));TierParts.Add(V);HealingVials.Add(V);
        }
        RefreshHealingChargeVisuals();
    }
    if(LotusRack)RefreshHealingChargeVisuals();
    for(UStaticMeshComponent* C:TierParts)if(C && C->ComponentHasTag(TEXT("EmperorCrownSmall")))EmperorSmallCrownRest=C->GetRelativeLocation();
    if(Kind==EDefenseKind::Beehive && MovingMesh){UMaterialInterface* Material=nullptr;if(Level>=3 && Branch==2)Material=LoadObject<UMaterialInterface>(nullptr,Level>=5 ? TEXT("/Game/Pigsty/Materials/M_EmperorWax.M_EmperorWax") : Level>=4 ? TEXT("/Game/Pigsty/Materials/M_RoyalWax.M_RoyalWax") : TEXT("/Game/Pigsty/Materials/M_QueenWax.M_QueenWax"));else if(auto* M=Spec().Mesh.LoadSynchronous())Material=M->GetMaterial(0);if(Material)MovingMesh->SetMaterial(0,Material);}
    ApplyEvolutionStyle();

}
FVector APigstyDefense::HealingBottleOrigin(int32 Index) const
{
    Index=FMath::Clamp(Index,0,2);if(HealingVials.IsValidIndex(Index) && HealingVials[Index])return HealingVials[Index]->Bounds.Origin+FVector(0,0,HealingVials[Index]->Bounds.BoxExtent.Z*.55f);
    if(LotusRack){const FVector Lids[]={{-46,-45,65},{0,0,59},{46,-45,65}};return LotusRack->GetComponentTransform().TransformPosition(Lids[Index]);}
    return GetActorLocation()+FVector((Index-1)*52.f,78,72);
}
void APigstyDefense::RefreshHealingChargeVisuals(float Delta)
{
    const int Count=FMath::Clamp(HealingCharges,0,FMath::Min(3,Stats().HealingCapacity));
    if(LotusRack){
        const int Nectar=FMath::Clamp(NectarCharges,0,FMath::Min(3,Stats().NectarCapacity));
        if(Count!=VisibleHealingCharges){
            auto* Empty=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_LotusGlassEmpty.M_LotusGlassEmpty"));
            auto* Full=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_LotusGlassFilled.M_LotusGlassFilled"));
            for(int I=0;I<3;++I){const int Slot=LotusRack->GetMaterialIndex(FName(*FString::Printf(TEXT("Glass%d"),I)));if(Slot>=0 && Empty && Full)LotusRack->SetMaterial(Slot,I<Count ? Full : Empty);}
            VisibleHealingCharges=Count;
        }
        if(Nectar!=VisibleNectarCharges){
            auto* Dormant=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_LotusPetalDormant.M_LotusPetalDormant"));
            auto* Charged=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_LotusPetalCharged.M_LotusPetalCharged"));
            for(int I=0;I<3;++I){const int Slot=LotusRack->GetMaterialIndex(FName(*FString::Printf(TEXT("Lotus%d"),I)));if(Slot>=0 && Dormant && Charged)LotusRack->SetMaterial(Slot,I<Nectar ? Charged : Dormant);}
            VisibleNectarCharges=Nectar;
        }
        return;
    }
    if(HealingVials.IsEmpty())return;
    if(Count!=VisibleHealingCharges){
        auto* Empty=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_HealingBottleEmpty.M_HealingBottleEmpty"));
        for(int I=0;I<HealingVials.Num();++I){auto* V=HealingVials[I].Get();UStaticMesh* M=V->GetStaticMesh();for(int Slot=0;Slot<V->GetNumMaterials();++Slot){if(I<Count && ChargedVialMaterial)V->SetMaterial(Slot,ChargedVialMaterial);else if(I<Count && M)V->SetMaterial(Slot,M->GetMaterial(Slot));else if(Empty)V->SetMaterial(Slot,Empty);}}
        if(VisibleHealingCharges!=INDEX_NONE){HealingVialPulseSlot=Count<VisibleHealingCharges ? Count : Count-1;HealingVialPulseRemaining=.55f;
            if(Game)Game->FX(TEXT("HealMote"),HealingBottleOrigin(HealingVialPulseSlot),FLinearColor(.3f,1,.6f,.9f),.38f,this);}
        VisibleHealingCharges=Count;
    }
    HealingVialPulseRemaining=FMath::Max(0.f,HealingVialPulseRemaining-Delta);
    if(HealingVials.IsValidIndex(HealingVialPulseSlot) && Game){const FVector Scale=Game->Balance->HealingBottleScale*1.5f;const float Pulse=FMath::Sin(HealingVialPulseRemaining/.55f*PI)*.12f;HealingVials[HealingVialPulseSlot]->SetRelativeScale3D(Scale*(1+Pulse));}
}

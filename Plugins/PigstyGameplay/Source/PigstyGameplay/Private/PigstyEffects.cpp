#include "PigstyEffects.h"
#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/PlayerCameraManager.h"

APigstyEffects::APigstyEffects(){PrimaryActorTick.bCanEverTick=true;RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("EffectPool"));}
int32 APigstyEffects::ActiveCount()const {int32 N=0;for(const auto& S:Slots)if(S.Age<S.Life)++N;return N;}
int32 APigstyEffects::QueenEchoCapacity()const {return QueenBodies ? QueenBodies->GetInstanceCount() : 0;}
void APigstyEffects::QueenEcho(const FTransform& Body,const FTransform& Stinger)
{
    if(!FApp::CanEverRender())return;
    constexpr int32 Capacity=18;
    if(!QueenBodies){
        auto* BodyMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/QueenStinger/QueenBodyEcho.QueenBodyEcho"));
        auto* NeedleMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/QueenStinger/QueenStinger.QueenStinger"));
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_QueenEcho.M_QueenEcho"));
        if(!BodyMesh || !NeedleMesh || !Material)return;
        auto Create=[&](UStaticMesh* Mesh){
            auto* C=NewObject<UInstancedStaticMeshComponent>(this);C->SetupAttachment(RootComponent);C->SetMobility(EComponentMobility::Movable);
            C->SetStaticMesh(Mesh);C->SetMaterial(0,Material);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetGenerateOverlapEvents(false);C->SetCanEverAffectNavigation(false);
            C->SetCastShadow(false);C->bAffectDynamicIndirectLighting=false;C->bAffectDistanceFieldLighting=false;C->NumCustomDataFloats=2;C->RegisterComponent();
            for(int I=0;I<Capacity;++I)C->AddInstance(FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.001f)));
            return C;
        };
        QueenBodies=Create(BodyMesh);QueenNeedles=Create(NeedleMesh);
    }
    const int I=EchoCursor;EchoCursor=(EchoCursor+1)%Capacity;const float Birth=GetWorld()->GetTimeSeconds();
    EchoUntil=Birth+.34f;if(!bEchoVisible){QueenBodies->SetVisibility(true);QueenNeedles->SetVisibility(true);bEchoVisible=true;}
    QueenBodies->UpdateInstanceTransform(I,Body,true,false,true);QueenNeedles->UpdateInstanceTransform(I,Stinger,true,false,true);
    for(auto* C:{QueenBodies.Get(),QueenNeedles.Get()}){
        C->SetCustomDataValue(I,0,Birth,false);C->SetCustomDataValue(I,1,C==QueenNeedles ? .95f : .72f,false);
    }
    bEchoDirty=true;
}
void APigstyEffects::Emit(FName Kind,FVector P,FLinearColor Color,float Size,AActor* Follow,FVector End,AActor* EndTarget,float Delay)
{
    if(!FApp::CanEverRender())return;
    if(!Plane){Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));SpriteMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_FX.M_FX"));RingMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_Ring.M_Ring"));BeamMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_Beam.M_Beam"));CrossMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_HealCross.M_HealCross"));ShieldMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/FarmShieldGhost.FarmShieldGhost"));ShieldMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/M_KitGhostShield.M_KitGhostShield"));}
    if(!SpriteMaterial || !RingMaterial)return;
    const bool Fracture=Kind==TEXT("QueenGroundFracture");
    if(Fracture && !FractureMaterial)FractureMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_QueenGroundFracture.M_QueenGroundFracture"));
    if(Fracture && !FractureMaterial)return;
    const bool Sigil=Kind==TEXT("DivineBlessing") || Kind==TEXT("BlessingAura"),Feather=Kind==TEXT("BlessingFlight") || Kind==TEXT("BlessingFeather"),Divine=Sigil || Feather;
    if(Divine && !SigilMaterial)SigilMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_DivineBlessing.M_DivineBlessing"));
    if(Divine && !SigilMaterial)return;
    const bool Shield=Kind==TEXT("GuardShieldThrow") || Kind==TEXT("GuardShieldMirror");
    if(Shield && !ShieldMesh){ShieldMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/FarmShieldGhost.FarmShieldGhost"));ShieldMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/M_KitGhostShield.M_KitGhostShield"));}
    if(Shield && (!ShieldMesh || !ShieldMaterial))return;
    const bool MainHeal=Fracture || Divine || Shield || Kind==TEXT("MudJet") || Kind==TEXT("GuardBlock") || Kind==TEXT("GuardReflect") || Kind==TEXT("FireWarning") || Kind==TEXT("FireMark") || Kind==TEXT("NuclearBlast") || Kind==TEXT("Heal") || Kind==TEXT("HealBeam") || Kind==TEXT("HealBeamCore") || Kind==TEXT("HealPulse");
    const auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController());const auto* Selected=PC ? PC->InspectTarget() : nullptr;
    const uint8 Priority=MainHeal || Kind==TEXT("ShieldBreak") || Kind==TEXT("QueenSting") || Kind==TEXT("QueenDashLink") ? 3 : Kind==TEXT("GroundCrack") || (Follow && Follow==Selected) ? 2 : Kind==TEXT("HealRing") || Kind==TEXT("HealSeal") ? 1 : 0;
    int32 Index=Slots.IndexOfByPredicate([](const FPigstyEffectSlot& S){return S.Age>=S.Life;});
    if(Index==INDEX_NONE){if(Slots.Num()<64){Index=Slots.AddDefaulted();auto* C=NewObject<UStaticMeshComponent>(this);C->SetupAttachment(RootComponent);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCastShadow(false);C->RegisterComponent();Slots[Index].Mesh=C;}
        else {const FVector Center=PC && PC->GetPawn() ? PC->GetPawn()->GetActorLocation() : P;float Best=-1;
            for(int I=0;I<Slots.Num();++I){const auto& Old=Slots[I];if(Old.Priority>Priority || (Old.Priority==3 && Old.Life-Old.Age>.15f))continue;const float Score=(3-Old.Priority)*1.e9f+FVector::DistSquared(Old.Start,Center);if(Score>Best){Best=Score;Index=I;}}
            if(Index==INDEX_NONE)return;
        }}
    auto& S=Slots[Index];S.Kind=Kind;S.Start=P;S.End=End;S.Size=Size;S.Age=-Delay;S.Aspect=1;S.Follow=Follow;S.EndFollow=EndTarget;S.FollowOffset=Follow ? P-Follow->GetActorLocation() : FVector::ZeroVector;S.EndOffset=EndTarget ? End-EndTarget->GetActorLocation() : FVector::ZeroVector;S.Seed=++Serial*2.399963f;S.Priority=Priority;
    S.bRing=Kind==TEXT("RoyalAura") || Kind==TEXT("CastHeal") || Kind==TEXT("Ring") || Kind==TEXT("Aura") || Kind==TEXT("AuraWave") || Kind==TEXT("Mud") || Kind==TEXT("HealRing") || Kind==TEXT("UpgradeRing") || Kind==TEXT("ShieldHalo") || Kind==TEXT("MuzzleHalo");
    S.bLink=Kind==TEXT("GroundCrack") || Kind==TEXT("QueenDashLink") || Kind==TEXT("Link") || Kind==TEXT("HealBeam") || Kind==TEXT("HealBeamCore");S.bCross=Kind==TEXT("Heal") || Kind==TEXT("Regen") || Kind==TEXT("HealMote");S.bMote=Kind==TEXT("HealMote") || Kind==TEXT("UpgradeMote");S.bShield=Shield;S.bSigil=Sigil;S.bFeather=Feather;
    S.bRing|=Kind==TEXT("FireMark");S.bLink|=Kind==TEXT("FireWarning") || Kind==TEXT("MudJet");
    S.bGround=(S.bRing && Kind!=TEXT("ShieldHalo") && Kind!=TEXT("MuzzleHalo")) || Kind==TEXT("HealSeal") || Kind==TEXT("Vortex");
    S.Life=Kind==TEXT("GroundCrack") ? 1.6f : Kind==TEXT("NuclearBlast") ? .22f : Kind==TEXT("NuclearCloud") ? 2.4f : Kind==TEXT("NuclearStem") ? 1.8f : Kind==TEXT("QueenBlink") ? .14f : Kind==TEXT("QueenDashLink") ? .22f : Kind==TEXT("RoyalHaze") ? 1.7f : Kind==TEXT("RoyalAura") ? 2.2f : Kind==TEXT("Vortex") ? 3.f : Kind==TEXT("HealPulse") ? .65f : Kind==TEXT("Flash") ? .16f : Kind==TEXT("BottleTrail") ? .35f : Kind==TEXT("QueenTrail") ? .26f : Kind==TEXT("Trail") ? .3f : Kind==TEXT("EliteTrail") ? .4f : S.bLink ? Kind==TEXT("Link") ? .3f : .95f : Kind==TEXT("HealSeal") ? 1.5f : S.bMote ? 1.3f : S.bCross ? 1.15f : S.bRing ? 1.1f : Kind==TEXT("HealGlow") ? 1.1f : .7f;
    S.Opacity=(Kind==TEXT("NuclearBlast") ? .55f : Kind==TEXT("NuclearCloud") ? .48f : Kind==TEXT("NuclearStem") ? .4f : Kind==TEXT("QueenDashLink") ? .52f : Kind==TEXT("QueenTrail") ? .5f : Kind==TEXT("RoyalHaze") ? .55f : Kind==TEXT("RoyalAura") ? .52f : Kind==TEXT("Vortex") ? .42f : S.bCross ? .38f : Kind==TEXT("HealPulse") ? .48f : S.bLink ? Kind==TEXT("HealBeamCore") ? .3f : Kind==TEXT("HealBeam") ? .22f : .58f : Kind==TEXT("HealGlow") || Kind==TEXT("HealSeal") ? .18f : S.bRing ? Kind==TEXT("CastHeal") || Kind==TEXT("HealRing") ? .35f : Kind==TEXT("Aura") ? .64f : .8f : .92f)*Color.A;
    if(Kind==TEXT("FireWarning") || Kind==TEXT("FireMark")){S.Life=1;S.Opacity=.65f*Color.A;}
    if(Kind==TEXT("FireBurn")){S.Life=.6f;S.Opacity=.55f*Color.A;}
    if(Kind==TEXT("MudJet")){S.Life=.6f;S.Opacity=.55f;}
    if(Kind==TEXT("NectarPetal")){S.Life=.55f;S.Opacity=.4f;}
    if(Shield){S.Life=.68f;S.Opacity=.68f;}
    if(Divine){S.Life=Feather ? .65f : Kind==TEXT("DivineBlessing") ? 2.4f : 1.5f;S.Opacity=Feather ? .72f : .55f;S.bGround=Sigil;S.Aspect=Feather ? .28f/.36f : 1;}
    if(Fracture){S.Life=1.8f;S.Opacity=.94f;S.bGround=true;}
    S.Mesh->SetStaticMesh(Shield ? ShieldMesh : S.bLink ? Cylinder : Plane);S.Mesh->SetVisibility(Delay<=0);
    auto& Cached=Fracture ? S.FractureMID : Divine ? S.SigilMID : Shield ? S.ShieldMID : S.bLink ? S.BeamMID : S.bCross ? S.CrossMID : S.bRing ? S.RingMID : S.SpriteMID;
    auto* Base=Fracture ? FractureMaterial.Get() : Divine ? SigilMaterial.Get() : Shield ? ShieldMaterial.Get() : S.bLink && BeamMaterial ? BeamMaterial.Get() : S.bCross && CrossMaterial ? CrossMaterial.Get() : S.bRing ? RingMaterial.Get() : SpriteMaterial.Get();
    if(!Cached)Cached=UMaterialInstanceDynamic::Create(Base,this);S.Material=Cached;S.Mesh->SetMaterial(0,S.Material);
    S.Material->SetVectorParameterValue(TEXT("Tint"),Color);S.Material->SetScalarParameterValue(TEXT("Opacity"),S.Opacity);S.Material->SetScalarParameterValue(TEXT("Glow"),S.bCross || Kind==TEXT("HealBeam") || Kind==TEXT("HealBeamCore") || Kind==TEXT("HealPulse") ? 1.2f : S.bLink ? 2.2f : Kind==TEXT("Flash") ? 3.f : 1.5f);S.Material->SetScalarParameterValue(TEXT("FadeDistance"),S.bGround ? 4 : 12);S.Material->SetScalarParameterValue(TEXT("Width"),Kind==TEXT("Aura") ? .022f : .04f);
    if(Kind==TEXT("GroundCrack")){S.Material->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.14f,.008f,.23f,1));S.Material->SetScalarParameterValue(TEXT("Glow"),1.25f);}
    if(Fracture)S.Material->SetScalarParameterValue(TEXT("Glow"),3.2f);
    const FName Texture=Kind==TEXT("FireBurn") ? TEXT("SoftPuff") : Kind==TEXT("Vortex") ? TEXT("VortexSwirl") : Kind==TEXT("HealSeal") || Kind==TEXT("CastHeal") ? TEXT("HealingSigil") : Kind==TEXT("Leaf") || Kind==TEXT("NectarPetal") || Kind==TEXT("UpgradeMote") ? TEXT("LeafPetal") : Kind==TEXT("Honey") ? TEXT("HoneyHex") : Kind==TEXT("NuclearCloud") || Kind==TEXT("NuclearStem") || Kind==TEXT("QueenTrail") || Kind==TEXT("RoyalHaze") || Kind==TEXT("BottleTrail") || Kind==TEXT("Puff") || Kind==TEXT("Trail") || Kind==TEXT("EliteTrail") || Kind==TEXT("HealGlow") || Kind==TEXT("HealPulse") ? TEXT("SoftPuff") : TEXT("ImpactBurst");
    if(Divine){S.Material->SetVectorParameterValue(TEXT("UVScale"),Feather ? FLinearColor(.28f,.36f,0,0) : FLinearColor(1,1,0,0));S.Material->SetVectorParameterValue(TEXT("UVOffset"),Feather ? FLinearColor(.36f,0,0,0) : FLinearColor(0,0,0,0));S.Material->SetScalarParameterValue(TEXT("Spin"),Feather ? 0 : 1);S.Material->SetScalarParameterValue(TEXT("Glow"),.8f);}
    if(!Fracture && !Divine && !Shield && !S.bRing && !S.bLink && !S.bCross){if(!Textures.Contains(Texture))Textures.Add(Texture,LoadObject<UTexture>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/FX/%s.%s"),*Texture.ToString(),*Texture.ToString())));if(Textures[Texture])S.Material->SetTextureParameterValue(TEXT("Mask"),Textures[Texture]);
        // Authored PNG ratios, independent of UE's runtime texture resizing.
        S.Aspect=Texture==TEXT("SoftPuff") || Texture==TEXT("LeafPetal") || Texture==TEXT("HoneyHex") ? 1024.f/1536 : Texture==TEXT("HealingSigil") ? 1246.f/1263 : 1;
    }
    S.Mesh->SetWorldLocation(P);S.Mesh->SetWorldScale3D(FVector(.01f));
}
void APigstyEffects::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return;UpdateCluster(Delta);
    // Upload the small fixed buffer once per component per frame, even when several queens dash together.
    if(bEchoDirty){QueenBodies->MarkRenderStateDirty();QueenNeedles->MarkRenderStateDirty();bEchoDirty=false;}
    if(bEchoVisible && GetWorld()->GetTimeSeconds()>=EchoUntil){QueenBodies->SetVisibility(false);QueenNeedles->SetVisibility(false);bEchoVisible=false;}
    const auto* PC=GetWorld()->GetFirstPlayerController();const FVector Eye=PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector(0,0,2500);
    for(auto& S:Slots)if(S.Age<S.Life){S.Age+=S.bShield ? FMath::Min(Delta,.05f) : Delta;if(S.Age<0){S.Mesh->SetVisibility(false);continue;}const float T=FMath::Clamp(S.Age/S.Life,0.f,1.f);S.Mesh->SetVisibility(T<1);if(T>=1)continue;
        if((S.bLink || S.Kind==TEXT("HealPulse")) && (S.EndFollow.IsStale() || S.Follow.IsStale())){S.Age=S.Life;S.Mesh->SetVisibility(false);continue;}
        FVector P=S.Follow.IsValid() ? S.Follow->GetActorLocation()+S.FollowOffset : S.Start;
        if(S.bShield){
            const FVector Goal=S.EndFollow.IsValid() ? S.EndFollow->GetActorLocation()+S.EndOffset : S.End;
            const float Fly=FMath::Clamp(S.Age/.21f,0.f,1.f),After=FMath::Max(0.f,S.Age-.21f);
            P=FMath::Lerp(S.Start,Goal,Fly)+FVector(0,0,FMath::Sin(Fly*PI)*95);
            const float Spin=Fly*(S.Kind==TEXT("GuardShieldMirror") ? 2*PI : PI*.65f);
            const float Flip=S.Kind==TEXT("GuardShieldMirror") ? FMath::Clamp(After/.18f,0.f,1.f)*PI : FMath::Sin(After*22)*.2f;
            const FQuat Face=FRotationMatrix::MakeFromZ(Eye-P).ToQuat();
            S.Mesh->SetWorldLocation(P);S.Mesh->SetWorldRotation(Face*FQuat(FVector::UpVector,Spin)*FQuat(FVector::RightVector,Flip));
            S.Mesh->SetWorldScale3D(FVector(S.Size*(.55f+.45f*Fly+FMath::Max(0.f,After-.12f)*.8f)));
            const float Fade=After<.12f ? 1 : FMath::Clamp(1-(After-.12f)/.35f,0.f,1.f);
            S.Material->SetScalarParameterValue(TEXT("Opacity"),S.Opacity*Fade*(.72f+.28f*FMath::Sin(Fly*PI*.5f)));continue;
        }
        else if(S.bLink){const FVector End=S.EndFollow.IsValid() ? S.EndFollow->GetActorLocation()+S.EndOffset : S.End;S.Mesh->SetWorldLocation((P+End)*.5f);S.Mesh->SetWorldRotation(FRotationMatrix::MakeFromZ(End-P).Rotator());const float R=(S.Kind==TEXT("GroundCrack") ? .027f : S.Kind==TEXT("QueenDashLink") ? .032f : S.Kind==TEXT("HealBeamCore") ? .022f : S.Kind==TEXT("HealBeam") ? .055f : .075f)*S.Size;S.Mesh->SetWorldScale3D(FVector(R,R,FVector::Distance(P,End)/100));}
        else {float Scale=S.Kind==TEXT("QueenGroundFracture") ? S.Size : S.Size*(S.bRing ? .65f+T*.48f : .72f+T*.3f);
            if(S.Kind==TEXT("BlessingFlight")){const FVector End=S.EndFollow.IsValid() ? S.EndFollow->GetActorLocation()+S.EndOffset : S.End;P=FMath::Lerp(P,End,T)+FVector(0,0,FMath::Sin(T*PI)*55);Scale=S.Size*(.85f+FMath::Sin(T*PI)*.15f);}
            else if(S.Kind==TEXT("BlessingFeather")){P.Z+=T*70;P+=FVector(FMath::Sin(S.Seed+T*3)*18,0,0);}
            else if(S.Kind==TEXT("HealPulse")){const FVector End=S.EndFollow.IsValid() ? S.EndFollow->GetActorLocation()+S.EndOffset : S.End;P=FMath::Lerp(P,End,T)+FVector(0,0,FMath::Sin(T*PI)*5);Scale=S.Size*(1+FMath::Sin(T*PI)*.2f);}
            else if(S.Kind==TEXT("NuclearCloud") || S.Kind==TEXT("NuclearStem")){P.Z+=T*75;Scale=S.Size*(.75f+T*.7f);}
            else if(S.bMote){const float A=S.Seed+T*3;P+=FVector(FMath::Cos(A)*24,FMath::Sin(A)*24,T*70);Scale=S.Size*(.9f+FMath::Sin(T*PI)*.25f);}
            else if(S.bCross){P.Z+=T*14;P+=(Eye-P).GetSafeNormal()*10;Scale=S.Size*(.85f+FMath::Sin(T*PI)*.18f);}
            else if(S.Kind==TEXT("NectarPetal")){if(S.Follow.IsValid())P=FMath::Lerp(S.Start,S.Follow->GetActorLocation()+FVector(0,0,65),T);Scale=S.Size*(1-T*.5f);}
            else if(S.Kind==TEXT("Leaf"))P.Z+=T*55;
            S.Mesh->SetWorldRotation(S.bGround ? FRotator(0,S.Kind==TEXT("Vortex") ? S.Age*150 : 0,0) : FRotationMatrix::MakeFromZ(Eye-P).Rotator());S.Mesh->SetWorldScale3D(S.bFeather ? FVector(Scale*S.Aspect,Scale,1) : FVector(Scale,Scale*S.Aspect,1));S.Mesh->SetWorldLocation(P);
        }
        const float Fade=S.Kind==TEXT("HealPulse") ? FMath::Sin(T*PI) : S.bCross ? FMath::Pow(1-T,.6f) : FMath::Pow(1-T,.8f);S.Material->SetScalarParameterValue(TEXT("Opacity"),S.Opacity*Fade);
    }
}
void APigstyGameMode::FX(FName Kind,FVector P,FLinearColor Color,float Size,AActor* Follow,FVector End,AActor* EndFollow)
{
    if(!FApp::CanEverRender())return;if(!Effects)Effects=GetWorld()->SpawnActor<APigstyEffects>();if(!Effects)return;
    if(Kind==TEXT("CastHeal") && Follow){P=Follow->GetActorLocation()+FVector(0,0,9);Size=.95f;}
    auto Emit=[&](FName K,FVector At,FLinearColor C,float Scale,AActor* Anchor=nullptr,float Delay=0){Effects->Emit(K,At,C,Scale,Anchor,End,EndFollow,Delay);};
    if(Kind==TEXT("EmergencyNectar")){for(int I=0;I<4;++I){const float A=I*PI*.5f;Emit(TEXT("NectarPetal"),P+FVector(FMath::Cos(A)*110,FMath::Sin(A)*110,60),FLinearColor(1,.75f,.2f,.65f),.4f,Follow,I*.035f);}return;}
    // Priest state effects stay at the feet; persistent readable marks are native vectors above the head.
    if(Kind==TEXT("HolySeal") || Kind==TEXT("HolyBreak") || Kind==TEXT("WeakBreak") || Kind==TEXT("ReviveBeacon")){
        const FVector Ground=Follow ? Follow->GetActorLocation()+FVector(0,0,9) : FVector(P.X,P.Y,9);
        Emit(TEXT("HealRing"),Ground,Color,Size,Follow);
        if(Kind==TEXT("WeakBreak") || Kind==TEXT("HolyBreak"))for(int I=0;I<3;++I){const float Angle=I*2*PI/3;Emit(TEXT("UpgradeMote"),Ground+FVector(FMath::Cos(Angle)*90,FMath::Sin(Angle)*90,10),Color,.13f,Follow,I*.06f);}
        return;
    }
    if(Kind==TEXT("MudFoot") || Kind==TEXT("HiveSplash") || Kind==TEXT("Cleanse") || Kind==TEXT("DouseComplete") || Kind==TEXT("TauntPulse")){
        Emit(TEXT("HealRing"),P,Color,Size,Follow);
        if(Kind==TEXT("MudFoot") || Kind==TEXT("DouseComplete"))for(int I=0;I<2;++I)Emit(TEXT("UpgradeMote"),P+FVector(I ? 45 : -45,0,8),Color,.13f,Follow,I*.08f);
        return;
    }
    if(Kind==TEXT("GuardBlock") || Kind==TEXT("GuardReflect")){Emit(TEXT("ShieldHalo"),P,Color,.9f,Follow);Emit(TEXT("Flash"),P,Color,.2f);return;}
    if(Kind==TEXT("PortalCast") || Kind==TEXT("PortalSpark") || Kind==TEXT("PortalArrival")){
        Emit(TEXT("HealRing"),P,Color,Kind==TEXT("PortalCast") ? 1.6f : 1.05f,Follow);
        for(int I=0;I<(Kind==TEXT("PortalSpark") ? 2 : 5);++I){const float A=I*2*PI/5;Emit(TEXT("UpgradeMote"),P+FVector(FMath::Cos(A)*65,FMath::Sin(A)*65,15),Color,.14f,Follow,I*.04f);}return;
    }
    if(Kind==TEXT("EmperorPulse")){
        FVector Lower=P+FVector(0,0,140),Upper=P+FVector(0,0,210);
        if(Follow){TArray<UStaticMeshComponent*> Parts;Follow->GetComponents(Parts);for(auto* C:Parts){if(C->ComponentHasTag(TEXT("EmperorCrownLarge")))Lower=C->Bounds.Origin;if(C->ComponentHasTag(TEXT("EmperorCrownSmall")))Upper=C->Bounds.Origin;}}
        for(int I=0;I<3;++I){const float A=GetWorld()->GetTimeSeconds()*.5f+I*2*PI/3;Effects->Emit(TEXT("QueenDashLink"),Lower+FVector(FMath::Cos(A)*22,FMath::Sin(A)*22,0),Color,.45f,Follow,Upper+FVector(FMath::Cos(A+.7f)*12,FMath::Sin(A+.7f)*12,0),Follow,I*.05f);}return;
    }
    if(Kind==TEXT("QueenGroundCrack")){Emit(TEXT("QueenGroundFracture"),P,FLinearColor::White,6.8f*PigstyRules::QueenFinisherRadius/300.f);return;}
    if(Kind==TEXT("VenomMarked")){
        Emit(TEXT("Honey"),P,Color,.65f,Follow);Emit(TEXT("HealRing"),FVector(P.X,P.Y,12),Color,.7f,Follow);return;
    }
    if(Kind==TEXT("QueenFinish") || Kind==TEXT("QueenCritical")){
        Effects->Emit(TEXT("QueenDashLink"),P+FVector(0,0,260),Color,2.1f,nullptr,P,nullptr,0);
        Emit(TEXT("Ring"),FVector(P.X,P.Y,12),FLinearColor(.45f,.12f,.8f,.7f),Kind==TEXT("QueenCritical") ? 2 : 1.2f);
        Emit(TEXT("Flash"),P,FLinearColor(.85f,.65f,1,.7f),Kind==TEXT("QueenCritical") ? 1.3f : .7f);
        for(int I=0;I<4;++I){const float A=I*PI/2;Emit(TEXT("UpgradeMote"),P+FVector(FMath::Cos(A)*45,FMath::Sin(A)*45,0),Color,.19f,nullptr,I*.035f);}return;
    }
    if(Kind==TEXT("DivineBlessing") || Kind==TEXT("BlessingAura")){
        Emit(Kind,P,FLinearColor(1,.48f,.75f,.6f),Size,Follow);
        if(Kind==TEXT("DivineBlessing"))for(int I=0;I<12;++I){const float A=I*2*PI/12;Emit(TEXT("BlessingFeather"),P+FVector(FMath::Cos(A)*95,FMath::Sin(A)*95,30),FLinearColor(1,.5f,.78f,.7f),.6f,Follow,I*.025f);}return;
    }
    if(Kind==TEXT("BlessedRescue")){
        Emit(TEXT("BlessingFlight"),P,FLinearColor(1,.48f,.75f,.7f),.7f,Follow);
        Emit(TEXT("HealRing"),FVector(End.X,End.Y,12),Color,1.3f,EndFollow);
        for(int I=0;I<2;++I)Emit(TEXT("BlessingFeather"),End+FVector(I ? 28 : -28,0,0),FLinearColor(1,.48f,.75f,.7f),.55f,EndFollow,.1f+I*.06f);return;
    }
    if(Kind==TEXT("GuardShieldThrow") || Kind==TEXT("GuardShieldMirror")){
        Emit(Kind,P,Color,Size,Follow);
        Emit(TEXT("ShieldHalo"),End,Color,.65f,EndFollow,.21f);
        for(int I=0;I<3;++I)Emit(TEXT("UpgradeMote"),End+FVector((I-1)*28,0,I*9),Color,.12f,EndFollow,.33f+I*.035f);
        return;
    }
    Emit(Kind,P,Color,Size,Follow);
    if(Kind==TEXT("MudJet")){for(int I=0;I<3;++I)Emit(TEXT("HealPulse"),P,FLinearColor(.2f,.85f,.95f,.65f),.16f,Follow,I*.12f);return;}
    if(Kind==TEXT("Heal")){
        const float Boost=FMath::Clamp(Size/.42f,.75f,1.6f);
        const bool Strong=Boost>1.1f;
        const FVector Ground=Follow ? Follow->GetActorLocation()+FVector(0,0,8) : P-FVector(0,0,80);
        Emit(TEXT("HealRing"),Ground,Strong ? FLinearColor(.035f,.7f,.16f,.95f) : FLinearColor(.25f,.9f,.5f,.6f),1.1f*Boost,Follow);Emit(TEXT("HealRing"),Ground+FVector(0,0,2),Strong ? FLinearColor(.04f,.8f,.2f,.8f) : FLinearColor(.3f,1,.6f,.45f),1.35f*Boost,Follow,.18f);
        Emit(TEXT("HealMote"),P-FVector(0,0,12),FLinearColor(.35f,.9f,.5f),.18f*Boost,Follow,.16f);
    }
    else if(Kind==TEXT("Regen")){Emit(TEXT("HealMote"),P-FVector(0,0,8),FLinearColor(.3f,.85f,.5f),.14f,Follow,.18f);}
    else if(Kind==TEXT("HealBeam")){const bool Strong=Size>1.1f;Emit(TEXT("HealBeamCore"),P,Strong ? FLinearColor(.05f,.75f,.18f,1.25f) : FLinearColor(.4f,.95f,.6f,.8f),Size,Follow);for(int I=0;I<3;++I)Emit(TEXT("HealPulse"),P,Strong ? FLinearColor(.035f,.8f,.16f,1.3f) : FLinearColor(.3f,1,.5f),.25f,Follow,I*.14f);}

    else if(Kind==TEXT("QueenSting")){Emit(TEXT("Honey"),P-FVector(0,0,25),FLinearColor(.85f,.42f,.95f,.7f),Size*.75f,Follow);Emit(TEXT("Flash"),P,FLinearColor(.82f,.55f,1,.7f),Size*.55f,Follow);}
    else if(Kind==TEXT("FireImpact")){Emit(TEXT("Puff"),P+FVector(0,0,15),FLinearColor(1,.32f,.04f,.55f),Size*.8f);Emit(TEXT("Ring"),FVector(P.X,P.Y,12),Color,Size);}
    else if(Kind==TEXT("Vortex")){Emit(TEXT("Vortex"),P+FVector(0,0,2),FLinearColor(.35f,.85f,.80f,.45f),Size*.65f,Follow,.25f);}
    else if(Kind==TEXT("Aura")){Emit(TEXT("AuraWave"),P+FVector(0,0,2),FLinearColor(Color.R,Color.G,Color.B,Color.A*.7f),Size*.74f,Follow,.22f);}
    else if(Kind==TEXT("ShieldBreak")){Emit(TEXT("ShieldHalo"),P,FLinearColor(.35f,.8f,1),Size*1.4f,Follow);Emit(TEXT("Flash"),P,FLinearColor(.8f,.96f,1),Size*.5f,Follow);}
    else if(Kind==TEXT("Shield")){Emit(TEXT("ShieldHalo"),P,FLinearColor(.28f,.7f,1),FMath::Max(1.2f,Size*1.5f),Follow);}
    else if(Kind==TEXT("EliteMuzzle")){Emit(TEXT("Flash"),P,FLinearColor(1,.96f,.7f),Size*.55f,Follow);Emit(TEXT("MuzzleHalo"),P,Color,Size*1.3f,Follow);}
    else if(Kind==TEXT("HeavyImpact") || Kind==TEXT("ScatterImpact")){
        Emit(TEXT("Flash"),P,FLinearColor(1,.94f,.65f),Size*.55f);Emit(TEXT("Puff"),P+FVector(0,0,20),FLinearColor(.8f,.55f,.23f,.8f),Size*1.5f,nullptr,.07f);Emit(TEXT("Ring"),FVector(P.X,P.Y,12),Color,Size*2,nullptr,.12f);
    }
    else if(Kind==TEXT("Upgrade")){const FVector Ground=Follow ? Follow->GetActorLocation()+FVector(0,0,10) : P;Emit(TEXT("UpgradeRing"),Ground,Color,Size,Follow);for(int I=0;I<3;++I)Emit(TEXT("UpgradeMote"),P,FLinearColor(1,.9f,.35f),.45f,Follow,I*.12f);}
}
void APigstyGameMode::HealingFX(AActor* Target,float Amount,bool Regeneration,AActor* Caster,float Strength)
{
    if(!Target || Amount<=0)return;float Height=100;TArray<UMeshComponent*> Meshes;Target->GetComponents(Meshes);for(auto* Mesh:Meshes)if(Mesh->IsVisible())Height=FMath::Max(Height,float(Mesh->Bounds.GetBox().Max.Z-Target->GetActorLocation().Z));
    const auto* PC=GetWorld()->GetFirstPlayerController();const FVector Right=PC && PC->PlayerCameraManager ? FRotationMatrix(PC->PlayerCameraManager->GetCameraRotation()).GetUnitAxis(EAxis::Y) : FVector(1,0,0);
    const FVector Center=Target->GetActorLocation()+FVector(0,0,FMath::Clamp(Height*.6f,65.f,115.f));const FVector Marker=Center+Right*(Cast<APigstyDefense>(Target) ? 85 : 65);
    Strength=FMath::Clamp(Strength,.75f,1.6f);
    FX(Regeneration ? TEXT("Regen") : TEXT("Heal"),Marker,Strength>1.1f ? FLinearColor(.035f,.72f,.18f,1.35f) : FLinearColor(.25f,.9f,.5f),(Regeneration ? .27f : .42f)*Strength,Target);
    if(Caster)FX(TEXT("HealBeam"),Caster->GetActorLocation()+FVector(0,0,90),Strength>1.1f ? FLinearColor(.025f,.7f,.14f,1.4f) : FLinearColor(.18f,.85f,.45f),Strength,Caster,Center,Target);
}

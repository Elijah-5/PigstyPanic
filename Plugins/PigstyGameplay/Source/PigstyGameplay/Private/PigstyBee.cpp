#include "PigstyWorld.h"
#include "PigstyBalanceAudit.h"
#include "PigstyEffects.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace {
constexpr float DashTime=.12f,StrikeTime=.14f,ReturnTime=.20f;
constexpr float StingerLength=38;
const FLinearColor Violet(.58f,.12f,1,.70f),EmpoweredViolet(.66f,.18f,1,.9f);
}

APigstyBee::APigstyBee(){PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("BeeRoot")));}

void APigstyBee::Configure(APigstyGameMode* Mode,APigstyDefense* Hive,APigstyInvader* Target)
{
    CombatContext=PigstyTelemetry::Context(Hive,EPigstyHitStyle::Poison);
    Game=Mode;Home=Hive;Victim=Target;Start=Hive->GetActorLocation()+FVector(0,0,150);SetActorLocation(Start);SetLifeSpan(2.2f);
    const auto Values=Hive->Stats();ChainDPS=Values.StingDPS*Hive->DamageFactor();ChainCut=Values.HealCut;ChainVulnerable=Values.Vulnerability;ChainDuration=Values.EffectDuration;
    if(!FApp::CanEverRender())return;
    const auto* B=Game->Balance.Get();
    auto Piece=[&](USceneComponent* Parent,UStaticMesh* Mesh,FVector Offset){
        auto* P=PigstyVisual::Part(this,Parent,TEXT("Sphere"),Offset,B->BeeScale,FLinearColor::White,B->BeeRotation);
        P->SetStaticMesh(Mesh);P->SetMaterial(0,Mesh->GetMaterial(0));return P;
    };
    if(auto* Body=B->BeeMesh.LoadSynchronous()){
        BodyVisual=Piece(RootComponent,Body,B->BeeOffset);
        Left=NewObject<USceneComponent>(this);Left->SetupAttachment(RootComponent);Left->SetRelativeLocation(B->BeeLeftPivot);Left->RegisterComponent();
        Right=NewObject<USceneComponent>(this);Right->SetupAttachment(RootComponent);Right->SetRelativeLocation(B->BeeRightPivot);Right->RegisterComponent();
        if(auto* Wing=B->BeeWingLeft.LoadSynchronous())Piece(Left,Wing,B->BeeOffset-B->BeeLeftPivot);
        if(auto* Wing=B->BeeWingRight.LoadSynchronous())Piece(Right,Wing,B->BeeOffset-B->BeeRightPivot);
    }else{
        PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),FVector::ZeroVector,{.35f,.2f,.2f},FLinearColor(1,.7f,.1f));
        Left=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),{0,-15,12},{.2f,.3f,.04f},FLinearColor(.7f,.9f,1));
        Right=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),{0,15,12},{.2f,.3f,.04f},FLinearColor(.7f,.9f,1));
    }
}

void APigstyBee::BuildQueenVisuals()
{
    if(!FApp::CanEverRender())return;
    const auto* B=Game->Balance.Get();
    if(Home.IsValid() && Home->Level>=4){
        if(auto* Crown=B->QueenAccessory.LoadSynchronous()){
            // Lower the original crown over the face. No extra mask or face geometry.
            const FVector Scale=B->QueenAccessoryScale*1.35f;
            const FBox LocalBody=BodyVisual ? BodyVisual->GetStaticMesh()->GetBounds().GetBox().TransformBy(BodyVisual->GetRelativeTransform()) : FBox(FVector(-20,-15,0),FVector(20,15,32));
            const FVector Face(LocalBody.Max.X-3,LocalBody.GetCenter().Y,LocalBody.GetCenter().Z+8);
            const FVector Offset=Face-B->QueenAccessoryRotation.RotateVector(Crown->GetBounds().Origin*Scale);
            auto* C=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),Offset,Scale,FLinearColor::White,B->QueenAccessoryRotation);
            C->SetStaticMesh(Crown);for(int I=0;I<Crown->GetStaticMaterials().Num();++I)C->SetMaterial(I,Crown->GetMaterial(I));
            C->ComponentTags.Add(TEXT("QueenCrown"));
        }
    }else PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),{10,0,30},{.12f,.16f,.14f},FLinearColor(.62f,.18f,.75f));

    // A flat-faceted 32-triangle mesh, with its tip along local +Z, points backwards along the bee's -X.
    const FRotator Rotation(90,0,0);const FVector Base=StingerBase;
    auto* Stinger=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/QueenStinger/QueenStinger.QueenStinger"));
    const float Scale=Stinger ? StingerLength/FMath::Max(.01f,Stinger->GetBounds().BoxExtent.Z*2) : .38f;
    const float Bottom=Stinger ? (Stinger->GetBounds().Origin.Z-Stinger->GetBounds().BoxExtent.Z)*Scale : -19;
    auto* Tail=PigstyVisual::Part(this,RootComponent,TEXT("Cone"),Base-Rotation.RotateVector(FVector(0,0,Bottom)),FVector(Scale),Violet,Rotation);
    StingerVisual=Tail;
    Tail->ComponentTags.Add(TEXT("QueenStinger"));
    if(Stinger){Tail->SetStaticMesh(Stinger);for(int I=0;I<Stinger->GetStaticMaterials().Num();++I)Tail->SetMaterial(I,Stinger->GetMaterial(I));}

    if(bRoyalFlight){
        auto* BodyMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_QueenEmpoweredBee.M_QueenEmpoweredBee"));
        auto* CrownMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_QueenEmpoweredCrown.M_QueenEmpoweredCrown"));
        auto* PlainMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_QueenEmpoweredPlain.M_QueenEmpoweredPlain"));
        TArray<UStaticMeshComponent*> Parts;GetComponents(Parts);
        for(auto* Part:Parts){
            if(Part->ComponentHasTag(TEXT("QueenStinger")))continue;
            UStaticMesh* Mesh=Part->GetStaticMesh();
            const bool BeePart=Mesh==B->BeeMesh.Get() || Mesh==B->BeeWingLeft.Get() || Mesh==B->BeeWingRight.Get();
            auto* Material=Part->ComponentHasTag(TEXT("QueenCrown")) ? CrownMaterial : BeePart ? BodyMaterial : PlainMaterial;
            if(Material)for(int I=0;I<FMath::Max(1,Part->GetNumMaterials());++I)Part->SetMaterial(I,Material);
        }
    }
}

void APigstyBee::ConfigureChain(APigstyGameMode* Mode,APigstyDefense* Hive,const TArray<APigstyInvader*>& Targets,float DPS,float Cut,float Vulnerable,float Duration,bool Royal)
{
    Configure(Mode,Hive,Targets.IsEmpty() ? nullptr : Targets[0]);bChain=true;bRoyalFlight=Royal;
    ChainImpact=Hive->Stats().QueenImpactDamage;ChainFinisherRadius=Hive->Stats().QueenFinisherRadius;
    ChainDPS=DPS;ChainCut=Cut;ChainVulnerable=Vulnerable;ChainDuration=Duration;
    ImpactTicks=2;CombatContext.Style=EPigstyHitStyle::Queen;
    const int Limit=Royal ? 4 : Hive->Level>=4 ? 2 : 1;
    for(auto* E:Targets)if(E && !Chain.Contains(E) && Chain.Num()<Limit)Chain.Add(E);
    const auto* B=Mode->Balance.Get();
    if(auto* Body=B->BeeMesh.LoadSynchronous()){
        const FBox Box=Body->GetBounds().GetBox().TransformBy(FTransform(B->BeeRotation,B->BeeOffset,B->BeeScale));
        StingerBase=FVector(Box.Min.X+2,Box.GetCenter().Y,Box.GetCenter().Z);
    }
    bFinisherPending=Royal && Hive->Level>=5;FinisherVictim=Targets.IsEmpty() ? nullptr : Targets[0];
    SetLifeSpan(5);SetActorScale3D(FVector(Royal ? 2.2f : Hive->Level>=4 ? 1.9f : 1.35f));BuildQueenVisuals();
}

FVector APigstyBee::QueenStrikePosition()
{
    const FVector Aim=Chain[ChainIndex]->GetActorLocation()+FVector(0,0,95);
    const FVector Direction=(Aim-SegmentStart).GetSafeNormal2D();if(!Direction.IsNearlyZero())StrikeDirection=Direction;
    // Keep the body beside the victim, so the large violet needle makes contact without hiding the face.
    const FRotator Facing(0,(-StrikeDirection).Rotation().Yaw,0);
    return Aim-Facing.RotateVector((StingerBase+FVector(-StingerLength,0,0))*GetActorScale3D());
}

void APigstyBee::BeginQueenDash()
{
    while(ChainIndex<Chain.Num() && (!Chain[ChainIndex].IsValid() || !Chain[ChainIndex]->IsAlive()))++ChainIndex;
    if(ChainIndex>=Chain.Num() && bFinisherPending && FinisherVictim.IsValid() && FinisherVictim->IsAlive()){bFinishing=true;bSegmentStarted=true;bFinisherPending=false;FinisherAge=0;SegmentStart=GetActorLocation();return;}
    bReturning=ChainIndex>=Chain.Num();bHolding=false;SegmentAge=0;DashEcho=0;SegmentStart=GetActorLocation();bSegmentStarted=true;
    SegmentGoal=bReturning ? Home.IsValid() ? Home->GetActorLocation()+FVector(0,0,150) : Start : QueenStrikePosition();
    const FLinearColor Color=bRoyalFlight ? EmpoweredViolet : Violet;
    Game->FX(TEXT("QueenDashLink"),SegmentStart,Color,bRoyalFlight ? 1.35f : 1,nullptr,SegmentGoal);
    Game->FX(TEXT("QueenBlink"),SegmentStart,Color,.6f);
    if(!bReturning)Game->PlaySound(TEXT("queen_dash"),.12f);
}

void APigstyBee::AdvanceQueen(float Delta)
{
    float Leftover=Delta;
    for(int Step=0;Step<16 && Leftover>.00001f && !IsActorBeingDestroyed();++Step){
        if(!bSegmentStarted)BeginQueenDash();
        if(bFinishing){AdvanceFinisher(Leftover);return;}
        if(!bReturning && !bHolding && (!Chain[ChainIndex].IsValid() || !Chain[ChainIndex]->IsAlive())){++ChainIndex;bSegmentStarted=false;continue;}
        const float Duration=bReturning ? ReturnTime : bHolding ? StrikeTime : DashTime;
        const float Used=FMath::Min(Leftover,FMath::Max(0.f,Duration-SegmentAge));SegmentAge+=Used;Leftover-=Used;
        const float T=FMath::Clamp(SegmentAge/Duration,0.f,1.f);
        if(bReturning){
            if(Home.IsValid())SegmentGoal=Home->GetActorLocation()+FVector(0,0,150);
            SetActorLocation(FMath::Lerp(SegmentStart,SegmentGoal,FMath::SmoothStep(0.f,1.f,T)));
            const FVector Face=SegmentGoal-SegmentStart;if(!Face.IsNearlyZero())SetActorRotation(FRotator(0,Face.Rotation().Yaw,0));
        }else{
            if(Chain[ChainIndex].IsValid() && Chain[ChainIndex]->IsAlive())SegmentGoal=QueenStrikePosition();
            SetActorRotation(FRotator(0,(-StrikeDirection).Rotation().Yaw,0));
            SetActorLocation(bHolding ? SegmentGoal-StrikeDirection*(FMath::Sin(T*PI)*8) : FMath::Lerp(SegmentStart,SegmentGoal,FMath::SmoothStep(0.f,1.f,T)));
        }
        if(!bHolding && BodyVisual && StingerVisual && Game->Effects){
            // Three past poses per dash, including frame skips. Shared GPU fade needs no per-echo tick or MID.
            constexpr float Marks[]={.20f,.50f,.80f};
            while(DashEcho<3 && T>=Marks[DashEcho]){
                const float M=FMath::SmoothStep(0.f,1.f,Marks[DashEcho++]);
                const FTransform Pose(GetActorQuat(),FMath::Lerp(SegmentStart,SegmentGoal,M),GetActorScale3D());
                Game->Effects->QueenEcho(BodyVisual->GetRelativeTransform()*Pose,StingerVisual->GetRelativeTransform()*Pose);
            }
        }
        // Do not discard the remaining frame time when a segment lands one ULP short.
        if(SegmentAge<Duration-.00001f)break;
        if(bReturning){Destroy();return;}
        if(bHolding){++ChainIndex;bSegmentStarted=false;continue;}
        auto* E=Chain[ChainIndex].Get();
        if(E && E->IsAlive()){
            // Instant ticks and the independent enchanted bonus share one damage
            // entry; the refreshed ongoing venom remains a single status.
            const float Base=ChainImpact;
            const float Bonus=(bRoyalFlight ? PigstyRules::RoyalImpactDamage(ChainDPS,HitsLanded) : 0)+Base*(HitsLanded>0 ? .5f : 1.f);
            const bool Secondary=HitsLanded>0;
            E->ApplyBeeHit(ChainDPS,ChainCut,ChainDuration*(Secondary ? .5f : 1.f),ChainVulnerable,Secondary ? ImpactTicks/2 : ImpactTicks,Bonus,CombatContext);
            ++HitsLanded;
            Game->PlaySound(TEXT("queen_sting"),bRoyalFlight ? .24f : .18f);
            Game->FX(TEXT("QueenSting"),E->GetActorLocation()+FVector(0,0,95),bRoyalFlight ? EmpoweredViolet : Violet,bRoyalFlight ? 1.15f : .85f);
        }
        bHolding=true;SegmentAge=0;
    }
}

void APigstyBee::ConfigureSupport(APigstyGameMode* Mode,APigstyDefense* Hive,APigstyDefense* Target,float Heal,bool Rage)
{
    Configure(Mode,Hive,nullptr);SupportTarget=Target;SupportHeal=Heal;bSupport=true;bRage=Rage;SetActorScale3D(FVector(.85f));
    if(FApp::CanEverRender())for(int Y:{-1,1}){
        PigstyVisual::Part(this,RootComponent,TEXT("Cylinder"),{8,Y*10.f,32},{.03f,.03f,.22f},FLinearColor(.15f,.09f,.03f),FRotator(Y*20.f,0,0));
        PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),{8,Y*14.f,43},{.08f,.08f,.08f},FLinearColor(1,.7f,.15f));
    }
}

void APigstyBee::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused() || IsActorBeingDestroyed() || Delta<=0)return;
    if(!Game || Game->State()->Phase!=EPigstyPhase::WaveActive){Destroy();return;}Age+=Delta;
    if(Left)Left->SetRelativeRotation(FRotator(0,0,FMath::Sin(Age*50)*30));
    if(Right)Right->SetRelativeRotation(FRotator(0,0,-FMath::Sin(Age*50)*30));
    if(bChain){AdvanceQueen(Delta);return;}
    const FVector Goal=bSupport && SupportTarget.IsValid() ? SupportTarget->GetActorLocation()+FVector(0,0,100) : Victim.IsValid() ? Victim->GetActorLocation()+FVector(0,0,110) : Start;
    if(bSupport && Age>=.8f && !bDelivered){
        bDelivered=true;if(auto* Target=SupportTarget.Get())if(Target->Health->IsAlive()){
            if(bRage){Target->ApplyRage(6,Home.IsValid() && Home->Level>=5 ? 1.2f : .8f,CombatContext.Source);Game->FX(TEXT("Link"),Start,FLinearColor(1,.5f,.2f,.6f),1,nullptr,Goal);}
            else Game->ApplyHiveHealing(Target,SupportHeal,Home.Get());
        }
    }
    if(!bSupport && Age>=.8f && !bDelivered){
        bDelivered=true;if(auto* Target=Victim.Get())if(Target->IsAlive()){
            Target->ApplyBeeHit(ChainDPS,ChainCut,ChainDuration,ChainVulnerable,1,0,CombatContext);
            Game->FX(TEXT("Honey"),Target->GetActorLocation()+FVector(0,0,105),FLinearColor(1,.73f,.15f,.7f),.7f,Target);
        }
    }
    const FVector Finish=Home.IsValid() ? Home->GetActorLocation()+FVector(0,0,150) : Start;
    const FVector Old=GetActorLocation();const FVector Position=Age<.8f ? FMath::Lerp(Start,Goal,Age/.8f) : FMath::Lerp(Goal,Finish,FMath::Clamp((Age-.8f)/1.f,0.f,1.f));
    SetActorLocation(Position+FVector(0,0,FMath::Sin(Age*18)*7));if(!(Position-Old).IsNearlyZero())SetActorRotation(FRotator(0,(Position-Old).Rotation().Yaw,0));
}

void APigstyBee::AdvanceFinisher(float Delta)
{
    auto* Target=FinisherVictim.Get();
    if(!Target || !Target->IsAlive()){bFinishing=false;ChainIndex=Chain.Num();bSegmentStarted=false;return;}
    const float Before=FinisherAge;FinisherAge+=Delta;
    const FVector Aim=Target->GetActorLocation()+FVector(0,0,95);
    // Orient the existing tail along -Z; its visible tip lands on the target.
    const FRotator Rotation(90,0,0);
    const FVector Contact=Aim-Rotation.RotateVector((StingerBase+FVector(-StingerLength,0,0))*GetActorScale3D());
    const FVector Above=Contact+FVector(0,0,260);
    SetActorRotation(Rotation);
    if(FinisherAge<.25f)SetActorLocation(FMath::Lerp(SegmentStart,Above,FMath::SmoothStep(0.f,1.f,FinisherAge/.25f)));
    else SetActorLocation(FMath::Lerp(Above,Contact,FMath::SmoothStep(0.f,1.f,FMath::Clamp((FinisherAge-.25f)/.18f,0.f,1.f))));
    if(Before<.25f && FinisherAge>=.25f){Game->FX(TEXT("QueenDashLink"),Above,EmpoweredViolet,1.8f,nullptr,Contact);Game->PlaySound(TEXT("queen_dash"),.22f);}
    if(Before<.43f && FinisherAge>=.43f){
        const bool Crit=PigstyAudit::Enabled() ? PigstyAudit::QueenCritical(Home.Get()) : FMath::FRand()<.25f;
        const float Damage=(ChainDPS*2+PigstyRules::RoyalImpactDamage(ChainDPS,0)+ChainImpact)*(Crit ? 6 : 1);
        const FVector Center=Target->GetActorLocation();int HitCount=0;
        for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Game->Invaders))if(E && E->IsAlive()){
            const float Distance=FVector::Dist2D(E->GetActorLocation(),Center);const float Radius=ChainFinisherRadius;if(Distance>Radius)continue;
            const bool Candidate=!Game->Balance->CandidateVersion.IsEmpty();
            const float Falloff=Candidate ? E==Target ? 1.f : .15f+.2f*FMath::Square(1-Distance/Radius) : FMath::Lerp(1.f,.5f,FMath::Clamp(Distance/PigstyRules::QueenFinisherRadius,0.f,1.f));auto C=CombatContext;C.Critical=Crit;E->ReceiveDamage(Damage*Falloff,EPigstyDamage::Sting,false,false,0,C);++HitCount;
        }
        Game->FX(TEXT("QueenGroundCrack"),FVector(Center.X,Center.Y,9),EmpoweredViolet,1.f);
        Game->FX(Crit ? TEXT("QueenCritical") : TEXT("QueenFinish"),Aim,EmpoweredViolet,Crit ? 1.5f : 1.f);
        Game->PlaySound(TEXT("queen_finish"),Crit ? .48f : .32f);
        UE_LOG(LogTemp,Display,TEXT("PIGSTY_QUEEN_FINISH crit=%d base=%.2f damage=%.2f"),Crit,ChainDPS*2+PigstyRules::RoyalImpactDamage(ChainDPS,0),Damage);
    }
    if(BodyVisual && StingerVisual && Game->Effects && Before<.34f && FinisherAge>=.34f)Game->Effects->QueenEcho(BodyVisual->GetComponentTransform(),StingerVisual->GetComponentTransform());
    if(FinisherAge>=.70f){const float Leftover=FMath::Max(0.f,FinisherAge-.70f);bFinishing=false;ChainIndex=Chain.Num();bSegmentStarted=false;if(Leftover>0)AdvanceQueen(Leftover);}
}

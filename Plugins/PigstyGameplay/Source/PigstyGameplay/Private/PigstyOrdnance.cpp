#include "PigstyWorld.h"
#include "PigstyEffects.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Sound/SoundBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"

int32 APigstyDefense::BeamLayer() const
{
    const auto S=Stats();return IsBeam() && BeamTarget.IsValid() && BeamTarget->IsAlive() ? FMath::Clamp(1+int32(FMath::FloorToDouble((BeamAge+1.e-7)/S.BeamChargeInterval)),1,S.BeamDPS.Num()) : 0;
}
float APigstyDefense::BeamOutput(int32 Layer) const
{
    const auto S=Stats();return S.BeamDPS.IsValidIndex(Layer-1) ? S.BeamDPS[Layer-1] : 0;
}
void APigstyDefense::StopBeam()
{
    BeamTarget.Reset();BeamChain.Empty();BeamAge=BeamPacketClock=0;LastBeamLayer=0;
    for(UStaticMeshComponent* M:BeamMeshes)if(M)M->SetVisibility(false);
    if(BeamAudio)BeamAudio->Stop();
}
void APigstyDefense::SetFocus(APigstyInvader* Target)
{
    if(Target && (!Target->IsAlive() || (IsBeam() && FVector::DistSquared2D(Target->GetActorLocation(),GetActorLocation())>FMath::Square(Range()))))return;
    FocusTarget=Target;
    if(IsBeam()){
        auto* Next=Target ? Target : Game->FindTarget(GetActorLocation(),Range(),Priority);
        if(Next!=BeamTarget.Get()){StopBeam();BeamTarget=Next;}
    }
}
void APigstyDefense::SelectPriority(EPigstyPriority Value)
{
    Priority=Value;SetFocus(nullptr);
}
void APigstyDefense::RefreshBeamChain()
{
    const int Layer=BeamLayer();if(Layer<=0){BeamChain.Empty();return;}
    const auto Old=BeamChain;BeamChain.Empty();BeamChain.Add(BeamTarget);
    const int Count=Level>=5 ? Layer : 1;
    for(int I=1;I<Count;++I){
        auto* Previous=BeamChain.Last().Get();APigstyInvader* Next=nullptr;
        if(Old.IsValidIndex(I))if(auto* E=Old[I].Get())if(E->IsAlive() && !BeamChain.Contains(E) && FVector::DistSquared2D(E->GetActorLocation(),Previous->GetActorLocation())<=FMath::Square(300.f))Next=E;
        if(!Next){float Best=FMath::Square(300.f)+.01f;for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && !BeamChain.Contains(E)){
            const float D=FVector::DistSquared2D(E->GetActorLocation(),Previous->GetActorLocation());
            if(D<=FMath::Square(300.f) && (D<Best-.001f || (FMath::IsNearlyEqual(D,Best,.001f) && Next && E->SpawnOrder<Next->SpawnOrder))){Best=D;Next=E;}}
        }
        if(!Next)break;BeamChain.Add(Next);
    }
}
void APigstyDefense::UpdateBeam(float Delta)
{
    if(!Game || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive || !Health->IsAlive()){if(!GetWorld()->IsPaused())StopBeam();return;}
    auto Valid=[&](APigstyInvader* E){return E && E->IsAlive() && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=FMath::Square(Range());};
    auto* Main=BeamTarget.Get();auto* Manual=FocusTarget.Get();if(Manual && !Valid(Manual)){FocusTarget.Reset();Manual=nullptr;}
    if((Manual && Manual!=Main) || !Valid(Main)){
        auto* Next=Manual ? Manual : Game->FindTarget(GetActorLocation(),Range(),Priority);
        if(Next!=Main){StopBeam();BeamTarget=Next;Main=Next;}
    }
    if(!Valid(Main)){StopBeam();return;}
    double Left=FMath::Max(0.,double(Delta));const auto S=Stats();
    while(Left>1.e-7f){
        const double Step=FMath::Min(Left,.2-BeamPacketClock);BeamAge+=Step;BeamPacketClock+=Step;Left-=Step;
        if(BeamPacketClock>=.2-1.e-7){
            BeamPacketClock=0;RefreshBeamChain();
            const int PacketLayer=FMath::Clamp(1+int32(FMath::FloorToDouble((BeamAge-1.e-6)/S.BeamChargeInterval)),1,S.BeamDPS.Num());
            const auto Targets=BeamChain;const float Multiplier=DamageFactor()*RateFactor();++BeamPackets;
            for(int I=0;I<Targets.Num() && I<PacketLayer;++I)if(auto* E=Targets[I].Get())if(E->IsAlive())E->ReceiveDamage(BeamOutput(PacketLayer-I)*.2f*Multiplier,EPigstyDamage::Direct,true,false,(uint64(GetUniqueID())<<32)|uint32(BeamPackets),PigstyTelemetry::Context(this,EPigstyHitStyle::Beam));
            if(!Main->IsAlive()){StopBeam();return;}
        }
    }
    RefreshBeamChain();const int Layer=BeamLayer();if(Layer!=LastBeamLayer){if(LastBeamLayer>0)Game->PlaySound(TEXT("beam_charge"),.14f);LastBeamLayer=Layer;}
    const FRotator Aim=(Main->GetActorLocation()-GetActorLocation()).Rotation();Turret->SetRelativeRotation(FRotator(0,Aim.Yaw,0));DrawBeam();
}
void APigstyDefense::DrawBeam()
{
    if(!FApp::CanEverRender())return;
    if(BeamMeshes.IsEmpty()){
        auto* Plane=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_CornBeam.M_CornBeam"));
        if(!Plane || !Mat)return;
        for(int I=0;I<4;++I){auto* M=NewObject<UStaticMeshComponent>(this);M->SetupAttachment(RootComponent);M->SetStaticMesh(Plane);M->SetCollisionEnabled(ECollisionEnabled::NoCollision);M->SetCastShadow(false);M->SetCanEverAffectNavigation(false);M->bAffectDynamicIndirectLighting=false;M->bAffectDistanceFieldLighting=false;M->RegisterComponent();auto* MID=UMaterialInstanceDynamic::Create(Mat,this);M->SetMaterial(0,MID);M->SetVisibility(false);BeamMeshes.Add(M);BeamMaterials.Add(MID);}
    }
    if(!BeamAudio && !FParse::Param(FCommandLine::Get(),TEXT("NoSound")))if(auto* Sound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Pigsty/Audio/beam_loop.beam_loop"))){BeamAudio=NewObject<UAudioComponent>(this);BeamAudio->SetupAttachment(RootComponent);BeamAudio->SetSound(Sound);BeamAudio->SetVolumeMultiplier(.10f);BeamAudio->bAutoActivate=false;BeamAudio->RegisterComponent();}
    if(BeamAudio && !BeamAudio->IsPlaying())BeamAudio->Play();
    auto* PC=GetWorld()->GetFirstPlayerController();const FVector Eye=PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : GetActorLocation()+FVector(0,0,2000);
    static const float Widths[]={6,10,16,23};const int Layer=BeamLayer();
    for(int I=0;I<4;++I){auto* M=BeamMeshes[I].Get();const bool On=BeamChain.IsValidIndex(I) && BeamChain[I].IsValid() && Layer>I;M->SetVisibility(On);if(!On)continue;
        const FVector End=BeamChain[I]->GetActorLocation()+FVector(0,0,75);const FVector Begin=I==0 ? GetActorLocation()+(End-GetActorLocation()).GetSafeNormal2D()*100+FVector(0,0,135) : BeamChain[I-1]->GetActorLocation()+FVector(0,0,75);
        const FVector X=(End-Begin).GetSafeNormal(),Mid=(Begin+End)*.5f;FVector Y=FVector::CrossProduct((Eye-Mid).GetSafeNormal(),X).GetSafeNormal();if(Y.IsNearlyZero())Y=FVector::CrossProduct(FVector::UpVector,X).GetSafeNormal();
        M->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(X,Y).ToQuat(),Mid,FVector(FVector::Distance(Begin,End)/100,Widths[FMath::Clamp(Layer-I-1,0,3)]*1.8f/100,1)));
        BeamMaterials[I]->SetScalarParameterValue(TEXT("Power"),float(Layer-I));
    }
}
void APigstyDefense::FireCornKernel(APigstyInvader* Target,float Damage,int32 Barrel)
{
    if(!Target || !Target->IsAlive())return;const FRotator Aim=(Target->GetActorLocation()-GetActorLocation()).Rotation();Turret->SetRelativeRotation(FRotator(0,Aim.Yaw,0));
    const int N=Stats().BurstCount;const float Side=(Barrel-(N-1)*.5f)*29;const FVector Start=GetActorLocation()+Aim.Vector()*100+FVector(-Aim.Vector().Y,Aim.Vector().X,0)*Side+FVector(0,0,135);
    if(auto* Shot=GetWorld()->SpawnActor<APigstyProjectile>(Start,FRotator::ZeroRotator)){Shot->SetOwner(this);Shot->CombatContext=PigstyTelemetry::Context(this);Shot->Configure(Game,Target,false,Damage,0,false,Level,Branch);}
    FireKick=1;Game->FX(TEXT("EliteMuzzle"),Start,FLinearColor(1,.83f,.18f),.8f);if(Barrel==0)Game->PlaySound(TEXT("launch"),.17f);
}
void APigstyDefense::UpdateCornBurst(float Delta)
{
    float Left=FMath::Max(0.f,Delta);const auto S=Stats();
    for(int Guard=0;Guard<256;++Guard){
        if(BurstRemaining>0 && BurstClock<=.000001f){
            auto* Target=BurstTarget.Get();if(!Target || !Target->IsAlive() || FVector::DistSquared2D(Target->GetActorLocation(),GetActorLocation())>FMath::Square(Range()))Target=Game->FindTarget(GetActorLocation(),Range(),Priority);
            if(!Target){BurstRemaining=0;FireClock=0;return;}BurstTarget=Target;FireCornKernel(Target,BurstDamage,BurstIndex++);--BurstRemaining;BurstClock+=S.BurstGap;continue;
        }
        if(BurstRemaining==0 && FireClock<=.000001f){
            auto* Target=Game->FindTarget(GetActorLocation(),Range(),Priority);if(!Target){FireClock=0;return;}BurstTarget=Target;BurstDamage=S.Damage*DamageFactor();BurstRemaining=S.BurstCount;BurstIndex=0;BurstClock=0;FireClock=S.Interval/RateFactor();continue;
        }
        if(Left<=.000001f)break;const float Step=FMath::Min(Left,BurstRemaining>0 ? BurstClock : FireClock);FireClock-=Step;if(BurstRemaining>0)BurstClock-=Step;Left-=Step;
    }
}

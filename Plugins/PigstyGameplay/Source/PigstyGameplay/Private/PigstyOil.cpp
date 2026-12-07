#include "PigstyWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
APigstyOil::APigstyOil(){PrimaryActorTick.bCanEverTick=true;SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("OilRoot")));}
void APigstyOil::Configure(APigstyGameMode* Mode,APigstyInvader* Owner)
{
    Game=Mode;Caster=Owner;if(FApp::CanEverRender())Disc=PigstyVisual::Part(this,RootComponent,TEXT("Cylinder"),{0,0,5},{Radius/50,Radius/50,.012f},FLinearColor(.28f,.15f,.035f));
}
void APigstyOil::Ignite(){if(Burning>0)return;Burning=6;if(Disc)PigstyVisual::Tint(Disc,FLinearColor(1,.26f,.03f));if(Game)Game->FX(TEXT("FireImpact"),GetActorLocation()+FVector(0,0,20),FLinearColor(1,.35f,.04f,.6f),2,this);}
void APigstyOil::Tick(float Delta)
{
    Super::Tick(Delta);if(!Game || GetWorld()->IsPaused())return;
    if(Game->State()->Phase!=EPigstyPhase::WaveActive){Destroy();return;}Age+=Delta;if(IgnitionDelay>=0){IgnitionDelay-=Delta;if(IgnitionDelay<=0){IgnitionDelay=-1;Ignite();}}if(Age>=24){Destroy();return;}
    if(Burning>0){Burning=FMath::Max(0.f,Burning-Delta);for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<=FMath::Square(Radius))D->ApplyBurn(BurnDamage,FMath::Min(.35f,Burning));if(Burning==0)Destroy();}
}
void APigstyGameMode::LayOil(APigstyInvader* Boss)
{
    OilPatches.RemoveAll([](const APigstyOil* O){return !O || O->IsActorBeingDestroyed();});
    TArray<APigstyDefense*> Targets;for(APigstyDefense* D:Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),Boss->GetActorLocation())<=FMath::Square(950.f))Targets.Add(D);
    Targets.Sort([](const APigstyDefense& A,const APigstyDefense& B){return A.Cell.X*24+A.Cell.Y<B.Cell.X*24+B.Cell.Y;});
    int Made=0;for(auto* D:Targets){bool Occupied=false;for(APigstyOil* O:OilPatches)if(O && !O->IsActorBeingDestroyed() && FVector::DistSquared2D(O->GetActorLocation(),D->GetActorLocation())<FMath::Square(160.f)){Occupied=true;break;}if(Occupied)continue;
        int Count=0;APigstyOil* Oldest=nullptr;for(APigstyOil* O:OilPatches)if(O && !O->IsActorBeingDestroyed() && O->Caster.Get()==Boss){++Count;if(!Oldest || O->Age>Oldest->Age)Oldest=O;}if(Count>=6 && Oldest)Oldest->Destroy();
        if(auto* O=GetWorld()->SpawnActor<APigstyOil>(D->GetActorLocation(),FRotator::ZeroRotator)){O->Configure(this,Boss);OilPatches.Add(O);FX(TEXT("FireMark"),O->GetActorLocation()+FVector(0,0,10),FLinearColor(1,.7f,.2f,.6f),1.4f,O);if(++Made>=4)break;}}
}
void APigstyGameMode::IgniteOil(APigstyInvader* Boss){int N=0;for(APigstyOil* O:OilPatches)if(O && !O->IsActorBeingDestroyed() && O->Caster.Get()==Boss && O->Burning<=0){O->Ignite();if(++N>=(Boss->Health->Current<Boss->Health->Maximum*.5f ? 6 : 4))break;}}
void APigstyGameMode::IgniteOilAt(FVector P){for(APigstyOil* O:OilPatches)if(O && !O->IsActorBeingDestroyed() && FVector::DistSquared2D(O->GetActorLocation(),P)<FMath::Square(150.f))O->Ignite();}
void APigstyDefense::UpdateMudJet(float Delta)
{
    if(Kind!=EDefenseKind::MudSprinkler || Delta<=0 || !Game || GetWorld()->IsPaused() || Game->State()->Phase!=EPigstyPhase::WaveActive)return;
    MudJetClock=FMath::Max(0.f,MudJetClock-Delta);
    APigstyInvader* Target=nullptr;float Best=MAX_flt;
    for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && E->Kind==EInvaderKind::Saboteur && E->FireExtinguished<=0 && E->WetGrace<=0){const float D=FVector::DistSquared2D(GetActorLocation(),E->GetActorLocation());if(D<FMath::Square(1050.f) && D<Best){Best=D;Target=E;}}
    APigstyOil* Oil=nullptr;Best=MAX_flt;for(APigstyOil* O:Game->OilPatches)if(O && !O->IsActorBeingDestroyed()){const float D=FVector::DistSquared2D(GetActorLocation(),O->GetActorLocation());if(D<FMath::Square(1050.f) && D<Best){Best=D;Oil=O;}}
    if(Oil && (bMudPrefersOil || !Target)){if(MudJetClock<=0){Game->FX(TEXT("MudJet"),GetActorLocation()+FVector(0,0,130),FLinearColor(.15f,.76f,.87f,.7f),.7f,this,Oil->GetActorLocation());Game->FX(TEXT("DouseComplete"),Oil->GetActorLocation(),FLinearColor(.25f,.8f,.9f,.5f),1.4f);MudAction=2;MudActionUntil=GetWorld()->GetTimeSeconds()+1.2f;MudJetTarget.Reset();Oil->Destroy();MudJetClock=2;GrantMudCoat();}return;}
    if(!Target)return;
    // Only the strongest eligible jet contributes each game step; continuous integration is frame independent.
    const float Rate=Level>=3 ? Branch==1 ? 60 : 40 : Level==2 ? 45 : 35;
    bool Strongest=true;for(APigstyDefense* D:Game->Defenses)if(D && D!=this && D->Health->IsAlive() && D->Kind==EDefenseKind::MudSprinkler && FVector::DistSquared2D(D->GetActorLocation(),Target->GetActorLocation())<FMath::Square(1050.f)){bool Washing=false;if(D->bMudPrefersOil)for(APigstyOil* O:Game->OilPatches)if(O && !O->IsActorBeingDestroyed() && FVector::DistSquared2D(D->GetActorLocation(),O->GetActorLocation())<FMath::Square(1050.f)){Washing=true;break;}if(Washing)continue;const float Other=D->Level>=3 ? D->Branch==1 ? 60 : 40 : D->Level==2 ? 45 : 35;if(Other>Rate || (Other==Rate && D->Cell.X*24+D->Cell.Y<Cell.X*24+Cell.Y)){Strongest=false;break;}}
    if(Strongest){Target->DouseSource=PigstyTelemetry::Context(this).Source;const bool BeforeDouse=Target->FireExtinguished>0;Target->ApplyMudExposure(Rate*Delta);if(!BeforeDouse && Target->FireExtinguished>0){GrantMudCoat();if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("douse"),R->Register(this),Target->FireExtinguished,Target);}MudAction=1;MudActionUntil=GetWorld()->GetTimeSeconds()+.75f;MudJetTarget=Target;
        if(MudJetClock<=0){MudJetClock=.5f;Game->FX(TEXT("MudJet"),GetActorLocation()+FVector(0,0,130),FLinearColor(.15f,.76f,.87f,.7f),.7f,this,Target->GetActorLocation()+FVector(0,0,70),Target);}}
}

void APigstyGameMode::AddBossOil(APigstyInvader* Boss,FVector Position)
{
    int N=0;APigstyOil* Oldest=nullptr;
    for(APigstyOil* O:OilPatches)if(IsValid(O) && !O->IsActorBeingDestroyed() && O->Caster.Get()==Boss){++N;if(!Oldest || O->Age>Oldest->Age)Oldest=O;}
    if(N>=3 && Oldest)Oldest->Destroy();
    auto* O=GetWorld()->SpawnActor<APigstyOil>(Position-FVector(0,0,70),FRotator::ZeroRotator);
    O->Radius=200;O->BurnDamage=18*Boss->SkillScale();O->IgnitionDelay=3;O->Configure(this,Boss);
    OilPatches.Add(O);SkillEvent(TEXT("oil_landed"),Boss,O,3);FX(TEXT("FireMark"),O->GetActorLocation(),FLinearColor(1,.6f,.15f,.5f),2,O);
}

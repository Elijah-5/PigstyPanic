#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

TArray<FVector> PigstyRules::FieldObjectivePoints(const FPigstyMapLayout& M,float Size)
{
    TArray<FVector> Result;if(!M.FieldObjective)return Result;const FVector Origin=CellToWorld({0,0},Size);for(auto P:M.FieldSites)Result.Add(Origin+FVector(P.X*Size,P.Y*Size,0));return Result;
}

int32 APigstyGameMode::FieldObjectiveKind() const{return Balance ? MapSpec().FieldObjective : 0;}
void APigstyGameMode::ConfigureFieldObjectives()
{
    for(AActor* A:FieldMarkers)if(IsValid(A))A->Destroy();FieldMarkers.Empty();FieldPoints=PigstyRules::FieldObjectivePoints(MapSpec(),Balance->CellSize);FieldChoice=INDEX_NONE;FieldKills=FieldReward=FieldWindowWave=0;FieldWaveTime=FieldChannel=0;bFieldHolding=bFieldWindow=false;
    if(!FApp::CanEverRender())return;
    for(int I=0;I<FieldPoints.Num();++I){auto* A=GetWorld()->SpawnActor<AActor>(FieldPoints[I],FRotator::ZeroRotator);auto* Root=NewObject<USceneComponent>(A);A->SetRootComponent(Root);Root->RegisterComponent();A->SetActorLocation(FieldPoints[I]);A->SetActorEnableCollision(false);
        PigstyVisual::Part(A,Root,TEXT("Cube"),{0,0,15},{.75f,.65f,.12f},FLinearColor(.5f,.27f,.09f));
        for(int C=0;C<3;++C)PigstyVisual::Part(A,Root,TEXT("Sphere"),{float(C-1)*22,0,37},{.17f,.34f,.18f},FLinearColor(1,.77f,.12f));
        PigstyVisual::Part(A,Root,TEXT("Cylinder"),{45,0,62},{.035f,.035f,.9f},FLinearColor(.35f,.19f,.08f));PigstyVisual::Part(A,Root,TEXT("Cube"),{61,0,98},{.36f,.025f,.22f},FieldObjectiveKind()==1 ? FLinearColor(1,.72f,.16f) : FLinearColor(.25f,.8f,.63f));FieldMarkers.Add(A);A->SetActorHiddenInGame(FieldObjectiveKind()==2);
    }
}
bool APigstyGameMode::FieldEnemyNearby(FVector P) const{for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && FVector::DistSquared2D(P,E->GetActorLocation())<=62500)return true;return false;}
void APigstyGameMode::SetHarvestInteraction(bool Held){bFieldHolding=Held;if(!Held)FieldChannel=0;}
void APigstyGameMode::FieldObjectiveKill(APigstyInvader* Unit)
{
    if(FieldObjectiveKind()!=1 || State()->Phase!=EPigstyPhase::WaveActive || State()->Wave>2 || !Unit || Unit->bBossSummon || Unit->bRevived || Unit->IsBoss() || FieldReward>=60)return;
    for(int I=0;I<FieldPoints.Num();++I)if((FieldChoice==INDEX_NONE || FieldChoice==I) && FVector::DistSquared2D(FieldPoints[I],Unit->GetActorLocation())<=90000){if(FieldChoice==INDEX_NONE){FieldChoice=I;if(Recorder)Recorder->Event(TEXT("field_lock"),0,I);}
        ++FieldKills;if(Recorder)Recorder->Event(TEXT("field_kill"),0,FieldKills,Unit);if(FieldKills==4 || FieldKills==8){State()->AddCorn(30);FieldReward+=30;if(Recorder)Recorder->Event(TEXT("field_reward"),0,30);FX(TEXT("HarvestReady"),FieldPoints[I]+FVector(0,0,60),FLinearColor(1,.8f,.15f,.5f),1.2f);PlaySound(TEXT("harvest"),.35f);}break;}
}
void APigstyGameMode::UpdateFieldObjectives(float Delta)
{
    if(!FieldObjectiveKind() || Delta<=0 || GetWorld()->IsPaused() || State()->Phase!=EPigstyPhase::WaveActive)return;FieldWaveTime+=Delta;
    if(FieldObjectiveKind()==2){const int W=State()->Wave;const bool WindowWave=W==2 || W==4;
        if(WindowWave && FieldWindowWave!=W && FieldWaveTime>=45){FieldWindowWave=W;if(Recorder)Recorder->Event(TEXT("field_expired"),0,W);}
        bFieldWindow=WindowWave && FieldWindowWave!=W && FieldWaveTime>=20 && FieldWaveTime<45;
        if(bFieldWindow && !FieldPoints.IsEmpty()){const int I=W==2 ? 0 : 1;FieldChoice=FMath::Min(I,FieldPoints.Num()-1);auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController());
            const bool Can=bFieldHolding && Pig && (!PC || (!PC->bInspecting && !PC->bDetailsOpen)) && FVector::DistSquared2D(Pig->GetActorLocation(),FieldPoints[FieldChoice])<=32400 && Pig->GetVelocity().SizeSquared2D()<100 && !FieldEnemyNearby(FieldPoints[FieldChoice]);
            if(Can){FieldChannel+=Delta;if(FieldChannel>=2){State()->AddCorn(30);FieldReward+=30;FieldWindowWave=W;bFieldWindow=false;FieldChannel=0;bFieldHolding=false;if(Recorder)Recorder->Event(TEXT("field_reward"),0,30);FX(TEXT("HarvestReady"),FieldPoints[FieldChoice]+FVector(0,0,60),FLinearColor(.3f,.95f,.6f,.5f),1.3f);PlaySound(TEXT("harvest"),.35f);}}
            else {if(FieldChannel>0 && Recorder)Recorder->Event(TEXT("field_interrupted"),0,FieldChannel);FieldChannel=0;}
        }else {FieldChannel=0;bFieldHolding=false;}
    }
    for(int I=0;I<FieldMarkers.Num();++I)if(IsValid(FieldMarkers[I]))FieldMarkers[I]->SetActorHiddenInGame(FieldObjectiveKind()==1 ? State()->Wave>2 || FieldReward>=60 || (FieldChoice!=INDEX_NONE && I!=FieldChoice) : !bFieldWindow || I!=FieldChoice);
}
void APigstyController::InteractPressed()
{
    auto* G=Game();if(G && G->IsPlayable() && !IsPaused() && !bInspecting && !bDetailsOpen && G->bFieldWindow && G->FieldPoints.IsValidIndex(G->FieldChoice) && GetPawn() && FVector::DistSquared2D(GetPawn()->GetActorLocation(),G->FieldPoints[G->FieldChoice])<=32400){G->SetHarvestInteraction(true);return;}Upgrade();
}
void APigstyController::InteractReleased(){if(auto* G=Game())G->SetHarvestInteraction(false);}

#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HighResScreenshot.h"
bool APigstyGameMode::RunGrowthChecks()
{
    if(SmokeScenario!=TEXT("growth-basic"))return false;if(SmokeAge<.5f)return true;
    bTestUnlocks=true;State()->Corn=100000;State()->SetPhase(EPigstyPhase::Preparing);
    auto Build=[&](EDefenseKind K,int T,int B,FVector P){auto* D=GetWorld()->SpawnActor<APigstyDefense>(P,FRotator::ZeroRotator);D->Configure(this,K,{12,8});D->SetActorTickEnabled(false);Defenses.Add(D);State()->TrySpendCorn(D->Spec().Cost);FString Error;bool OK=true;if(T>=2)OK&=D->TryUpgrade(P,Error);if(T>=3)OK&=D->Specialize(B,P,Error);while(D->Level<T && OK)OK&=D->Evolve(P,Error);SmokeAssert(OK,TEXT("growth build uses paid legal stages"));return D;};
    auto* Beam=Build(EDefenseKind::CornLauncher,5,1,{0,0,0});auto* Rapid=Build(EDefenseKind::CornLauncher,5,2,{200,0,0});auto* Heavy=Build(EDefenseKind::PumpkinMortar,5,1,{400,0,0});auto* Cluster=Build(EDefenseKind::PumpkinMortar,5,2,{600,0,0});
    SmokeAssert(Beam->Investment==915 && Rapid->Investment==885 && Heavy->Investment==1320 && Cluster->Investment==1220,TEXT("all changed cumulative attack branch prices are exact"));
    SmokeAssert(Beam->Stats().BeamDPS==TArray<float>{100,190,280,400} && Heavy->Stats().Damage==480,TEXT("beam early layers and ordinary heavy damage match plan"));
    auto* Hive=Build(EDefenseKind::Beehive,4,1,{0,200,0});auto* Queen=Build(EDefenseKind::Beehive,4,2,{200,200,0});SmokeAssert(Hive->Investment==580 && Queen->Investment==530,TEXT("cheaper early hive does not reduce fourth-tier total investment"));
    const auto& H=Balance->Defense(EDefenseKind::Beehive);SmokeAssert(H.Stats(1,0).StingDPS==10 && H.Stats(2,0).StingDPS==13 && H.Stats(3,1).StingDPS==8 && H.Stats(3,2).QueenImpactDamage==235,TEXT("hive tiers one through three are strengthened independently"));
    auto* Target=Build(EDefenseKind::CornLauncher,1,0,{100,0,0});Target->Health->Initialize(1000);Target->Health->Current=100;Hive->NectarCharges=2;
    State()->SetPhase(EPigstyPhase::WaveActive);Target->Health->ApplyDamage(200);SmokeAssert(FMath::IsNearlyEqual(Target->Health->Current,60) && Hive->NectarCharges==1,TEXT("nectar settles lethal overkill debt before destruction and rescues to sixty HP"));
    Target->Health->Current=100;Target->Health->ApplyDamage(1);SmokeAssert(Target->Health->Current==99 && Hive->NectarCharges==1,TEXT("four-second target lock blocks same-frame multi-hive chaining"));
    Target->NectarLockUntil=0;Target->Health->Current=100;Target->Health->ApplyDamage(300);SmokeAssert(Target->Health->Current==0 && Hive->NectarCharges==1,TEXT("insufficient nectar does not consume a charge or truncate fatal overkill"));
    auto* Mud=Build(EDefenseKind::MudSprinkler,3,1,{0,0,0});auto* Protected=Build(EDefenseKind::CornLauncher,1,0,{100,0,0});Protected->Health->Initialize(1000);Hive->NectarCharges=0;Protected->ApplyBurn(10,4);Mud->GrantMudCoat();
    SmokeAssert(Protected->BurnRemaining==0 && Protected->MudCoatRemaining==4 && Mud->MudCoatCooldown==8,TEXT("successful mud cooperation cleanses burn and creates four-second shell"));Protected->ApplyBurn(10,4);SmokeAssert(Protected->BurnDPS==5,TEXT("mud shell halves newly applied burn DPS"));Protected->Health->ApplyDamage(40);SmokeAssert(Protected->Health->Current==960,TEXT("mud shell never reduces direct impact damage"));
    const float Clock=Mud->MudCoatCooldown;UGameplayStatics::SetGamePaused(this,true);Mud->Tick(3);SmokeAssert(Mud->MudCoatCooldown==Clock,TEXT("pause freezes mud cooldown"));UGameplayStatics::SetGamePaused(this,false);
    Mud->MudCoatCooldown=0;Protected->BurnRemaining=0;Mud->GrantMudCoat();SmokeAssert(Mud->MudCoatCooldown==0,TEXT("no eligible threatened building consumes no mud cooldown"));
    for(int L=9;L<15;++L){const auto& M=Balance->Maps[Balance->Levels[L].MapIndex];const auto Points=PigstyRules::FieldObjectivePoints(M,200);bool Good=Points.Num()==2;for(auto P:Points)Good&=FVector::Dist2D(P,PigstyRules::CellToWorld({12,1},200))>=1400;SmokeAssert(Good,TEXT("late-map optional anchors are fixed and at least fourteen metres from home"));}
    State()->CurrentLevel=10;State()->Wave=1;ConfigureFieldObjectives();const int Cash=State()->Corn;auto* E=SpawnInvader(EInvaderKind::Farmhand,0,1);E->SetActorTickEnabled(false);E->SetActorLocation(FieldPoints[0]);E->bBossSummon=true;FieldObjectiveKill(E);E->bBossSummon=false;E->bRevived=true;FieldObjectiveKill(E);SmokeAssert(FieldKills==0,TEXT("summoned and revived enemies cannot farm optional rewards"));E->bRevived=false;
    for(int I=0;I<10;++I)FieldObjectiveKill(E);SmokeAssert(FieldKills==8 && FieldReward==60 && State()->Corn==Cash+60 && FieldChoice==0,TEXT("forward objective locks one location and grants only two thirty-corn payouts"));
    State()->CurrentLevel=11;State()->Wave=2;ConfigureFieldObjectives();FieldWaveTime=20;UpdateFieldObjectives(.1f);Pig->GetCharacterMovement()->StopMovementImmediately();Pig->SetActorLocation(FieldPoints[FieldChoice]+FVector(0,0,100));E->SetActorLocation(FieldPoints[FieldChoice]);SetHarvestInteraction(true);UpdateFieldObjectives(1);SmokeAssert(FieldChannel==0,TEXT("nearby humans interrupt timed harvest"));E->SetActorLocation({9000,9000,0});SetHarvestInteraction(true);UpdateFieldObjectives(2.01f);SmokeAssert(FieldReward==30 && !bFieldWindow,TEXT("two-second interaction pays once and closes the crop"));
    State()->Wave=4;FieldWaveTime=20;UpdateFieldObjectives(.1f);Pig->SetActorLocation(FieldPoints[FieldChoice]+FVector(0,0,100));SetHarvestInteraction(true);UpdateFieldObjectives(2.01f);SmokeAssert(FieldReward==60,TEXT("second timed window reaches the shared sixty-corn cap"));ConfigureFieldObjectives();SmokeAssert(FieldReward==0 && FieldKills==0 && FieldChoice==INDEX_NONE,TEXT("restarting objective state clears progress and rewards"));
    FinishSmoke();return true;
}

bool APigstyGameMode::RunGrowthOpening()
{
    if(!SmokeScenario.StartsWith(TEXT("growth-opening-")) && SmokeScenario!=TEXT("growth-preview"))return false;if(SmokeAge<.5f)return true;
    auto Buy=[&](EDefenseKind Kind,FIntPoint C){const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);FString Error;auto* D=Grid->TryBuild(Kind,C,P+FVector(100,0,0),Error);if(!D)UE_LOG(LogTemp,Warning,TEXT("GROWTH_OPENING failed cell %s %s"),*C.ToString(),*Error);return D;};
    if(SmokeStep==0){++SmokeStep;State()->SetPhase(EPigstyPhase::Preparing);State()->Corn=LevelSpec().StartingCorn;
        if(SmokeScenario.EndsWith(TEXT("economy"))){for(auto C:{FIntPoint(10,6),FIntPoint(10,7),FIntPoint(10,8),FIntPoint(10,9)})Buy(EDefenseKind::CornPatch,C);auto* D=Grid->DefenseAt({10,6});FString Error;if(D){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(2,D->GetActorLocation(),Error);}Buy(EDefenseKind::CornLauncher,{12,5});Buy(EDefenseKind::HayBarricade,{10,5});Buy(EDefenseKind::HayBarricade,{14,4});SmokeAssert(State()->Corn==10,TEXT("economic opening spends exactly 370 of the real 380 corn"));}
        else if(SmokeScenario.EndsWith(TEXT("firepower"))){Buy(EDefenseKind::CornPatch,{10,7});Buy(EDefenseKind::PumpkinMortar,{10,6});Buy(EDefenseKind::PumpkinMortar,{14,5});Buy(EDefenseKind::HayBarricade,{10,5});Buy(EDefenseKind::HayBarricade,{14,4});Buy(EDefenseKind::CornLauncher,{12,5});SmokeAssert(State()->Corn==0,TEXT("firepower opening spends exactly the real 380 corn"));}
        else {Buy(EDefenseKind::CornPatch,{10,7});Buy(EDefenseKind::CornPatch,{14,7});auto* H=Buy(EDefenseKind::Beehive,{12,5});FString Error;if(H)H->TryUpgrade(H->GetActorLocation(),Error);Buy(EDefenseKind::CornLauncher,{10,6});Buy(EDefenseKind::CornLauncher,{14,5});Buy(EDefenseKind::HayBarricade,{10,5});SmokeAssert(State()->Corn==0,TEXT("poison opening spends exactly the real 380 corn"));}
        Pig->SetActorLocation(PigstyRules::CellToWorld({12,7},200)+FVector(0,0,100));SmokeInspectCooldown=15;
        if(SmokeScenario==TEXT("growth-preview")){State()->Wave=1;auto* D=Grid->DefenseAt({10,6});if(D)D->MudCoatRemaining=100;if(!FieldPoints.IsEmpty()){Pig->SetActorLocation(FieldPoints[0]+FVector(0,150,100));if(auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController()))PC->SelectedFieldObjective=0;}return true;}StartNextWave();return true;}
    if(SmokeScenario==TEXT("growth-preview")){if(SmokeStep==1 && SmokeAge>3){++SmokeStep;FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(File,true,false);}if(SmokeAge>4.5f)FinishSmoke();return true;}
    if(SmokeAge>=SmokeInspectCooldown){SmokeInspectCooldown+=15;
        for(APigstyCorn* D:TArray<TObjectPtr<APigstyCorn>>(Pickups))if(D && !D->IsCollected())D->Collect();
        FString Error;bool Upgraded=false;for(APigstyDefense* D:Defenses)if(D && D->Kind==EDefenseKind::CornLauncher && D->Level==1 && State()->Corn>=D->Spec().UpgradeCost){Upgraded=D->TryUpgrade(D->GetActorLocation(),Error);if(Upgraded)break;}
        if(!Upgraded && State()->Corn>=60)for(auto C:{FIntPoint(12,6),FIntPoint(10,5),FIntPoint(14,5),FIntPoint(11,6)})if(!Grid->DefenseAt(C)){Buy(EDefenseKind::CornLauncher,C);break;}
    }
    if(State()->Phase==EPigstyPhase::Preparing){if(State()->Wave<2)StartNextWave();else{SmokeAssert(Sty->Health->IsAlive(),TEXT("two real opening waves finish with normal building and sty health"));FinishSmoke();}}
    else if(State()->Phase==EPigstyPhase::Lost || SmokeAge>240){SmokeAssert(false,TEXT("opening fixture did not reach wave-three preparation within four minutes"));FinishSmoke();}return true;
}

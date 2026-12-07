#include "PigstyWorld.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "PigstyPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunCrowdMotionChecks()
{
    const bool Rules=SmokeScenario==TEXT("crowd-motion"),Preview=SmokeScenario==TEXT("crowd-wall-preview");
    if(!Rules && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    auto Clear=[&](){for(APigstyInvader* E:Invaders)if(E)E->Destroy();Invaders.Empty();State()->LivingInvaders=0;};
    auto Step=[&](float Dt,bool Animate=true){AdvanceQueues(Dt);if(Animate)for(APigstyInvader* E:Invaders)if(E && E->IsAlive())E->Tick(Dt);};
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=100000;State()->SetPhase(EPigstyPhase::WaveActive);SpawnClock=MAX_flt;Sty->Health->Initialize(Preview ? LevelSpec().StyHealth : 10000000);Clear();
        if(Preview){
            State()->SetPhase(EPigstyPhase::Preparing);StartNextWave();SpawnClock=MAX_flt;SpawnIndex=SpawnEntries.Num();Spawned.Init(true,SpawnEntries.Num());State()->RemainingToSpawn=0;
            FString Error;const FIntPoint Cell=MapSpec().Routes.Num()==3 ? FIntPoint(15,6) : State()->CurrentLevel>=4 ? FIntPoint(18,7) : FIntPoint(15,8);
            const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);auto* Wall=Grid->TryBuild(EDefenseKind::HayBarricade,Cell,P+FVector(220,0,0),Error);
            if(!Wall){SmokeAssert(false,TEXT("preview wall builds"));FinishSmoke();return true;}Wall->Health->Initialize(1000000);Wall->SetActorTickEnabled(false);
            SmokeInspectProgress=Wall->RouteDistance;State()->Corn=LevelSpec().StartingCorn-30;
            for(int I=0;I<24;++I){auto* E=SpawnInvader(I%5==0 ? EInvaderKind::Heavy : I%3==0 ? EInvaderKind::Runner : EInvaderKind::Farmhand,Wall->Lane);E->Progress=FMath::Max(0.f,Wall->RouteDistance-200-I*105);E->SetActorLocation(Routes[E->Lane]->ColumnPosition(E->Progress,E->Column));}
            Pig->SetActorLocation(P+FVector(-250,220,50));Pig->CameraBoom->TargetArmLength=1250;return true;
        }
        for(int FPS:{30,60,120}){
            bool Good=true;for(int K=0;K<6;++K){Clear();auto* E=SpawnInvader(static_cast<EInvaderKind>(K),1);for(int I=0;I<FPS*2;++I)Step(1.f/FPS,false);
                const float Expected=E->Spec().Speed*2;Good&=E->Progress>Expected*.95f && E->MoveVelocity.Size2D()>E->Spec().Speed*.9f;
                UE_LOG(LogTemp,Display,TEXT("CROWD_SOLO fps=%d role=%d progress=%.2f expected=%.2f"),FPS,K,E->Progress,Expected);}
            SmokeAssert(Good,FString::Printf(TEXT("all six roles start and move at their configured speed at %d FPS"),FPS));
        }
        bool Slow=true;for(int FPS:{30,60,120}){Clear();auto* E=SpawnInvader(EInvaderKind::Farmhand,1);E->SlowMultiplier=.1f;for(int I=0;I<FPS*2;++I)Step(1.f/FPS,false);Slow&=E->Progress>20 && E->Progress<23;}
        SmokeAssert(Slow,TEXT("ninety-percent-slowed units still advance at 30, 60 and 120 FPS"));
        Clear();auto* Root=SpawnInvader(EInvaderKind::Farmhand,1);Root->RootRemaining=1;const FVector Before=Root->GetActorLocation();Step(.1f,false);const bool Stopped=Before.Equals(Root->GetActorLocation(),.001f);Root->RootRemaining=0;Step(1.f/120,false);
        SmokeAssert(Stopped && Root->Progress>0,TEXT("a real root stops movement and movement resumes immediately after release"));
        Clear();auto OriginalRoutes=Routes;const auto OriginalOrder=NextLaneOrder;
        for(int M=0;M<Balance->Maps.Num();++M){Routes.Empty();NextLaneOrder.Init(0,Balance->Maps[M].Routes.Num());bool Turns=true;
            for(int Lane=0;Lane<Balance->Maps[M].Routes.Num();++Lane){auto* R=GetWorld()->SpawnActor<APigstyRoute>();R->Configure(Lane,Balance->CellSize,Balance->Maps[M].Routes[Lane].Corners);Routes.Add(R);}
            for(int Lane=0;Lane<Routes.Num();++Lane){Clear();auto* E=SpawnInvader(EInvaderKind::Farmhand,Lane);const float Bend=Routes[Lane]->DistanceForCell(Balance->Maps[M].Routes[Lane].Corners[1]);E->Progress=Bend-80;E->SetActorLocation(Routes[Lane]->ColumnPosition(E->Progress,E->Column));
                for(int I=0;I<240;++I)Step(1.f/60,false);Turns&=E->Progress>Bend+140;}
            SmokeAssert(Turns,FString::Printf(TEXT("map %d: every entrance route clears its first bend"),M+1));Clear();for(APigstyRoute* R:Routes)R->Destroy();
        }
        Routes=OriginalRoutes;NextLaneOrder=OriginalOrder;
        // Start inside the route: units placed at 4700 on a 4800 cm route
        // are already attacking the pigsty, where route progress intentionally stops.
        const int Counts[]={6,18,36};const float Gaps[]={240,150,105};
        for(int Test=0;Test<3;++Test){Clear();TArray<float> Starts;
            for(int I=0;I<Counts[Test];++I){const EInvaderKind K=static_cast<EInvaderKind>(I%6);auto* E=SpawnInvader(K,0);E->Progress=FMath::Max(50.f,FMath::Min(3000.f,Routes[0]->Length()-1800)-I*Gaps[Test]);E->SetActorLocation(Routes[0]->ColumnPosition(E->Progress,E->Column));Starts.Add(E->Progress);}
            int Reversals=0;TArray<FVector> Last;Last.Init(FVector::ZeroVector,Invaders.Num());
            for(int I=0;I<60*10;++I){Step(1.f/60);for(int J=0;J<Invaders.Num();++J){const FVector V=Invaders[J]->MoveVelocity;if(V.Size2D()>14 && Last[J].Size2D()>14 && FVector::DotProduct(V.GetSafeNormal2D(),Last[J].GetSafeNormal2D())<-.7f)++Reversals;Last[J]=V;}}
            float Minimum=MAX_flt;int Switches=0;for(int I=0;I<Invaders.Num();++I){Minimum=FMath::Min(Minimum,Invaders[I]->Progress-Starts[I]);Switches=FMath::Max(Switches,Invaders[I]->AnimationSwitches);}
            UE_LOG(LogTemp,Display,TEXT("CROWD_DENSITY units=%d min_progress=%.1f max_animation_switches=%d sharp_reversals=%d"),Counts[Test],Minimum,Switches,Reversals);
            SmokeAssert(Minimum>80,FString::Printf(TEXT("%d mixed enemies keep advancing without persistent gridlock"),Counts[Test]));
            SmokeAssert(Switches<=12,FString::Printf(TEXT("%d-enemy movement keeps walk/idle transitions bounded"),Counts[Test]));
        }
        Clear();FString Error;const FIntPoint WallCell=MapSpec().Routes.Num()==3 ? FIntPoint(15,6) : State()->CurrentLevel>=4 ? FIntPoint(18,7) : FIntPoint(15,8);const FVector At=PigstyRules::CellToWorld(WallCell,Balance->CellSize);
        auto* Wall=Grid->TryBuild(EDefenseKind::HayBarricade,WallCell,At+FVector(220,0,0),Error);
        SmokeAssert(Wall!=nullptr,TEXT("single-cell wall fixture builds"));
        if(Wall){Wall->Health->Initialize(1000000);Wall->SetActorTickEnabled(false);float MaxProgress=0;
            for(int I=0;I<24;++I){auto* E=SpawnInvader(I%5==0 ? EInvaderKind::Heavy : I%3==0 ? EInvaderKind::Runner : EInvaderKind::Farmhand,Wall->Lane);E->Progress=FMath::Max(0.f,Wall->RouteDistance-200-I*105);E->SetActorLocation(Routes[E->Lane]->ColumnPosition(E->Progress,E->Column));}
            int MaxAttackers=0;float MaxEdge=0;
            for(int I=0;I<60*16;++I){Step(1.f/60);int Attackers=0;for(APigstyInvader* E:Invaders){Attackers+=E->CanStrike(Wall);MaxProgress=FMath::Max(MaxProgress,E->Progress);const auto* R=Routes[E->Lane].Get();MaxEdge=FMath::Max(MaxEdge,float(FVector::Dist2D(E->GetActorLocation(),R->Position(R->NearestProgress(E->GetActorLocation())))+E->Spec().BodyRadius*APigstyInvader::WalkAvoidanceScale));}MaxAttackers=FMath::Max(MaxAttackers,Attackers);}
            UE_LOG(LogTemp,Display,TEXT("CROWD_WALL attackers=%d damage=%.1f max_progress=%.1f wall_progress=%.1f"),MaxAttackers,1000000-Wall->Health->Current,MaxProgress,Wall->RouteDistance);
            SmokeAssert(MaxAttackers==6 && Wall->Health->Current<999980,TEXT("dense crowd packs in range and exactly six non-boss melee units attack the wall together"));
            SmokeAssert(MaxProgress<=Wall->RouteDistance,TEXT("no column passes an intact hay wall"));
            UE_LOG(LogTemp,Display,TEXT("CROWD_WALL_EDGE max_body_edge=%.2f road_half_width=%.2f"),MaxEdge,Balance->CellSize*.5f);
            SmokeAssert(MaxEdge<=Balance->CellSize*.5f+12.1f,TEXT("packed wall attackers stay on the road with at most a twelve-centimeter shoulder margin"));
            const float WallProgress=Wall->RouteDistance;Wall->Health->ApplyDamage(2000000);for(int I=0;I<60*10;++I)Step(1.f/60);
            int Passed=0;for(APigstyInvader* E:Invaders)Passed+=E->Progress>WallProgress+100;
            UE_LOG(LogTemp,Display,TEXT("CROWD_WALL_RELEASE passed=%d defenses_remaining=%d"),Passed,Defenses.Num());
            SmokeAssert(Passed>=3,TEXT("after the wall breaks several enemies resume and pass its former cell"));
        }
        Clear();State()->SetPhase(EPigstyPhase::Preparing);StartNextWave();
        for(int I=0;I<60*40;++I){SpawnDueInvaders(1.f/60);Step(1.f/60);}
        float Minimum=MAX_flt;for(APigstyInvader* E:Invaders)Minimum=FMath::Min(Minimum,E->Progress);
        SmokeAssert(State()->RemainingToSpawn==0 && Invaders.Num()==LevelWaves()[0].Total() && Minimum>400,TEXT("real first-wave scheduling clears both entrances and every arrival advances"));
        Clear();FinishSmoke();return true;
    }
    if(Preview && SmokeStep==1 && SmokeAge>8){++SmokeStep;FString P;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),P);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(P)/TEXT("CrowdWall.png"),true,false);}
    else if(Preview && SmokeStep==2 && SmokeAge>8.3f){++SmokeStep;for(APigstyDefense* D:TArray<TObjectPtr<APigstyDefense>>(Defenses))if(D && D->IsBarricade())D->Health->ApplyDamage(2000000);}
    else if(Preview && SmokeStep==3 && SmokeAge>13){++SmokeStep;int Passed=0;for(APigstyInvader* E:Invaders)Passed+=E->Progress>SmokeInspectProgress+100;
        SmokeAssert(Passed>=3,TEXT("rendered crowd continues through the destroyed wall"));FString P;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),P);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(P)/TEXT("CrowdAfterWall.png"),true,false);}
    else if(Preview && SmokeStep==4 && SmokeAge>13.3f)FinishSmoke();
    return true;
}

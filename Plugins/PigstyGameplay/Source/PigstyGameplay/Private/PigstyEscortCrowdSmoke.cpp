#include "PigstyWorld.h"
#include "Engine/World.h"
#include "PigstyPlayer.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunEscortCrowdChecks()
{
    const bool Preview=SmokeScenario==TEXT("escort-preview");
    if(!Preview && SmokeScenario!=TEXT("escort-crowd"))return false;
    if(!Pig || SmokeAge<.3f)return true;
    if(Preview){
        if(SmokeStep==0){
            ++SmokeStep;bTestUnlocks=true;SpawnClock=MAX_flt;SpawnIndex=SpawnSchedule.Num();State()->Wave=LevelWaves().Num();State()->RemainingToSpawn=0;State()->SetPhase(EPigstyPhase::WaveActive);
            auto* B=SpawnInvader(EInvaderKind::Priest,1,5);B->Progress=550;B->Column=1;B->SetActorLocation(Routes[1]->ColumnPosition(550,1));B->bBossEngaged=true;B->EscortCallClock=6;
            for(int I=0;I<6;++I){auto* E=SpawnInvader(I%3==0 ? EInvaderKind::Heavy : I%3==1 ? EInvaderKind::Farmhand : EInvaderKind::Saboteur,1,4);E->Column=I%3;E->Progress=730-I*68;E->SetActorLocation(Routes[1]->ColumnPosition(E->Progress,E->Column));E->Health->Current*=.65f;BindBossEscort(E,EInvaderKind::Priest);}
            SmokeInspectProgress=SmokeAge;
        }
        APigstyInvader* Boss=nullptr;for(APigstyInvader* E:Invaders)if(E->Kind==EInvaderKind::Priest && E->IsBoss()){Boss=E;break;}
        if(!Boss){SmokeAssert(false,TEXT("native priest escort fixture stays alive"));FinishSmoke();return true;}
        Pig->SetActorLocation(Routes[1]->Position(Boss->Progress-150)+FVector(-240,-100,50));Pig->CameraBoom->TargetArmLength=1850;
        const float Age=SmokeAge-SmokeInspectProgress;
        auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+TEXT(".png")),true,false);};
        if(SmokeStep==1 && Age>9.1f){Capture(TEXT("Priest15_PortalMoving"));++SmokeStep;}
        else if(SmokeStep==2 && Age>20){Capture(TEXT("Priest15_PassedBend"));++SmokeStep;}
        else if(SmokeStep==3 && Age>20.5f){SmokeAssert(Boss->Progress>850 && Invaders.Num()>=10 && EscortQueue.IsEmpty(),TEXT("native level 15 priest and portal escorts leave the gate and pass its first bend"));FinishSmoke();}
        return true;
    }
    if(SmokeStep++)return true;
    bTestUnlocks=true;SpawnClock=MAX_flt;State()->SetPhase(EPigstyPhase::WaveActive);
    Sty->Health->Initialize(10000000);
    auto Clear=[&](){EscortQueue.Empty();for(APigstyAbyssPortal* P:AbyssPortals)if(P)P->Destroy();AbyssPortals.Empty();for(APigstyInvader* E:Invaders)if(E)E->Destroy();Invaders.Empty();Fallen.Empty();ResurrectedSouls.Empty();NextLaneOrder.Init(0,Routes.Num());};
    auto Place=[&](EInvaderKind K,int T,float P,int C){auto* E=SpawnInvader(K,1,T);E->Progress=P;E->Column=C;E->SetActorLocation(Routes[1]->ColumnPosition(P,C));return E;};
    auto Step=[&](float Dt){BattleTime+=Dt;UpdateBossReinforcements(Dt);UpdateAuras();AdvanceQueues(Dt);for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->IsAlive())E->Tick(Dt);};
    for(int Case=0;Case<4;++Case){
        const int Count=Case==0 ? 3 : Case==2 ? 10 : 6;const bool Injured=Case==3;const int FPS=Case==0 ? 30 : Case==2 ? 120 : 60;
        Clear();BattleTime=0;auto* Boss=Place(EInvaderKind::Priest,5,550,1);Boss->bBossEngaged=true;Boss->EscortCallClock=6;
        TArray<APigstyInvader*> Members;TArray<float> Starts;
        for(int I=0;I<Count;++I){auto* E=Place(I%3==0 ? EInvaderKind::Heavy : I%3==1 ? EInvaderKind::Farmhand : EInvaderKind::Saboteur,4,FMath::Max(0.f,730-I*68),I%3);BindBossEscort(E,EInvaderKind::Priest);Members.Add(E);Starts.Add(E->Progress);}
        const float BossStart=Boss->Progress;float MaxEdge=0;TArray<int32> Souls;
        for(int F=0;F<FPS*48;++F){
            if(Injured && F%FPS==0)for(auto* E:Members)E->Health->Current=E->Health->Maximum*.65f;
            if(Injured && F==FPS*14){
                for(int I=0;I<3;++I){auto* E=Place(EInvaderKind::Farmhand,4,Boss->Progress-60-I*75,I);Souls.Add(E->SoulID);E->Health->ApplyDamage(100000);}
                Boss->ReviveCharge=Boss->RevivalThreshold();SmokeAssert(BeginRevival(Boss),TEXT("moving convoy reserves three real corpses for revival"));
            }
            Step(1.f/FPS);
            for(APigstyInvader* E:Invaders){auto* R=Routes[E->Lane].Get();MaxEdge=FMath::Max(MaxEdge,float(FVector::Dist2D(E->GetActorLocation(),R->Position(R->NearestProgress(E->GetActorLocation())))+E->Spec().BodyRadius*APigstyInvader::WalkAvoidanceScale));}
        }
        float Minimum=MAX_flt,MaxLead=0;for(int I=0;I<Members.Num();++I){Minimum=FMath::Min(Minimum,Members[I]->Progress-Starts[I]);MaxLead=FMath::Max(MaxLead,Members[I]->Progress-Boss->Progress);}
        UE_LOG(LogTemp,Display,TEXT("ESCORT_FLOW count=%d injured=%d fps=%d boss_gain=%.2f min_gain=%.2f live=%d pending=%d edge=%.2f"),Count,Injured,FPS,Boss->Progress-BossStart,Minimum,Invaders.Num(),EscortQueue.Num(),MaxEdge);
        for(APigstyInvader* E:Invaders)UE_LOG(LogTemp,Display,TEXT("ESCORT_MEMBER role=%d col=%d progress=%.2f held=%d pos=%s"),int(E->Kind),E->Column,E->Progress,E->HoldsPosition(),*E->GetActorLocation().ToCompactString());
        SmokeAssert(Boss->Progress>BossStart+400 && Minimum>300,FString::Printf(TEXT("level 15 gate 2: priest and %d escorts advance with real portals at %d FPS (continuous healing=%d)"),Count,FPS,Injured));
        SmokeAssert(Invaders.Num()>Count+1 && EscortQueue.Num()==0,FString::Printf(TEXT("%d-escort crowd: portal arrivals clear their birth positions"),Count));
        SmokeAssert(MaxEdge<=Balance->CellSize*.5f+.1f,TEXT("escort crowd stays inside the original one-cell road"));
        SmokeAssert(MaxLead<850,TEXT("soft escort pacing keeps the original convoy near its priest instead of sprinting out of support range"));
        if(Injured){int Raised=0;for(APigstyInvader* E:Invaders)Raised+=Souls.Contains(E->SoulID) && E->bRevived && E->Progress>1000;SmokeAssert(Raised==3,TEXT("all three revived units find road space and continue marching with later portal reinforcements"));}
    }
    // An immobilized human is not a second barricade. Following units may overlap
    // and pass it without weaving off the road or repeatedly restarting a walk.
    Clear();auto* Park=Place(EInvaderKind::Heavy,4,650,1);Park->RootRemaining=120;
    TArray<APigstyInvader*> Followers;
    for(int I=0;I<12;++I)Followers.Add(Place(EInvaderKind::Farmhand,4,600-(I/3)*60,I%3));
    float Edge=0;int Reversals=0;TArray<FVector> Last;Last.Init(FVector::ZeroVector,12);
    for(int F=0;F<60*14;++F){Step(1.f/60);for(int I=0;I<Followers.Num();++I){auto* E=Followers[I];const FVector V=E->MoveVelocity;
        if(V.Size2D()>14 && Last[I].Size2D()>14 && FVector::DotProduct(V.GetSafeNormal2D(),Last[I].GetSafeNormal2D())<-.7f)++Reversals;Last[I]=V;
        Edge=FMath::Max(Edge,float(FVector::Dist2D(E->GetActorLocation(),Routes[1]->Position(Routes[1]->NearestProgress(E->GetActorLocation())))+E->CollisionRadius()));}}
    int Passed=0,Switches=0;for(auto* E:Followers){Passed+=E->Progress>Park->Progress+150;Switches=FMath::Max(Switches,E->AnimationSwitches);}
    SmokeAssert(Passed==12 && Park->Progress==650,TEXT("all twelve tightly packed followers pass a rooted guard, which remains rooted"));
    SmokeAssert(Edge<=Balance->CellSize*.5f+.1f && Reversals==0 && Switches<=4,TEXT("soft passing stays on-road with no sharp movement reversals or walk/idle churn"));
    Clear();for(int C=0;C<3;++C){auto* E=Place(EInvaderKind::Heavy,4,0,C);E->RootRemaining=120;}
    SpawnEntries.Empty();for(int I=0;I<6;++I){FPigstySpawn E;E.Kind=EInvaderKind::Farmhand;E.Tier=4;E.Lane=1;E.AtTime=.1f+I*.15f;SpawnEntries.Add(E);}
    Spawned.Init(false,6);SpawnIndex=0;SpawnClock=0;WaveElapsed=0;LaneShift.Init(0,Routes.Num());State()->RemainingToSpawn=6;
    for(int F=0;F<60*5;++F){SpawnDueInvaders(1.f/60);Step(1.f/60);}
    int Moving=0;for(APigstyInvader* E:Invaders)Moving+=E->Kind==EInvaderKind::Farmhand && E->Progress>100;
    SmokeAssert(SpawnIndex==6 && State()->RemainingToSpawn==0 && Moving==6,TEXT("three rooted bodies fill the entrance but all six scheduled arrivals still spawn and advance"));
    Clear();auto* Caster=Place(EInvaderKind::Priest,5,700,1);Caster->EscortCallClock=999;
    for(int C=0;C<3;++C){auto* E=Place(EInvaderKind::Heavy,4,150,C);E->RootRemaining=120;}
    QueueBossEscorts(Caster);for(int F=0;F<60*6;++F)Step(1.f/60);
    int Arrived=0;for(APigstyInvader* E:Invaders)Arrived+=E->bBossSummon && E->Progress>200;
    SmokeAssert(EscortQueue.IsEmpty() && Arrived==3,TEXT("a portal occupied in every column still releases all three escorts without a space-wait loop"));
    Clear();State()->SetPhase(EPigstyPhase::Preparing);FinishSmoke();return true;
}

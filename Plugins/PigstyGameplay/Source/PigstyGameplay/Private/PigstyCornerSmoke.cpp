#include "PigstyWorld.h"
#include "Engine/World.h"

bool APigstyGameMode::RunCornerChecks()
{
    if(SmokeScenario!=TEXT("corner-regression"))return false;if(!Pig || SmokeAge<.3f)return true;if(SmokeStep++)return true;
    bTestUnlocks=true;State()->SetPhase(EPigstyPhase::Preparing);SpawnClock=MAX_flt;
    auto OriginalRoutes=Routes;auto OriginalOrder=NextLaneOrder;const FVector StyLocation=Sty->GetActorLocation();Sty->SetActorLocation(FVector(0,-10000,0));
    auto Clear=[&](){for(APigstyInvader* E:Invaders)if(E)E->Destroy();Invaders.Empty();};
    int Failures=0;
    for(int M=0;M<Balance->Maps.Num();++M){
        Routes.Empty();NextLaneOrder.Init(0,Balance->Maps[M].Routes.Num());
        for(int Lane=0;Lane<Balance->Maps[M].Routes.Num();++Lane){auto* R=GetWorld()->SpawnActor<APigstyRoute>();R->Configure(Lane,Balance->CellSize,Balance->Maps[M].Routes[Lane].Corners);Routes.Add(R);}
        bool WholeRoute=true;
        for(int Lane=0;Lane<Routes.Num();++Lane)for(int C=0;C<3;++C)for(EInvaderKind Kind:{EInvaderKind::Farmhand,EInvaderKind::Heavy,EInvaderKind::Runner}){
            Clear();auto* E=SpawnInvader(Kind,Lane);E->Column=C;E->SetActorLocation(Routes[Lane]->ColumnPosition(0,C));
            const float Goal=Routes[Lane]->Length()-100;const int MaxFrames=FMath::CeilToInt((Goal/E->Spec().Speed*1.8f+10)*60);float Check=0;int Still=0;
            for(int I=0;I<MaxFrames && E->Progress<Goal;++I){AdvanceQueues(1.f/60);if(E->Progress>Check+1){Check=E->Progress;Still=0;}else if(++Still>180)break;}
            const bool Good=E->Progress>=Goal;WholeRoute&=Good;
            if(!Good){++Failures;const auto* R=Routes[Lane].Get();const FVector P=E->GetActorLocation(),N=R->ColumnPosition(E->Progress,E->Column);
                UE_LOG(LogTemp,Warning,TEXT("CORNER_STUCK map=%d lane=%d column=%d role=%d progress=%.2f goal=%.2f physical=%s nominal=%s projected=%.2f"),M+1,Lane,C,int(Kind),E->Progress,Goal,*P.ToCompactString(),*N.ToCompactString(),R->NearestProgress(P));}
        }
        SmokeAssert(WholeRoute,FString::Printf(TEXT("map %d: all columns of farmers, guards and runners complete every bend on every route"),M+1));
        Clear();
        for(int Lane=0;Lane<Routes.Num();++Lane){
            const auto& Corners=Balance->Maps[M].Routes[Lane].Corners;bool Stream=true;int Tested=0;
            for(int B=1;B+1<Corners.Num();++B){const float Bend=Routes[Lane]->DistanceForCell(Corners[B]);if(Bend<1200 || Bend+450>Routes[Lane]->Length())continue;
                Clear();TArray<float> Starts;TArray<APigstyInvader*> Members;int Exited=0;
                for(int I=0;I<18;++I){auto* E=SpawnInvader(static_cast<EInvaderKind>(I%6),Lane);E->Progress=FMath::Max(0.f,Bend-50-I*72);E->SetActorLocation(Routes[Lane]->ColumnPosition(E->Progress,E->Column));Starts.Add(E->Progress);Members.Add(E);}
                // This is a bend-flow fixture, not a queue at the closed end of a route.
                // Remove bodies only after they have actually cleared the tested bend.
                for(int I=0;I<60*28;++I){AdvanceQueues(1.f/60);for(int J=Invaders.Num()-1;J>=0;--J)if(Invaders[J]->Progress>Bend+200){Invaders[J]->Destroy();Invaders.RemoveAt(J);++Exited;}}
                float Min=MAX_flt;int Passed=Exited;
                for(int I=0;I<Members.Num();++I)Min=FMath::Min(Min,Members[I]->Progress-Starts[I]);
                for(APigstyInvader* E:Invaders)Passed+=E->Progress>Bend+100;
                const bool Good=Min>80 && Passed>=6;Stream&=Good;++Tested;
                if(!Good){++Failures;UE_LOG(LogTemp,Warning,TEXT("CORNER_CROWD_STUCK map=%d lane=%d bend=%d distance=%.1f min=%.1f passed=%d"),M+1,Lane,B,Bend,Min,Passed);
                    for(int I=0;I<Members.Num();++I)if(Members[I]->Progress-Starts[I]<80){auto* E=Members[I];UE_LOG(LogTemp,Warning,TEXT("CORNER_MEMBER role=%d col=%d progress=%.1f start=%.1f physical=%s nominal=%s"),int(E->Kind),E->Column,E->Progress,Starts[I],*E->GetActorLocation().ToCompactString(),*Routes[Lane]->ColumnPosition(E->Progress,E->Column).ToCompactString());}}
            }
            SmokeAssert(Stream && Tested>0,FString::Printf(TEXT("map %d route %d: mixed crowds pass all interior bends without a frozen tail"),M+1,Lane+1));
        }
        Clear();for(APigstyRoute* R:Routes)R->Destroy();
    }
    Routes.Empty();NextLaneOrder.Init(0,1);auto* Left=GetWorld()->SpawnActor<APigstyRoute>();Left->Configure(0,Balance->CellSize,Balance->Maps[2].Routes[0].Corners);Routes.Add(Left);bool Trios=true;int TrioCount=0;
    const auto& LeftCorners=Balance->Maps[2].Routes[0].Corners;
    for(int B=1;B+1<LeftCorners.Num();++B){const float Bend=Left->DistanceForCell(LeftCorners[B]);if(Bend+400>Left->Length())continue;
        for(int Heavy=0;Heavy<3;++Heavy)for(int Rotation=0;Rotation<3;++Rotation)for(float Gap:{60.f,100.f,160.f}){
            Clear();TArray<float> Starts;for(int I=0;I<3;++I){auto* E=SpawnInvader(I==Heavy ? EInvaderKind::Heavy : EInvaderKind::Farmhand,0);E->Column=(I+Rotation)%3;E->Progress=Bend-100-I*Gap;E->SetActorLocation(Left->ColumnPosition(E->Progress,E->Column));Starts.Add(E->Progress);}
            for(int I=0;I<60*16;++I)AdvanceQueues(1.f/60);float Min=MAX_flt;
            for(int I=0;I<3;++I)Min=FMath::Min(Min,Invaders[I]->Progress-Starts[I]);const bool Good=Min>150;Trios&=Good;++TrioCount;
            if(!Good){++Failures;UE_LOG(LogTemp,Warning,TEXT("TRIO_STUCK bend=%d distance=%.1f guard_index=%d rotation=%d gap=%.1f min=%.1f"),B,Bend,Heavy,Rotation,Gap,Min);
                for(int I=0;I<3;++I){auto* E=Invaders[I].Get();UE_LOG(LogTemp,Warning,TEXT("TRIO_MEMBER role=%d col=%d progress=%.2f physical=%s nominal=%s"),int(E->Kind),E->Column,E->Progress,*E->GetActorLocation().ToCompactString(),*Left->ColumnPosition(E->Progress,E->Column).ToCompactString());}}
        }
    }
    SmokeAssert(Trios,FString::Printf(TEXT("level seven left route: %d three-person guard formations clear the bends without mutual avoidance deadlock"),TrioCount));
    // The last turn also switches from route movement to pigsty attack positions.
    // Keep the real pigsty here: an isolated spline test cannot catch slot deadlocks.
    Sty->SetActorLocation(StyLocation);bool Arrivals=true;int ArrivalCount=0;
    for(int Heavy=0;Heavy<3;++Heavy)for(int Rotation=0;Rotation<3;++Rotation)for(float Gap:{60.f,100.f,160.f}){
        Clear();for(int I=0;I<3;++I){auto* E=SpawnInvader(I==Heavy ? EInvaderKind::Heavy : EInvaderKind::Farmhand,0);E->Column=(I+Rotation)%3;E->Progress=Left->Length()-850-I*Gap;E->SetActorLocation(Left->ColumnPosition(E->Progress,E->Column));}
        for(int I=0;I<60*32;++I)AdvanceQueues(1.f/60);bool Good=true;
        for(APigstyInvader* E:Invaders)if(!E->CanStrike(Sty)){Good=false;UE_LOG(LogTemp,Warning,TEXT("ARRIVAL_STUCK guard_index=%d rotation=%d gap=%.1f role=%d progress=%.2f contact=%d slot=%d physical=%s goal=%s"),Heavy,Rotation,Gap,int(E->Kind),E->Progress,E->bInContact,E->ContactSlot,*E->GetActorLocation().ToCompactString(),*E->ContactGoal.ToCompactString());}
        Arrivals&=Good;++ArrivalCount;
    }
    SmokeAssert(Arrivals,FString::Printf(TEXT("level seven left route: %d guard trios finish the last turn and reach attack range at the real pigsty"),ArrivalCount));
    Sty->SetActorLocation(FVector(0,-10000,0));FRandomStream Random(741);bool OffsetTrios=true;int OffsetCount=0;
    for(int B=1;B+1<LeftCorners.Num();++B){const float Bend=Left->DistanceForCell(LeftCorners[B]);if(Bend+400>Left->Length())continue;
        for(int Case=0;Case<48;++Case){
            Clear();TArray<float> Starts;const float Dt=Case%3==0 ? 1.f/30 : Case%3==1 ? 1.f/60 : 1.f/120;
            for(int I=0;I<3;++I){const EInvaderKind Kind=I==Case%3 ? EInvaderKind::Heavy : I==0 ? EInvaderKind::Farmhand : static_cast<EInvaderKind>(Case%6);
                auto* E=SpawnInvader(Kind,0);E->Column=Random.RandRange(0,2);E->Progress=Bend-100-I*Random.FRandRange(35,150);Starts.Add(E->Progress);
                const FVector P=Left->ColumnPosition(E->Progress,E->Column),T=(Left->Position(E->Progress+35)-Left->Position(E->Progress-35)).GetSafeNormal2D();E->SetActorLocation(P+FVector(-T.Y,T.X,0)*Random.FRandRange(-14,14));}
            for(int I=0;I<FMath::CeilToInt(20/Dt);++I)AdvanceQueues(Dt);float Min=MAX_flt;
            for(int I=0;I<3;++I)Min=FMath::Min(Min,Invaders[I]->Progress-Starts[I]);const bool Good=Min>120;OffsetTrios&=Good;++OffsetCount;
            if(!Good){++Failures;UE_LOG(LogTemp,Warning,TEXT("OFFSET_TRIO_STUCK bend=%d case=%d dt=%.5f min=%.2f"),B,Case,Dt,Min);
                for(int I=0;I<3;++I){auto* E=Invaders[I].Get();UE_LOG(LogTemp,Warning,TEXT("OFFSET_MEMBER role=%d col=%d start=%.2f progress=%.2f physical=%s nominal=%s"),int(E->Kind),E->Column,Starts[I],E->Progress,*E->GetActorLocation().ToCompactString(),*Left->ColumnPosition(E->Progress,E->Column).ToCompactString());}}
        }
    }
    SmokeAssert(OffsetTrios,FString::Printf(TEXT("level seven left route: %d tightly packed offset trios pass at 30, 60 and 120 FPS"),OffsetCount));
    Sty->SetActorLocation(StyLocation);bool EndToEnd=true;int FullCount=0;
    for(int Case=0;Case<54;++Case){
        Clear();float Last[3]={0,0,0},Still[3]={0,0,0};bool Frozen=false;const float Dt=Case%3==0 ? 1.f/30 : Case%3==1 ? 1.f/60 : 1.f/120;
        for(int I=0;I<3;++I){const EInvaderKind K=I==Case%3 ? EInvaderKind::Heavy : I==0 ? EInvaderKind::Farmhand : static_cast<EInvaderKind>((Case/3)%6);auto* E=SpawnInvader(K,0);E->Column=(I+Case/6)%3;E->Progress=500-I*(Case%2 ? 70.f : 160.f);E->SetActorLocation(Left->ColumnPosition(E->Progress,E->Column));Last[I]=E->Progress;}
        bool All=false;
        for(int Frame=0;Frame<FMath::CeilToInt(180/Dt);++Frame){AdvanceQueues(Dt);All=true;
            for(int I=0;I<3;++I){auto* E=Invaders[I].Get();const bool Attacks=E->CanStrike(Sty);All&=Attacks;if(Attacks || E->Progress>Last[I]+1 || E->MoveVelocity.Size2D()>20){Last[I]=E->Progress;Still[I]=0;}else Still[I]+=Dt;
                if(Still[I]>3){Frozen=true;UE_LOG(LogTemp,Warning,TEXT("FULL_TRIO_STUCK case=%d time=%.2f member=%d role=%d progress=%.2f contact=%d slot=%d physical=%s nominal=%s"),Case,Frame*Dt,I,int(E->Kind),E->Progress,E->bInContact,E->ContactSlot,*E->GetActorLocation().ToCompactString(),*Left->ColumnPosition(E->Progress,E->Column).ToCompactString());}}
            if(All || Frozen)break;
        }
        const bool Good=All && !Frozen;EndToEnd&=Good;++FullCount;if(!Good)++Failures;
    }
    SmokeAssert(EndToEnd,FString::Printf(TEXT("level seven left route: %d full-route guard trios arrive without a three-second noncombat stall"),FullCount));Clear();Left->Destroy();
    Routes=OriginalRoutes;NextLaneOrder=OriginalOrder;Sty->SetActorLocation(StyLocation);State()->LivingInvaders=0;
    UE_LOG(LogTemp,Display,TEXT("CORNER_FAILURE_CASES %d"),Failures);FinishSmoke();return true;
}

#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

bool APigstyGameMode::RunMapStatsChecks()
{
    if(SmokeScenario!=TEXT("map-stats-basic"))return false;if(SmokeAge<.5f)return true;
    bTestUnlocks=true;State()->Corn=100000;State()->SetPhase(EPigstyPhase::Preparing);
    SmokeAssert(Balance->Maps.Num()==9 && Balance->Levels.Num()==15,TEXT("six late layouts and fifteen campaign levels available"));
    auto* Previous=DuplicateObject<UPigstyBalance>(Balance,this);Previous->CandidateVersion.Empty();Previous->BuildCampaign();bool Rosters=true,Early=true;
    for(int L=0;L<Balance->Levels.Num();++L){TArray<int> Before,After;for(const auto& W:Previous->Levels[L].Waves)for(const auto& E:W.Spawns)Before.Add(int(E.Kind)*10+E.Tier);for(const auto& W:Balance->Levels[L].Waves)for(const auto& E:W.Spawns)After.Add(int(E.Kind)*10+E.Tier);Before.Sort();After.Sort();Rosters&=After.Num()<=Before.Num();TArray<int> BossBefore,BossAfter;for(int Key:Before)if(Key%10==5)BossBefore.Add(Key);for(int Key:After)if(Key%10==5)BossAfter.Add(Key);Rosters&=BossBefore==BossAfter;if(L<9){for(int W=0;W<Balance->Levels[L].Waves.Num();++W){const auto& A=Previous->Levels[L].Waves[W].Spawns;const auto& B=Balance->Levels[L].Waves[W].Spawns;Early&=A.Num()==B.Num();for(int I=0;I<FMath::Min(A.Num(),B.Num());++I)Early&=(W<4 && A[I].Kind==EInvaderKind::Saboteur ? EInvaderKind::Farmhand : A[I].Kind)==B[I].Kind && A[I].Tier==B[I].Tier && A[I].Lane==B[I].Lane && A[I].AtTime==B[I].AtTime;}}}
    SmokeAssert(Rosters,TEXT("opening adjustments add no enemy bodies and preserve every boss"));SmokeAssert(Early,TEXT("levels one through nine preserve timings except early fire substitutions"));
    bool Footprints=true,Space=true,RouteFit=true;TArray<TSharedPtr<FJsonValue>> Maps;
    for(int M=0;M<Balance->Maps.Num();++M){const auto& Layout=Balance->Maps[M];TMap<FIntPoint,int> Occupied;
        for(int Lane=0;Lane<Layout.Routes.Num();++Lane){const auto& Spec=Layout.Routes[Lane];auto* Route=GetWorld()->SpawnActor<APigstyRoute>();Route->Configure(Lane,Balance->CellSize,Spec.Corners,Spec.WidthCells);Footprints&=Route->RoadCells.Num()==PigstyRules::RoadFootprint(Spec).Num();RouteFit&=FVector::Dist2D(Route->BandPosition(Route->Length(),0),PigstyRules::CellToWorld(Spec.Corners.Last(),Balance->CellSize))<1;
            for(auto C:Route->RoadCells){Footprints&=C.X>=Layout.Minimum.X && C.X<=Layout.Maximum.X && C.Y>=0 && C.Y<Layout.Maximum.Y;Occupied.Add(C,Lane);}
            for(float D=0;D<Route->Length();D+=35)for(int C=0;C<Route->ColumnCount();++C){const auto Cell=PigstyRules::WorldToCell(Route->ColumnPosition(D,C),Balance->CellSize);RouteFit&=Route->RoadCells.Contains(Cell);}
            Route->Destroy();}
        if(M>=3)for(int Lane=0;Lane<Layout.Routes.Num();++Lane){int Sites=0;for(int X=Layout.Minimum.X+1;X<Layout.Maximum.X;++X)for(int Y=5;Y<Layout.Maximum.Y;++Y){const FIntPoint C(X,Y);if(Occupied.Contains(C))continue;for(const auto& P:Occupied)if(P.Value==Lane && FMath::Abs(P.Key.X-X)+FMath::Abs(P.Key.Y-Y)<=2){++Sites;break;}}Space&=Sites>=8;}
        auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyMapLayout::StaticStruct(),&Layout,O,0,0);Maps.Add(MakeShared<FJsonValueObject>(O));
    }
    SmokeAssert(Footprints,TEXT("road footprint matches rendering and integer grid within each active map"));SmokeAssert(RouteFit,TEXT("all wide and narrow travel columns stay inside the road mask at bends"));SmokeAssert(Space,TEXT("every late-map road has at least eight full-cell nearby tower sites"));
    Invaders.Empty();Defenses.Empty();auto* R=Routes[0].Get();SmokeAssert(R->WidthCells==2,TEXT("wide-road check runs on level eleven"));
    R->Configure(0,200,{{6,18},{6,8},{11,8},{11,3}},2);
    const FIntPoint A(6,16),B(7,16);auto Build=[&](FIntPoint Cell){auto* D=GetWorld()->SpawnActor<APigstyDefense>(PigstyRules::CellToWorld(Cell,200),FRotator::ZeroRotator);D->Configure(this,EDefenseKind::HayBarricade,Cell);D->Lane=0;D->RouteDistance=R->DistanceForCell(Cell);D->SetActorTickEnabled(false);Defenses.Add(D);return D;};auto* W=Build(A);auto* E=SpawnInvader(EInvaderKind::Farmhand,0,1);E->SetActorTickEnabled(true);PlaceArrival(E,W->RouteDistance-650,1);State()->SetPhase(EPigstyPhase::WaveActive);
    AdvanceQueues(.05f);SmokeAssert(E->Column>=3 && !FirstBlocker(0,E->Progress,E->Column),TEXT("one wall leaves the other half passable"));
    for(int I=0;I<500;++I)AdvanceQueues(.05f);SmokeAssert(E->Progress>W->RouteDistance+40,TEXT("human actually passes the single wall without waiting"));
    auto* W2=Build(B);E->bInContact=E->bWallContact=false;E->ContactTarget.Reset();PlaceArrival(E,FMath::Min(W->RouteDistance,W2->RouteDistance)-500,4);for(int I=0;I<300;++I)AdvanceQueues(.05f);
    SmokeAssert(E->Progress<W2->RouteDistance-80 && E->ContactTarget==W2,TEXT("two walls stop both halves and select the corresponding wall"));
    for(int I=0;I<12;++I){auto* F=SpawnInvader(EInvaderKind::Farmhand,0,1);PlaceArrival(F,FMath::Min(W->RouteDistance,W2->RouteDistance)-350-(I/6)*100,I%6);}for(int I=0;I<180;++I)AdvanceQueues(.05f);SmokeAssert(W->ActiveMeleeCount<=6 && W2->ActiveMeleeCount<=6,TEXT("wide-road crowds respect six ordinary attackers independently per wall"));
    W->Health->ApplyDamage(100000);for(int I=0;I<500;++I)AdvanceQueues(.05f);bool Passed=true,Inside=true;for(APigstyInvader* F:Invaders)if(F && F->IsAlive()){Passed&=F->Progress>W2->RouteDistance+40;Inside&=R->RoadCells.Contains(PigstyRules::WorldToCell(F->GetActorLocation(),200)) || F->bInContact;}SmokeAssert(Passed,TEXT("a packed crowd uses the open half after one of two walls breaks"));SmokeAssert(Inside,TEXT("wide-road crowd bypass stays on the road"));
    Defenses.Empty();E->bInContact=E->bWallContact=false;E->Column=4;E->Progress=200;E->SetActorLocation(R->ColumnPosition(200,4)+FVector(12,0,0));E->MoveVelocity=FVector(0,-100,0);const auto Payload=Balance->Defense(EDefenseKind::PumpkinMortar).Stats(4,1);auto* Shot=GetWorld()->SpawnActor<APigstyProjectile>();Shot->Configure(this,E,true,Payload.Damage,Payload.Radius,false,4,1,1,1,&Payload,EPigstyWarheadKind::Fission);SmokeAssert(R->NearestProgress(Shot->LandingPosition())>E->Progress+350,TEXT("atomic landing predicts flight plus fuse along the route"));
    E->MoveVelocity=FVector::ZeroVector;auto* Still=GetWorld()->SpawnActor<APigstyProjectile>();Still->Configure(this,E,true,Payload.Damage,Payload.Radius,false,4,1,1,1,&Payload,EPigstyWarheadKind::Fission);SmokeAssert(FVector::Dist2D(Still->LandingPosition(),E->GetActorLocation())<1,TEXT("stationary atomic target retains its lateral position without over-leading"));Shot->Destroy();Still->Destroy();
    auto Out=MakeShared<FJsonObject>();Out->SetArrayField(TEXT("maps"),Maps);TArray<TSharedPtr<FJsonValue>> Levels;for(const auto& Stage:Balance->Levels){auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyLevel::StaticStruct(),&Stage,O,0,0);Levels.Add(MakeShared<FJsonValueObject>(O));}Out->SetArrayField(TEXT("levels"),Levels);FString JSON;auto Writer=TJsonWriterFactory<>::Create(&JSON);FJsonSerializer::Serialize(Out,Writer);FFileHelper::SaveStringToFile(JSON,*(FPaths::ProjectSavedDir()/TEXT("Validation/map-strength-campaign.json")));
    FinishSmoke();return true;
}

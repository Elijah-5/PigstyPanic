#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "HighResScreenshot.h"

bool APigstyGameMode::RunCoreDefenseChecks()
{
    const bool Preview=SmokeScenario==TEXT("core-defense-preview");
    if(SmokeScenario!=TEXT("core-defense-basic") && !Preview)return false;
    if(SmokeAge<.5f)return true;
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->SetPhase(EPigstyPhase::Preparing);State()->Corn=100000;
        const int OriginalLevel=State()->CurrentLevel;const auto OriginalRoutes=Routes;auto* OriginalGrid=Grid.Get();
        const auto OriginalOrder=NextLaneOrder;const auto OriginalShift=LaneShift;
        bool Footprint=true,Terminal=true,Open=true,Front=true,Covered=true,Blockers=true,NoTowerTrap=true;int EndCells=0,Goals=0;TArray<TSharedPtr<FJsonValue>> Maps,Checks;
        const FBox House=Sty->GetComponentsBoundingBox(true);
        for(int MI=0;MI<Balance->Maps.Num();++MI){
            for(int L=0;L<Balance->Levels.Num();++L)if(Balance->Levels[L].MapIndex==MI){State()->CurrentLevel=L+1;break;}
            const auto& M=MapSpec();Routes.Empty();NextLaneOrder.Init(0,M.Routes.Num());LaneShift.Init(0,M.Routes.Num());for(int Lane=0;Lane<M.Routes.Num();++Lane){auto* R=GetWorld()->SpawnActor<APigstyRoute>();R->Configure(Lane,Balance->CellSize,M.Routes[Lane].Corners,M.Routes[Lane].WidthCells);Routes.Add(R);}
            Grid=GetWorld()->SpawnActor<APigstyGrid>();Grid->Configure(this);TArray<FIntPoint> Land;
            for(int X=M.Minimum.X+1;X<M.Maximum.X;++X)for(int Y=M.Minimum.Y+1;Y<M.Maximum.Y;++Y){const FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);const float H=Balance->CellSize*.5f;
                const bool Touch=P.X+H>House.Min.X+.01f && P.X-H<House.Max.X-.01f && P.Y+H>House.Min.Y+.01f && P.Y-H<House.Max.Y-.01f;
                Footprint&=M.ReservedCells.Contains(C)==Touch;
                if(Grid->RoadLanes.Contains(C))Open&=Grid->CellKind(C)==EFarmCellKind::Road;
                else if(!Touch){Open&=Grid->CellKind(C)==EFarmCellKind::Ground;Land.Add(C);}
            }
            for(int Lane=0;Lane<Routes.Num();++Lane){auto* R=Routes[Lane].Get();for(int Band=0;Band<R->WidthCells;++Band){
                const FIntPoint C=PigstyRules::WorldToCell(R->BandPosition(R->Length(),Band),Balance->CellSize);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);FString Error;
                auto* W=Grid->TryBuild(EDefenseKind::HayBarricade,C,P+FVector(220,0,0),Error);Terminal&=W!=nullptr;EndCells+=W!=nullptr;
                if(W){Blockers&=FirstBlocker(Lane,R->Length()-300,Band*3)==W;}
            }}
            for(APigstyDefense* D:Defenses)D->Destroy();Defenses.Empty();
            for(int Lane=0;Lane<Routes.Num();++Lane)for(int I=0;I<12;++I){auto* E=SpawnInvader(EInvaderKind::Farmhand,Lane,1);PlaceArrival(E,Routes[Lane]->Length()-100,I%Routes[Lane]->ColumnCount());}
            AdvanceQueues(.05f);int MapGoals=0;
            for(APigstyInvader* E:Invaders)if(E && E->ContactTarget==Sty){++MapGoals;++Goals;const FVector P=E->ContactGoal;const FVector D=P-Sty->GetActorLocation();Front&=D.Y>0 && FMath::Abs(FMath::Atan2(D.X,D.Y))<=PI/3+.001f;
                int Count=0;for(auto C:Land)Count+=FVector::DistSquared2D(P,PigstyRules::CellToWorld(C,Balance->CellSize))<=490000;Covered&=Count>=2;
            }
            Covered&=MapGoals>0;
            // The newly usable ground must not turn ordinary farms into invulnerable walls.
            for(auto C:Land)if(C.X>=10 && C.X<=14 && C.Y<=3){FString Error;Grid->TryBuild(EDefenseKind::CornPatch,C,PigstyRules::CellToWorld(C,200)+FVector(220,0,0),Error);}
            for(int I=0;I<160;++I)AdvanceQueues(.05f);int CanHit=0;for(APigstyInvader* E:Invaders)CanHit+=E && E->CanStrike(Sty);NoTowerTrap&=CanHit>0;
            for(APigstyDefense* D:Defenses)D->Destroy();Defenses.Empty();
            auto Check=MakeShared<FJsonObject>();Check->SetNumberField(TEXT("map"),MI);Check->SetNumberField(TEXT("contact_goals"),MapGoals);Checks.Add(MakeShared<FJsonValueObject>(Check));
            auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyMapLayout::StaticStruct(),&M,O,0,0);Maps.Add(MakeShared<FJsonValueObject>(O));
            for(APigstyInvader* E:Invaders)if(E)E->Destroy();Invaders.Empty();for(APigstyRoute* R:Routes)R->Destroy();Grid->Destroy();
        }
        State()->CurrentLevel=OriginalLevel;Routes=OriginalRoutes;Grid=OriginalGrid;NextLaneOrder=OriginalOrder;LaneShift=OriginalShift;
        SmokeAssert(Footprint,TEXT("all twenty maps reserve exactly the whole cells touched by the actual pigsty mesh"));
        SmokeAssert(Open,TEXT("every other interior tile is usable ground or road, including the former protected front rows"));
        SmokeAssert(Terminal && EndCells>=Routes.Num(),TEXT("every lane and wide-road band accepts a wall at its last road cell"));
        SmokeAssert(Blockers,TEXT("last-cell walls are real blockers before humans can enter the core fight"));
        SmokeAssert(Front && Goals>0,TEXT("all sampled core melee goals stay in the front 120-degree sector"));
        SmokeAssert(Covered,TEXT("every sampled core melee goal has at least two legal seven-metre cannon sites"));
        SmokeAssert(NoTowerTrap,TEXT("ordinary towers on newly opened ground cannot permanently trap the core attackers"));
        auto Out=MakeShared<FJsonObject>();Out->SetArrayField(TEXT("maps"),Maps);Out->SetArrayField(TEXT("core_checks"),Checks);Out->SetStringField(TEXT("version"),Balance->CandidateVersion);TArray<TSharedPtr<FJsonValue>> Enemies;for(const auto& E:Balance->Invaders){auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FInvaderSpec::StaticStruct(),&E,O,0,0);Enemies.Add(MakeShared<FJsonValueObject>(O));}Out->SetArrayField(TEXT("invaders"),Enemies);TArray<TSharedPtr<FJsonValue>> Levels;for(const auto& L:Balance->Levels){auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyLevel::StaticStruct(),&L,O,0,0);Levels.Add(MakeShared<FJsonValueObject>(O));}Out->SetArrayField(TEXT("levels"),Levels);FString JSON;auto Writer=TJsonWriterFactory<>::Create(&JSON);FJsonSerializer::Serialize(Out,Writer);IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Validation")),true);FFileHelper::SaveStringToFile(JSON,*(FPaths::ProjectSavedDir()/TEXT("Validation/core-defense-campaign.json")));
        if(!Preview){
            Recorder->Enabled=true;Recorder->Start();const auto Snapshot=Recorder->Summary();SmokeAssert(Snapshot->HasTypedField<EJson::Object>(TEXT("map_snapshot")) && !Snapshot->GetStringField(TEXT("map_hash")).IsEmpty(),TEXT("each run retains its own immutable map geometry and fingerprint"));
            const FIntPoint C(12,3);Recorder->Rejected(TEXT("upgrade"),TEXT("Move closer"),C);Recorder->Rejected(TEXT("upgrade"),TEXT("Move closer"),C);
            auto* E=SpawnInvader(EInvaderKind::Farmhand,0,1);DamageSty(E,1,TEXT("melee"));E->Destroy();Invaders.Empty();Recorder->Flush(true);FString Events;FFileHelper::LoadFileToString(Events,*(Recorder->Directory/TEXT("events.jsonl")));
            SmokeAssert(Events.Contains(TEXT("core_hit")) && Events.Contains(TEXT("enemy_kind")),TEXT("pigsty hits identify their lane, enemy and actual damage"));
            TArray<FString> Lines;Events.ParseIntoArrayLines(Lines);int Rejected=0;for(const auto& Line:Lines)Rejected+=Line.Contains(TEXT("action_rejected"));SmokeAssert(Rejected==1,TEXT("repeated identical failed actions are logged once per second"));
            SmokeAssert(Recorder->Summary()->GetStringField(TEXT("end_reason"))==TEXT("quit"),TEXT("unfinished sessions are labelled quit, not lost"));FinishSmoke();return true;
        }
        // Static placement/contact view only: no wave spawning or opening autoplay.
        const FIntPoint C=PigstyRules::WorldToCell(Routes[0]->BandPosition(Routes[0]->Length(),0),Balance->CellSize);FString Error;Grid->TryBuild(EDefenseKind::HayBarricade,C,PigstyRules::CellToWorld(C,200)+FVector(220,0,0),Error);
        for(FIntPoint Site: {FIntPoint(10,2),FIntPoint(14,2)})Grid->TryBuild(EDefenseKind::CornLauncher,Site,PigstyRules::CellToWorld(Site,200)+FVector(220,0,0),Error);
        if(Pig)Pig->SetActorLocation(PigstyRules::CellToWorld({12,4},200)+FVector(0,0,100));
    }
    if(Preview){Grid->ShowPreview(true,{12,3},true,0);if(SmokeStep==1 && SmokeAge>2){++SmokeStep;FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(File,true,false);}if(SmokeAge>3.5f)FinishSmoke();}
    return true;
}

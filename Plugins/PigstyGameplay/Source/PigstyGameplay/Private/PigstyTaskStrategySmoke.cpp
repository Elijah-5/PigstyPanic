#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "HighResScreenshot.h"
#include "Kismet/GameplayStatics.h"

bool APigstyGameMode::RunTaskStrategyChecks()
{
    const bool Preview=SmokeScenario==TEXT("task-preview") || SmokeScenario==TEXT("task-timed-preview");
    if(SmokeScenario!=TEXT("task-strategy-basic") && !Preview)return false;if(SmokeAge<.5f)return true;
    auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController());auto* UI=PC ? PC->Interface.Get() : nullptr;
    if(Preview){
        if(SmokeStep==0){++SmokeStep;State()->SetPhase(EPigstyPhase::Preparing);State()->Wave=0;ConfigureFieldObjectives();if(SmokeScenario==TEXT("task-timed-preview")){State()->Wave=2;State()->SetPhase(EPigstyPhase::WaveActive);FieldWaveTime=25;bFieldWindow=true;FieldChoice=0;SpawnIndex=0;SpawnSchedule={EInvaderKind::Farmhand};SpawnEntries.Empty();Spawned.Init(false,1);SpawnClock=MAX_flt;}if(UI){UI->OpenTaskPanel(0);UI->UpdateTaskLayers(0);}if(Pig && !FieldPoints.IsEmpty())Pig->SetActorLocation(FieldPoints[0]+FVector(0,100,100));return true;}
        if(SmokeStep==1 && SmokeAge>3){++SmokeStep;FString File;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),File);FScreenshotRequest::RequestScreenshot(File,true,false);}
        if(SmokeAge>4.5f){SmokeAssert(UI && UI->TaskOpen && !GetWorld()->IsPaused(),TEXT("click-expanded task stays readable without pausing combat"));FinishSmoke();}return true;
    }
    bool Bounds=true,Separate=true,Fit=true,Coverage=true,Space=true,Distinct=true;TArray<TSharedPtr<FJsonValue>> Maps,Zones;
    const FVector Origin=PigstyRules::CellToWorld({0,0},Balance->CellSize);
    for(int MI=0;MI<Balance->Maps.Num();++MI){const auto& M=Balance->Maps[MI];TSet<FIntPoint> Mask;TArray<APigstyRoute*> RR;
        for(int Lane=0;Lane<M.Routes.Num();++Lane){auto* R=GetWorld()->SpawnActor<APigstyRoute>();R->Configure(Lane,200,M.Routes[Lane].Corners,M.Routes[Lane].WidthCells);RR.Add(R);for(auto C:R->RoadCells){Separate&=!Mask.Contains(C);Mask.Add(C);Bounds&=C.X>=M.Minimum.X && C.X<=M.Maximum.X && C.Y>=0 && C.Y<M.Maximum.Y;}
            for(float D=0;D<R->Length();D+=35)for(int C=0;C<R->ColumnCount();++C)Fit&=R->RoadCells.Contains(PigstyRules::WorldToCell(R->ColumnPosition(D,C),200));}
        auto Legal=[&](FIntPoint C){return C.X>M.Minimum.X && C.X<M.Maximum.X && C.Y>=4 && C.Y<M.Maximum.Y && PigstyRules::InBounds(C) && !Mask.Contains(C);};
        for(int ZI=0;ZI<M.StrategyZones.Num();++ZI){const auto& Z=M.StrategyZones[ZI];int Valid=0;float Best=0;
            for(auto C:Z.Sites){if(!Legal(C))continue;bool Patch=false;for(int X=C.X-1;X<=C.X;++X)for(int Y=C.Y-1;Y<=C.Y;++Y)Patch|=Legal({X,Y}) && Legal({X+1,Y}) && Legal({X,Y+1}) && Legal({X+1,Y+1});if(!Patch)continue;
                float Both=MAX_flt;for(int Lane:{Z.LaneA,Z.LaneB}){auto* R=RR[Lane];float Seen=0;const FVector P=PigstyRules::CellToWorld(C,200);for(float D=0;D<R->Length();D+=35){const float Step=FMath::Min(35.f,R->Length()-D);const float At=D+Step*.5f;const float GridY=(R->Position(At).Y-Origin.Y)/200;if(GridY<Z.MinimumY-.25f || GridY>Z.MaximumY+.25f)continue;int Count=0;for(int Col=0;Col<R->ColumnCount();++Col)Count+=FVector::DistSquared2D(P,R->ColumnPosition(At,Col))<=490000;Seen+=Step*Count/R->ColumnCount()/100;}Both=FMath::Min(Both,Seen);}Best=FMath::Max(Best,Both);if(Both>=5.95f)++Valid;}
            Coverage&=Valid>=2;Space&=Valid>=2;auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("map"),MI);O->SetStringField(TEXT("stage"),Z.Label);O->SetNumberField(TEXT("shared_sites"),Valid);O->SetNumberField(TEXT("best_window_m"),Best);O->SetNumberField(TEXT("lane_a"),Z.LaneA);O->SetNumberField(TEXT("lane_b"),Z.LaneB);Zones.Add(MakeShared<FJsonValueObject>(O));if(Valid<2)UE_LOG(LogTemp,Warning,TEXT("STRATEGY_ZONE map=%d stage=%s sites=%d best=%.3f"),MI,*Z.Label,Valid,Best);
            for(int J=0;J<ZI;++J)Distinct&=FVector2D::Distance(FVector2D(Z.Cell),FVector2D(M.StrategyZones[J].Cell))>=3;
        }
        for(auto* R:RR)R->Destroy();auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyMapLayout::StaticStruct(),&M,O,0,0);Maps.Add(MakeShared<FJsonValueObject>(O));
    }
    SmokeAssert(Bounds && Separate,TEXT("all nine maps use bounded full-cell roads with no shared road tiles"));SmokeAssert(Fit,TEXT("all travel columns remain on the road at every sampled bend"));SmokeAssert(Coverage && Space,TEXT("each front middle rear zone has two legal shared sites and a two-by-two building patch"));SmokeAssert(Distinct,TEXT("front middle rear strategy centers stay at least six metres apart"));
    auto Export=MakeShared<FJsonObject>();Export->SetArrayField(TEXT("maps"),Maps);Export->SetArrayField(TEXT("coverage"),Zones);FString JSON;auto Writer=TJsonWriterFactory<>::Create(&JSON);FJsonSerializer::Serialize(Export,Writer);const FString Path=FPaths::ProjectSavedDir()/TEXT("Validation/task-strategy-maps.json");IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);FFileHelper::SaveStringToFile(JSON,*Path);
    State()->CurrentLevel=10;State()->Wave=0;State()->SetPhase(EPigstyPhase::Preparing);ConfigureFieldObjectives();auto V=FieldTaskView();SmokeAssert(V.State==EPigstyFieldTaskState::Active && V.Goal==4 && V.NextReward==30,TEXT("forward view explains the first four-kill payout before battle"));FieldKills=4;FieldReward=30;V=FieldTaskView();SmokeAssert(V.Goal==8 && V.Progress==4 && V.Reward==30,TEXT("first payout advances the same task to eight defeats and retains earned corn"));State()->Wave=2;V=FieldTaskView();SmokeAssert(V.State==EPigstyFieldTaskState::Ended && V.Goal==8,TEXT("completed wave two closes the forward opportunity with final progress"));
    State()->CurrentLevel=11;State()->Wave=2;State()->SetPhase(EPigstyPhase::WaveActive);ConfigureFieldObjectives();FieldWaveTime=19;V=FieldTaskView();SmokeAssert(V.State==EPigstyFieldTaskState::Waiting && V.Timing.Contains(TEXT("1s")),TEXT("timed harvest explains when the next crop appears"));FieldWaveTime=20;V=FieldTaskView();SmokeAssert(V.State==EPigstyFieldTaskState::Active && V.Remaining==25,TEXT("timed active view exposes the real twenty-five-second deadline"));FieldWindowWave=2;FieldReward=30;V=FieldTaskView();SmokeAssert(V.State==EPigstyFieldTaskState::Waiting && V.Site==1 && V.Timing.Contains(TEXT("4")),TEXT("first timed payout shows the second crop at wave four"));State()->Wave=4;FieldWaveTime=45;V=FieldTaskView();SmokeAssert(V.State==EPigstyFieldTaskState::Ended && V.Reward==30,TEXT("missed final window clearly ends while retaining partial rewards"));
    if(UI){State()->CurrentLevel=10;State()->Wave=0;State()->SetPhase(EPigstyPhase::Preparing);ConfigureFieldObjectives();UI->UpdateTaskLayers(0);UI->TaskEntry->OnClicked.Broadcast();SmokeAssert(UI->TaskOpen && !GetWorld()->IsPaused(),TEXT("clicking the task button opens details without pausing"));PC->TogglePause();SmokeAssert(!UI->TaskOpen && !GetWorld()->IsPaused(),TEXT("first Escape closes only the task panel"));UI->OpenTaskPanel(0);SmokeAssert(FieldLocatedSite==0 && FieldLocateUntil>GetWorld()->GetTimeSeconds(),TEXT("locate highlights a site without teleporting the player"));UI->TaskClosed();SmokeAssert(!UI->TaskOpen,TEXT("close control returns to compact task entry"));UI->UpdateTaskLayers(0);UI->TaskBannerUntil=GetWorld()->GetTimeSeconds()+1;const float Until=UI->TaskBannerUntil;UI->UpdateTaskLayers(0);SmokeAssert(UI->TaskBannerUntil==Until,TEXT("unchanged task state never repeats the appearance notification"));UI->OpenTaskPanel();PC->ConfirmBuild();SmokeAssert(!UI->TaskOpen && Defenses.IsEmpty(),TEXT("outside click closes task and consumes the action before building"));State()->CurrentLevel=11;State()->Wave=2;State()->SetPhase(EPigstyPhase::WaveActive);ConfigureFieldObjectives();FieldWaveTime=21;UI->OpenTaskPanel();UpdateFieldObjectives(1);SmokeAssert(UI->TaskOpen && FieldWaveTime==22 && !GetWorld()->IsPaused(),TEXT("task countdown keeps running while the small task panel is open"));UI->TaskClosed();}
    FinishSmoke();return true;
}

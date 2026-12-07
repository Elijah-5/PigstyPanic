#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunRoadGridChecks()
{
    if(SmokeScenario!=TEXT("road-grid") && SmokeScenario!=TEXT("frontend-save-home"))return false;if(!Pig || SmokeAge<.3f)return true;
    if(SmokeScenario==TEXT("frontend-save-home")){
        if(SmokeStep==0){++SmokeStep;auto* PC=Cast<APigstyController>(Pig->GetController());PC->Interface->Frontend->Open(EPigstyPage::Home);return true;}
        if(SmokeStep==1 && SmokeAge>1){++SmokeStep;FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/TEXT("MacSaveSlots.png"),true,false);}
        if(SmokeStep==2 && SmokeAge>1.3f)FinishSmoke();return true;
    }
    if(SmokeStep++)return true;bTestUnlocks=true;State()->Corn=5000;
    TArray<UStaticMeshComponent*> Parts;GetComponents(Parts);bool Width=true;int Count=0;
    for(auto* C:Parts)if(C->ComponentHasTag(TEXT("RoadTile"))){const FVector S=C->GetComponentScale();Width&=FMath::IsNearlyEqual(float(S.X*100),Balance->CellSize,.1f) && FMath::IsNearlyEqual(float(S.Y*100),Balance->CellSize,.1f);++Count;}
    SmokeAssert(Width && Count>0,TEXT("visible road tiles are exactly one construction cell wide"));
    auto OriginalRoutes=Routes;auto* OriginalGrid=Grid.Get();
    for(int M=0;M<Balance->Maps.Num();++M){
        Routes.Empty();for(int Lane=0;Lane<Balance->Maps[M].Routes.Num();++Lane){auto* R=GetWorld()->SpawnActor<APigstyRoute>();R->Configure(Lane,Balance->CellSize,Balance->Maps[M].Routes[Lane].Corners);Routes.Add(R);}
        Grid=GetWorld()->SpawnActor<APigstyGrid>();Grid->Configure(this);bool Buildable=true,Roads=true;int Land=0;
        for(int X=1;X<23;++X)for(int Y=4;Y<19;++Y){const FIntPoint Cell(X,Y);const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);
            if(Grid->RoadLanes.Contains(Cell))Roads&=Grid->CellKind(Cell)==EFarmCellKind::Road && !Grid->ValidatePlacement(EDefenseKind::CornLauncher,Cell,P+FVector(220,0,0)).IsEmpty() && Grid->ValidatePlacement(EDefenseKind::HayBarricade,Cell,P+FVector(220,0,0)).IsEmpty();
            else {++Land;Buildable&=Grid->ValidatePlacement(EDefenseKind::CornLauncher,Cell,P+FVector(220,0,0)).IsEmpty();}}
        SmokeAssert(Buildable && Land>100,FString::Printf(TEXT("map %d: every free off-road cell accepts a tower, without hidden shoulders"),M+1));
        SmokeAssert(Roads,FString::Printf(TEXT("map %d: each road cell accepts one hay wall and rejects ordinary towers"),M+1));
        for(APigstyRoute* R:Routes)R->Destroy();Grid->Destroy();
    }
    Routes=OriginalRoutes;Grid=OriginalGrid;bool Columns=true;
    for(int C=0;C<3;++C)Columns&=FVector::Dist2D(Routes[0]->ColumnPosition(0,C),Routes[0]->Position(0))+65<=Balance->CellSize*.5f;
    SmokeAssert(Columns,TEXT("staggered column centers and largest body radius fit inside one road cell"));
    FIntPoint Cell;for(const auto& Pair:Grid->RoadLanes)if(Pair.Key.Y>7 && Pair.Key.Y<15){Cell=Pair.Key;break;}
    const FVector At=PigstyRules::CellToWorld(Cell,Balance->CellSize);FString Error;auto* Wall=Grid->TryBuild(EDefenseKind::HayBarricade,Cell,At+FVector(220,0,0),Error);
    SmokeAssert(Wall && FirstBlocker(Wall->Lane,Wall->RouteDistance-100)==Wall,TEXT("one placed hay wall blocks the complete route for every column"));
    FinishSmoke();return true;
}

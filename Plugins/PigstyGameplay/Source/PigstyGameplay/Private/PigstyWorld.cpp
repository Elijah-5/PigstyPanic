#include "PigstyWorld.h"
#include "Dom/JsonObject.h"
#include "PigstyEffects.h"
#include "PigstyPlayer.h"
#include "PigstyAnim.h"
#include "PigstyBalanceAudit.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Sound/SoundBase.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSingleNodeInstance.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

namespace
{
    const FLinearColor Wood(.28f,.115f,.055f), Dark(.055f,.048f,.045f), Skin(.75f,.44f,.27f);
    APigstyGameMode* Mode(const AActor* A) { return A ? Cast<APigstyGameMode>(A->GetWorld()->GetAuthGameMode()) : nullptr; }
    USceneComponent* Pivot(AActor* Owner, USceneComponent* Parent, FVector Position)
    {
        auto* P = NewObject<USceneComponent>(Owner);
        P->SetupAttachment(Parent); P->SetRelativeLocation(Position); P->RegisterComponent(); return P;
    }
    void RectangularPath(TArray<FIntPoint>& Cells, const TArray<FIntPoint>& Corners)
    {
        Cells.Add(Corners[0]);
        for (int32 I=1; I<Corners.Num(); ++I)
        {
            FIntPoint P = Cells.Last();
            while (P!=Corners[I])
            {
                P.X += FMath::Sign(Corners[I].X-P.X);
                P.Y += FMath::Sign(Corners[I].Y-P.Y);
                Cells.Add(P);
            }
        }
    }
}

UStaticMeshComponent* PigstyVisual::Part(AActor* Owner, USceneComponent* Parent, const TCHAR* Shape,
    FVector P, FVector Scale, FLinearColor Color, FRotator Rotation)
{
    auto* Mesh = NewObject<UStaticMeshComponent>(Owner);
    Mesh->SetupAttachment(Parent);
    const FString Path = FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Path));
    Mesh->SetRelativeLocation(P); Mesh->SetRelativeScale3D(Scale); Mesh->SetRelativeRotation(Rotation);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->RegisterComponent(); Tint(Mesh, Color); return Mesh;
}
void PigstyVisual::Tint(UStaticMeshComponent* Part, FLinearColor Color)
{
    auto* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Pigsty/Materials/M_Farm.M_Farm"));
    if (!Base) Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Material = UMaterialInstanceDynamic::Create(Base, Part);
    Material->SetVectorParameterValue(TEXT("Tint"), Color);
    Material->SetVectorParameterValue(TEXT("Color"), Color);
    Part->SetMaterial(0, Material);
}

void UPigstyHealth::Initialize(float Value)
{
    Maximum=FMath::Max(1.f, Value); Current=Maximum; OnChanged.Broadcast(Current,Maximum);
}
void UPigstyHealth::ApplyDamage(float Amount)
{
    if (!IsAlive() || Amount<=0 || !FMath::IsFinite(Amount)) return;
    if(auto* D=Cast<APigstyDefense>(GetOwner()))if(D->Kind==EDefenseKind::HayBarricade)D->RecentDamageRemaining=5.f;
    const float Before=Current;bool Rescued=false;
    if(auto* D=Cast<APigstyDefense>(GetOwner())){
        const float Now=GetWorld()->GetTimeSeconds();D->RecentDamage.RemoveAll([&](FVector2D V){return V.X<Now-3;});D->RecentDamage.Add(FVector2D(Now,Amount));
        if(auto* G=Cast<APigstyGameMode>(GetWorld()->GetAuthGameMode()))Rescued=G->TryNectarHealing(D,Amount);
    }
    if(!Rescued)Current=FMath::Max(0.f,Before-Amount);
    const float Taken=Rescued ? Amount : Before-Current;
    if(auto* R=PigstyTelemetry::Get(this))R->DefenseDamage(this,Taken);
    if(PigstyAudit::Enabled())PigstyAudit::DefenseDamage(this,Taken);
    OnChanged.Broadcast(Current,Maximum);
    if(Current>0)if(auto* D=Cast<APigstyDefense>(GetOwner()))if(auto* G=Cast<APigstyGameMode>(GetWorld()->GetAuthGameMode()))G->TryNectarHealing(D);
    if (Current<=0) OnDepleted.Broadcast();
}
float UPigstyHealth::Heal(float Amount){return HealFrom(Amount,0,TEXT("Unattributed"));}
float UPigstyHealth::HealFrom(float Amount,uint32 Source,FName Reason)
{
    if(!IsAlive() || Amount<=0 || !FMath::IsFinite(Amount))return 0;
    const float Before=Current;Current=FMath::Min(Maximum,Current+Amount);
    if(Current>Before)OnChanged.Broadcast(Current,Maximum);
    if(PigstyAudit::Enabled())PigstyAudit::Healing(this,Amount,Current-Before);
    if(auto* R=PigstyTelemetry::Get(this))R->Healing(this,Amount,Current-Before,Source,Reason);
    return Current-Before;
}
void UPigstyHealth::UpgradeMaximum(float Value)
{
    if (!IsAlive() || Value<=Maximum) return;
    Current+=Value-Maximum; Maximum=Value; OnChanged.Broadcast(Current,Maximum);
}
bool APigstyGameState::TrySpendCorn(int32 Amount)
{
    if (!PigstyRules::IsAffordable(Corn,Amount)) return false;
    Corn=FMath::Max(0,Corn-Amount);if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("spend"),0,Amount); OnCornChanged.Broadcast(Corn); return true;
}
void APigstyGameState::AddCorn(int32 Amount)
{
    if (Amount<=0) return;
    if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("income"),0,Amount);
    Corn=int32(FMath::Min<int64>(int64(Corn)+Amount,MAX_int32));
    OnCornChanged.Broadcast(Corn);
}
void APigstyGameState::SetPhase(EPigstyPhase Value)
{
    if (Phase==Value) return;
    Phase=Value; OnPhaseChanged.Broadcast(Phase);
}

APigstyRoute::APigstyRoute()
{
    Spline=CreateDefaultSubobject<USplineComponent>(TEXT("FixedRoute")); SetRootComponent(Spline);
}
void APigstyRoute::Configure(int32 InLane,float Size,const TArray<FIntPoint>& Input,int32 Width)
{
    Lane=InLane;WidthCells=FMath::Clamp(Width,1,2);Cells.Empty();RoadCells.Empty();PrimaryCorners.Empty();SecondaryCorners.Empty();
    TArray<FIntPoint> Corners=Input;if(Corners.IsEmpty())Corners=Lane==0 ? TArray<FIntPoint>{{2,18},{2,15},{5,15},{5,11},{8,11},{8,6},{10,6},{10,3},{11,3}} : TArray<FIntPoint>{{21,18},{21,15},{18,15},{18,11},{15,11},{15,6},{13,6},{13,3}};
    RectangularPath(Cells,Corners);for(auto C:Cells)RoadCells.Add(C);
    auto Normal=[](FIntPoint D){return FIntPoint(-FMath::Sign(D.Y),FMath::Sign(D.X));};TArray<FIntPoint> Secondary;
    for(int I=0;I<Corners.Num();++I){
        // Offset to the right of travel. Both bands stay on full integer cells.
        FIntPoint N;if(I==0)N=Normal(Corners[1]-Corners[0]);else if(I==Corners.Num()-1)N=Normal(Corners[I]-Corners[I-1]);else{const FIntPoint A=Normal(Corners[I]-Corners[I-1]),B=Normal(Corners[I+1]-Corners[I]);N=A==B ? A : A+B;}
        Secondary.Add(Corners[I]+N*(WidthCells-1));PrimaryCorners.Add(PigstyRules::CellToWorld(Corners[I],Size));SecondaryCorners.Add(PigstyRules::CellToWorld(Secondary.Last(),Size));}
    FPigstyRouteLayout Footprint;Footprint.Corners=Corners;Footprint.WidthCells=WidthCells;RoadCells=PigstyRules::RoadFootprint(Footprint);
    Spline->ClearSplinePoints(false);for(int I=0;I<Corners.Num();++I){Spline->AddSplinePoint((PrimaryCorners[I]+SecondaryCorners[I])*.5f,ESplineCoordinateSpace::World,false);Spline->SetSplinePointType(I,ESplinePointType::Linear,false);}Spline->UpdateSpline();
}
float APigstyRoute::Length() const {return Spline->GetSplineLength();}
FVector APigstyRoute::Position(float Distance) const {return Spline->GetLocationAtDistanceAlongSpline(FMath::Clamp(Distance,0.f,Length()),ESplineCoordinateSpace::World);}
FVector APigstyRoute::BandPosition(float Distance,int32 Band) const
{
    if(PrimaryCorners.Num()<2)return Position(Distance);const float Key=Spline->GetInputKeyValueAtDistanceAlongSpline(FMath::Clamp(Distance,0.f,Length()));const int I=FMath::Clamp(FMath::FloorToInt(Key),0,PrimaryCorners.Num()-2);const float T=FMath::Clamp(Key-I,0.f,1.f);const auto& Points=Band==1 && WidthCells==2 ? SecondaryCorners : PrimaryCorners;return FMath::Lerp(Points[I],Points[I+1],T);
}
FVector APigstyRoute::ColumnPosition(float Distance,int32 Column) const
{
    Column=FMath::Clamp(Column,0,ColumnCount()-1);FVector D=Position(Distance+50)-Position(Distance-50);D.Z=0;D.Normalize();return BandPosition(Distance,Column/3)+FVector(-D.Y,D.X,0)*((Column%3-1)*34.f);
}
int32 APigstyRoute::BandForCell(FIntPoint Cell,float Size) const
{
    if(WidthCells==1)return 0;const FVector P=PigstyRules::CellToWorld(Cell,Size);return FVector::DistSquared2D(P,BandPosition(NearestBandProgress(P,1),1))<FVector::DistSquared2D(P,BandPosition(NearestBandProgress(P,0),0)) ? 1 : 0;
}
float APigstyRoute::NearestBandProgress(FVector P,int32 Band) const
{
    const auto& Points=Band==1 && WidthCells==2 ? SecondaryCorners : PrimaryCorners;float Best=MAX_flt,Result=0;
    for(int I=1;I<Points.Num();++I){const FVector D=Points[I]-Points[I-1];const float T=FMath::Clamp(float(FVector::DotProduct(P-Points[I-1],D)/FMath::Max(1.,D.SizeSquared2D())),0.f,1.f);const float Dist=FVector::DistSquared2D(P,Points[I-1]+D*T);if(Dist<Best){Best=Dist;Result=FMath::Lerp(Spline->GetDistanceAlongSplineAtSplinePoint(I-1),Spline->GetDistanceAlongSplineAtSplinePoint(I),T);}}return Result;
}
float APigstyRoute::NearestProgress(FVector P) const {return Spline->GetDistanceAlongSplineAtSplineInputKey(Spline->FindInputKeyClosestToWorldLocation(P));}
bool APigstyRoute::IsBend(float D) const
{
    const FVector Before=(Position(D)-Position(D-150)).GetSafeNormal();const FVector After=(Position(D+150)-Position(D)).GetSafeNormal();
    return FVector::DotProduct(Before,After)<.95f;
}
float APigstyRoute::DistanceForCell(FIntPoint Cell) const
{
    return RoadCells.Contains(Cell) ? NearestBandProgress(PigstyRules::CellToWorld(Cell,200),BandForCell(Cell,200)) : -1;
}

APigstyGrid::APigstyGrid()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Grid")));
}
void APigstyGrid::Configure(APigstyGameMode* InGame)
{
    Game=InGame; Size=Game->Balance->CellSize;
    for (APigstyRoute* R : Game->Routes)
        for (FIntPoint Cell : R->RoadCells) RoadLanes.Add(Cell,R->Lane);
    const auto& M=Game->MapSpec();const FVector A=PigstyRules::CellToWorld(M.Minimum,Size),B=PigstyRules::CellToWorld(M.Maximum,Size);
    for(int X=M.Minimum.X;X<=M.Maximum.X+1;++X)GridLines.Add(PigstyVisual::Part(this,RootComponent,TEXT("Cube"),FVector((X-12)*Size,(A.Y+B.Y)*.5f,7),FVector(.018f,(M.Maximum.Y-M.Minimum.Y+1)*2,.018f),FLinearColor(.65f,.76f,.48f)));
    for(int Y=M.Minimum.Y;Y<=M.Maximum.Y+1;++Y)GridLines.Add(PigstyVisual::Part(this,RootComponent,TEXT("Cube"),FVector((A.X+B.X)*.5f,(Y-10)*Size,7),FVector((M.Maximum.X-M.Minimum.X+1)*2,.018f,.018f),FLinearColor(.65f,.76f,.48f)));
    for(auto C:M.ReservedCells)for(float Angle:{45.f,-45.f})ReservedMarks.Add(PigstyVisual::Part(this,RootComponent,TEXT("Cube"),PigstyRules::CellToWorld(C,Size)+FVector(0,0,9),FVector(2.5f,.045f,.015f),FLinearColor(.7f,.28f,.2f),FRotator(0,Angle,0)));
    Preview=PigstyVisual::Part(this,RootComponent,TEXT("Cube"),FVector(0,0,-100),FVector(1.86f,1.86f,.07f),FLinearColor::Green);
    ShowPreview(false,FIntPoint::ZeroValue,false,0);
}
EFarmCellKind APigstyGrid::CellKind(FIntPoint Cell) const
{
    const auto& M=Game->MapSpec();if(!PigstyRules::InBounds(Cell) || Cell.X<=M.Minimum.X || Cell.X>=M.Maximum.X || Cell.Y<=M.Minimum.Y || Cell.Y>=M.Maximum.Y || M.ReservedCells.Contains(Cell))return EFarmCellKind::Blocked;
    if(RoadLanes.Contains(Cell))return EFarmCellKind::Road;
    return EFarmCellKind::Ground;
}
APigstyDefense* APigstyGrid::DefenseAt(FIntPoint Cell) const
{
    const auto* D=Occupants.Find(Cell); return D && D->IsValid() ? D->Get() : nullptr;
}
FString APigstyGrid::ValidatePlacement(EDefenseKind Kind,FIntPoint Cell,FVector Builder) const
{
    if (!Game || !Game->IsPlayable()) return TEXT("Start a game first");
    if (static_cast<uint8>(Kind)>=PigstyDefenseCount) return TEXT("Unknown defense.");
    if(GetWorld()->IsPaused())return TEXT("Resume before building");
    if(!Game->DefenseUnlocked(Kind))return TEXT("Blueprint locked");
    const auto Type=CellKind(Cell);
    if (Type==EFarmCellKind::Blocked) return Game->MapSpec().ReservedCells.Contains(Cell) ? TEXT("Pigsty footprint - build outside the marked cells") : TEXT("Farm boundary");
    if (Kind==EDefenseKind::HayBarricade && Type!=EFarmCellKind::Road) return TEXT("Place hay on the path");
    if (Kind!=EDefenseKind::HayBarricade && Type!=EFarmCellKind::Ground) return TEXT("Place beside the path");
    if (DefenseAt(Cell)) return TEXT("Cell occupied");
    const FVector P=PigstyRules::CellToWorld(Cell,Size);
    if (FVector::DistSquared2D(P,Builder)>FMath::Square(Game->Balance->BuildRange)) return TEXT("Move closer (6 m)");
    if (FVector::DistSquared2D(P,Builder)<FMath::Square(70.f)) return TEXT("Step out of this cell");
    if (Kind==EDefenseKind::HayBarricade)
        for (const APigstyInvader* E : Game->Invaders)
            if (E && E->IsAlive() && FMath::Abs(E->GetActorLocation().X-P.X)<Size*.5f+40 && FMath::Abs(E->GetActorLocation().Y-P.Y)<Size*.5f+40)
                return TEXT("Wait for the invader to pass");
    if (!PigstyRules::IsAffordable(Game->State()->Corn,Game->Balance->Defense(Kind).Cost)) return TEXT("Not enough corn.");
    return FString();
}
APigstyDefense* APigstyGrid::TryBuild(EDefenseKind Kind,FIntPoint Cell,FVector Builder,FString& Error)
{
    Error=ValidatePlacement(Kind,Cell,Builder); if (!Error.IsEmpty()) return nullptr;
    const int32 Cost=Game->Balance->Defense(Kind).Cost;
    if (!Game->State()->TrySpendCorn(Cost)) { Error=TEXT("Not enough corn."); return nullptr; }
    const FTransform T(FRotator::ZeroRotator,PigstyRules::CellToWorld(Cell,Size));
    auto* Defense=GetWorld()->SpawnActorDeferred<APigstyDefense>(APigstyDefense::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Defense) { Game->State()->AddCorn(Cost); Error=TEXT("Construction failed; corn returned."); return nullptr; }
    Occupants.Add(Cell,Defense);
    Defense->Configure(Game,Kind,Cell);
    UGameplayStatics::FinishSpawningActor(Defense,T);
    Game->Defenses.Add(Defense);
    Game->Burst(T.GetLocation()+FVector(0,0,80),Game->Balance->Defense(Kind).Color,1.5f);
    if(Game->Recorder)Game->Recorder->Stage(Defense,TEXT("build"));
    Game->PlaySound(TEXT("build"));
    return Defense;
}
void APigstyGrid::Release(FIntPoint Cell,APigstyDefense* Defense)
{
    if (DefenseAt(Cell)==Defense) Occupants.Remove(Cell);
}
void APigstyGrid::ShowPreview(bool Show,FIntPoint Cell,bool Valid,float Range)
{
    if (!Preview) return;
    for (UStaticMeshComponent* Line : GridLines) Line->SetVisibility(Show);
    for (UStaticMeshComponent* Mark : ReservedMarks) Mark->SetVisibility(Show);
    Preview->SetVisibility(Show && PigstyRules::InBounds(Cell));
    const FVector P=PigstyRules::CellToWorld(Cell,Size)+FVector(0,0,9);
    Preview->SetWorldLocation(P);
    PigstyVisual::Tint(Preview,Valid ? FLinearColor(.3f,.85f,.5f) : FLinearColor(1,.19f,.13f));
    if (Show && Range>0 && PigstyRules::InBounds(Cell))
        DrawDebugCircle(GetWorld(),P+FVector(0,0,6),Range,64,Valid ? FColor(170,235,170) : FColor(240,110,90),false,-1,0,4,FVector(1,0,0),FVector(0,1,0),false);
}

APigstySty::APigstySty()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Sty")));
    Health=CreateDefaultSubobject<UPigstyHealth>(TEXT("Health"));
}
void APigstySty::Configure(APigstyGameMode* Game)
{
    Health->Initialize(Game->LevelSpec().StyHealth);
    Health->OnDepleted.AddDynamic(Game,&APigstyGameMode::LoseMatch);
    if (auto* Mesh=Game->Balance->StyMesh.LoadSynchronous())
    {
        auto* Part=PigstyVisual::Part(this,RootComponent,TEXT("Cube"),FVector::ZeroVector,FVector(1),FLinearColor::White);
        Part->SetStaticMesh(Mesh); Part->SetMaterial(0,Mesh->GetMaterial(0));
        Part->SetRelativeScale3D(Game->Balance->StyMeshScale); Part->SetRelativeLocation(Game->Balance->StyMeshOffset); return;
    }
    using namespace PigstyVisual;
    Part(this,RootComponent,TEXT("Cube"),FVector(0,0,90),FVector(4,2.7f,1.8f),FLinearColor(.68f,.38f,.19f));
    Part(this,RootComponent,TEXT("Cube"),FVector(0,139,65),FVector(1.5f,.06f,1.3f),Dark);
    Part(this,RootComponent,TEXT("Cube"),FVector(0,0,220),FVector(4.8f,2.3f,.18f),FLinearColor(.54f,.12f,.10f),FRotator(0,0,26));
    Part(this,RootComponent,TEXT("Cube"),FVector(0,0,220),FVector(4.8f,2.3f,.18f),FLinearColor(.65f,.18f,.13f),FRotator(0,0,-26));
    Part(this,RootComponent,TEXT("Cube"),FVector(0,145,158),FVector(2.5f,.10f,.4f),FLinearColor(.95f,.82f,.49f));
    Part(this,RootComponent,TEXT("Sphere"),FVector(0,155,160),FVector(.27f,.10f,.22f),FLinearColor(1,.57f,.64f));
    for (int32 Sign : {-1,1})
    {
        Part(this,RootComponent,TEXT("Sphere"),FVector(Sign*8,162,160),FVector(.035f,.04f,.06f),Dark);
        Part(this,RootComponent,TEXT("Cube"),FVector(Sign*135,138,106),FVector(.65f,.07f,.7f),FLinearColor(.62f,.8f,.83f));
    }
}

APigstyDefense::APigstyDefense()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Defense")));
    Health=CreateDefaultSubobject<UPigstyHealth>(TEXT("Health"));
    SelectionBounds=CreateDefaultSubobject<UBoxComponent>(TEXT("SelectionBounds"));
    SelectionBounds->SetupAttachment(RootComponent); SelectionBounds->SetBoxExtent(FVector(90,90,100));
    SelectionBounds->SetRelativeLocation(FVector(0,0,100));
    SelectionBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    SelectionBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
    SelectionBounds->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
}
void APigstyDefense::Configure(APigstyGameMode* InGame,EDefenseKind InKind,FIntPoint InCell)
{
    Game=InGame; Kind=InKind; Cell=InCell;Investment=Spec().Cost;
    NuclearRandom.Initialize(Cell.X*1619+Cell.Y*31337+Game->State()->CurrentLevel*8191);
    Health->Initialize(Stats().Health);
    Health->OnDepleted.AddDynamic(this,&APigstyDefense::Died);
    if (IsBarricade())
    {
        const int32* L=Game->Grid->RoadLanes.Find(Cell);
        Lane=L ? *L : INDEX_NONE;
        RouteDistance=Lane!=INDEX_NONE ? Game->Routes[Lane]->DistanceForCell(Cell) : 0;
    }
    BuildVisual();
}
const FDefenseSpec& APigstyDefense::Spec() const { return Game->Balance->Defense(Kind); }
int32 APigstyDefense::Production() const {return FMath::RoundToInt(Stats().Production);}
float APigstyDefense::Range() const {return Stats().Range;}
void APigstyDefense::BuildVisual()
{
    using namespace PigstyVisual;
    if(Kind!=EDefenseKind::CornPatch || Spec().Mesh.IsNull())Part(this,RootComponent,TEXT("Cube"),FVector(0,0,8),FVector(1.65f,1.65f,.16f),Wood)->ComponentTags.Add(TEXT("FarmPad"));
    if(auto* Base=Spec().BaseMesh.LoadSynchronous())
    {
        auto* V=Part(this,RootComponent,TEXT("Cube"),Spec().MeshOffset,Spec().MeshScale,FLinearColor::White,Spec().MeshRotation);
        V->SetStaticMesh(Base);V->SetMaterial(0,Base->GetMaterial(0));V->ComponentTags.Add(TEXT("FarmBase"));
    }
    const FVector Center=Spec().BaseMesh.IsNull() ? FVector::ZeroVector : Spec().TurretPivot;
    Turret=Pivot(this,RootComponent,Center);
    if (auto* Mesh=Spec().Mesh.LoadSynchronous())
    {
        auto* V=Part(this,Turret,TEXT("Cube"),FVector::ZeroVector,FVector(1),FLinearColor::White);
        V->SetStaticMesh(Mesh); V->SetMaterial(0,Mesh->GetMaterial(0));
        V->ComponentTags.Add(TEXT("FarmBody"));MovingMesh=V;MovingRest=Spec().MeshOffset-Center;
        V->SetRelativeScale3D(Spec().MeshScale); V->SetRelativeLocation(MovingRest); V->SetRelativeRotation(Spec().MeshRotation);
    }
    else if (Kind==EDefenseKind::CornPatch)
    {
        Part(this,RootComponent,TEXT("Cube"),FVector(0,0,17),FVector(1.5f,1.5f,.15f),FLinearColor(.20f,.085f,.025f));
        for (int32 X : {-1,1}) for (int32 Y : {-1,1})
        {
            const FVector P(X*42,Y*42,65);
            Part(this,RootComponent,TEXT("Cylinder"),P,FVector(.07f,.07f,.9f),FLinearColor(.24f,.52f,.10f));
            Part(this,RootComponent,TEXT("Sphere"),P+FVector(12,0,15),FVector(.2f,.13f,.4f),FLinearColor(1,.76f,.1f),FRotator(0,0,15));
            Part(this,RootComponent,TEXT("Sphere"),P+FVector(-16,0,-10),FVector(.45f,.08f,.12f),FLinearColor(.3f,.62f,.12f),FRotator(0,0,-28));
        }
    }
    else if(Kind==EDefenseKind::Beehive)
    {
        Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,35),FVector(1.2f,1.2f,.45f),Wood);
        for(int I=0;I<4;++I)Part(this,Turret,TEXT("Cylinder"),FVector(0,0,65+I*20),FVector(.95f-I*.16f,.95f-I*.16f,.24f),FLinearColor(1,.65f,.12f));
        Part(this,Turret,TEXT("Sphere"),FVector(40,-25,74),FVector(.3f,.08f,.22f),Dark);
        for(int Sign:{-1,1}){Part(this,Turret,TEXT("Sphere"),FVector(55,Sign*25,155),FVector(.25f,.15f,.15f),Spec().Color);Part(this,Turret,TEXT("Sphere"),FVector(55,Sign*25,167),FVector(.22f,.3f,.06f),FLinearColor(.8f,.96f,1));}
    }
    else if (Kind==EDefenseKind::MudSprinkler)
    {
        Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,45),FVector(.95f,.95f,.70f),FLinearColor(.30f,.19f,.1f));
        Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,83),FVector(.99f,.99f,.10f),Spec().Color);
        Part(this,Turret,TEXT("Cylinder"),FVector(0,0,115),FVector(.12f,.12f,.65f),FLinearColor(.75f,.82f,.75f));
        Part(this,Turret,TEXT("Cube"),FVector(0,0,149),FVector(1.35f,.16f,.15f),Spec().Color);
        for(int32 Sign:{-1,1})Part(this,Turret,TEXT("Sphere"),FVector(Sign*65,0,149),FVector(.25f,.2f,.2f),FLinearColor(.75f,.82f,.75f));
    }
    else if (Kind==EDefenseKind::HayBarricade)
    {
        for (int32 X : {-1,1})
        {
            Part(this,RootComponent,TEXT("Cube"),FVector(X*43,0,55),FVector(.82f,1.6f,1),Spec().Color)->ComponentTags.Add(TEXT("WallStraw"));
            Part(this,RootComponent,TEXT("Cube"),FVector(X*43,0,58),FVector(.055f,1.64f,1.05f),Wood)->ComponentTags.Add(TEXT("WallBand"));
        }
    }
    else
    {
        Part(this,Turret,TEXT("Cylinder"),FVector(0,0,50),FVector(1.2f,1.2f,.8f),Wood);
        const bool Mortar=Kind==EDefenseKind::PumpkinMortar;
        Part(this,Turret,TEXT("Cylinder"),FVector(25,0,110),Mortar ? FVector(.8f,.8f,1.15f) : FVector(.42f,.42f,1.5f),Spec().Color,FRotator(Mortar ? -40 : -80,0,0));
        Part(this,Turret,TEXT("Cylinder"),Mortar ? FVector(62,0,154) : FVector(100,0,123),Mortar ? FVector(.72f,.72f,.03f) : FVector(.36f,.36f,.03f),Dark,FRotator(Mortar ? -40 : -80,0,0));
        if (Mortar) Part(this,Turret,TEXT("Sphere"),FVector(-40,0,110),FVector(.7f,.7f,.6f),Spec().Color);
        else Part(this,Turret,TEXT("Cone"),FVector(-40,0,150),FVector(.7f,.7f,.6f),FLinearColor(.33f,.52f,.15f));
    }
    for (int32 Sign : {-1,1})
    {
        auto* Marker=Part(this,RootComponent,TEXT("Sphere"),FVector(Sign*65,-65,32),FVector(.2f),FLinearColor(1,.9f,.4f));
        Marker->SetVisibility(false); UpgradeParts.Add(Marker);
    }
}
bool APigstyDefense::TryUpgrade(FVector Builder,FString& Error)
{
    Error.Empty();
    if (!Game->IsPlayable() || GetWorld()->IsPaused() || !Health->IsAlive()) Error=TEXT("Cannot upgrade now");
    else if (Level>=2) Error=TEXT("Choose a specialty");
    else if (FVector::DistSquared2D(GetActorLocation(),Builder)>FMath::Square(Game->Balance->BuildRange)) Error=TEXT("Move closer to upgrade");
    else if (!Game->State()->TrySpendCorn(Spec().UpgradeCost)) Error=TEXT("Not enough corn.");
    if (!Error.IsEmpty()) return false;
    const bool WasDamaged=Health->Current<Health->Maximum-.01f;const float Before=Health->Current;
    Level=2;Investment+=Spec().UpgradeCost;
    Health->Initialize(Stats().Health);RepairCooldown=0;ResetSupportAfterUpgrade();RefreshGrowth();RefreshStyle();
    if(WasDamaged)Game->HealingFX(this,Health->Current-Before);
    for (UStaticMeshComponent* Part : UpgradeParts) Part->SetVisibility(true);
    Game->Burst(GetActorLocation()+FVector(0,0,100),FLinearColor(1,.85f,.16f),1.5f);
    if(auto* R=PigstyTelemetry::Get(this))R->Stage(this,TEXT("upgrade"));
    Game->PlaySound(TEXT("upgrade")); return true;
}
void APigstyDefense::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return;
    if(Game && Game->State()->Phase==EPigstyPhase::WaveActive){MudCoatRemaining=FMath::Max(0.f,MudCoatRemaining-Delta);MudCoatCooldown=FMath::Max(0.f,MudCoatCooldown-Delta);}
    FireKick=FMath::Max(0.f,FireKick-Delta*5);HarvestKick=FMath::Max(0.f,HarvestKick-Delta*1.4f);
    if(MovingMesh)
    {
        MovingMesh->SetRelativeLocation(MovingRest+FVector(-FireKick*8,0,Kind==EDefenseKind::CornPatch ? FMath::Sin(HarvestKick*PI)*5 : FireKick));
        if(Kind==EDefenseKind::CornPatch)MovingMesh->SetRelativeRotation(Spec().MeshRotation+FRotator(FMath::Sin(HarvestKick*PI*4)*HarvestKick*2,0,0));
    }
    if(!Game || !Health->IsAlive())return;
    UpdateHolyControl(Delta);
    UpdateBurn(Delta);if(!Health->IsAlive())return;
    UpdateEvolutionVisuals(Delta);
    UpdateHiveRegen(Delta);
    if(Level>=5 && Kind==EDefenseKind::Beehive && Branch==2)for(UStaticMeshComponent* C:TierParts)if(C && C->ComponentHasTag(TEXT("EmperorCrownSmall")))C->SetRelativeLocation(EmperorSmallCrownRest+FVector(0,0,FMath::Sin(GetWorld()->GetTimeSeconds()*1.5f)*3));
    if(Kind==EDefenseKind::Scarecrow){UpdateScarecrow(Delta);return;}
    const auto Values=Stats();
    if(Kind==EDefenseKind::Beehive && Level>=3 && Branch==2 && Game->IsPlayable()){
        RoyalFXClock-=Delta;if(RoyalFXClock<=0){RoyalFXClock=.85f;if(Level>=5)Game->FX(TEXT("EmperorPulse"),GetActorLocation(),FLinearColor(.62f,.12f,1,.5f),1,this);const bool Royal=Level>=4;Game->FX(TEXT("RoyalAura"),GetActorLocation()+FVector(0,0,10),FLinearColor(.55f,.15f,.85f,Royal ? .55f : .28f),Level>=5 ? 4.4f : Royal ? 3.3f : 2.0f,this);if(Royal)Game->FX(TEXT("RoyalHaze"),GetActorLocation()+FVector(0,0,115),Level>=5 ? FLinearColor(.075f,.008f,.15f,.65f) : FLinearColor(.56f,.18f,.9f,.65f),Level>=5 ? 3.8f : 3.0f,this);}
    }
    if(Game->State()->Phase==EPigstyPhase::WaveActive){RageRemaining=FMath::Max(0.f,RageRemaining-Delta);RoyalChargeRemaining=FMath::Max(0.f,RoyalChargeRemaining-Delta);UpdateRoyalSupport(Delta);}
    RefreshHealingChargeVisuals(Delta);
    if(IsBarricade())UpdateRepair(Delta);
    if(Kind==EDefenseKind::CornPatch){UpdateProduction(Delta);UpdateHealing(Delta);}
    if(Values.CollectionRange>0 && Game->IsPlayable())for(APigstyCorn* C:TArray<TObjectPtr<APigstyCorn>>(Game->Pickups))if(C && FVector::DistSquared2D(C->GetActorLocation(),GetActorLocation())<=FMath::Square(Values.CollectionRange))C->Collect();
    if(Game->State()->Phase!=EPigstyPhase::WaveActive || Kind==EDefenseKind::CornPatch || IsBarricade()){if(IsBeam())StopBeam();return;}
    if(HasHolyControl(true))return;
    if(Kind==EDefenseKind::Beehive)
    {
        Turret->SetRelativeRotation(FRotator(0,0,0));FireClock-=Delta;if(FireClock>0)return;
        const bool QueenHive=Level>=3 && Branch==2;if(QueenHive && ActiveQueen.IsValid())return;
        FireClock=Values.Interval/RateFactor();
        const bool Royal=RoyalChargeRemaining>0;const int Count=QueenHive && Royal ? 4 : Values.Targets;
        TArray<APigstyInvader*> Chosen;for(int I=0;I<Count;++I){APigstyInvader* Target=nullptr;float Score=MAX_flt;
            for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && !Chosen.Contains(E) && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=FMath::Square(Range())){
                if(QueenHive && !Game->Balance->CandidateVersion.IsEmpty() && !Chosen.IsEmpty() && Values.QueenHopRange>0 && FVector::DistSquared2D(Chosen.Last()->GetActorLocation(),E->GetActorLocation())>FMath::Square(Values.QueenHopRange))continue;
                float S=Game->Routes[E->Lane]->Length()-E->Progress;if(Priority==EPigstyPriority::LowestHealth)S=E->Health->Current/E->Health->Maximum*1.e6f;if(Priority==EPigstyPriority::Nearest)S=FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation());if(Priority==EPigstyPriority::Heavy)S-=E->Health->Maximum*100;if(Priority==EPigstyPriority::Boss && E->IsBoss())S-=1.e8f;if(Priority==EPigstyPriority::Support)S-=(E->Kind==EInvaderKind::Priest ? 3 : E->Kind==EInvaderKind::Captain ? 2 : (E->Kind==EInvaderKind::Slinger || E->Kind==EInvaderKind::Saboteur) ? 1 : 0)*100000;if(FocusTarget.Get()==E)S-=1.e8f;if(S<Score){Score=S;Target=E;}}
            if(!Target)break;Chosen.Add(Target);
            if(!QueenHive)if(auto* Bee=GetWorld()->SpawnActor<APigstyBee>())Bee->Configure(Game,this,Target);
        }
        if(QueenHive && !Chosen.IsEmpty()){RoyalChargeRemaining=0;if(auto* Bee=GetWorld()->SpawnActor<APigstyBee>()){Bee->ConfigureChain(Game,this,Chosen,Values.StingDPS*DamageFactor(),Values.HealCut,Values.Vulnerability,Values.EffectDuration,Royal);ActiveQueen=Bee;}}
        return;
    }
    if(Kind==EDefenseKind::MudSprinkler)
    {
        UpdateMudJet(Delta);
        Turret->AddLocalRotation(FRotator(0,Delta*95,0));FireClock-=Delta;
        if(Values.VortexInterval>0){VortexClock-=Delta;if(VortexClock<=0){TArray<APigstyInvader*> Targets;for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && E->RootRemaining<=0 && E->VortexImmuneRemaining<=0 && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=FMath::Square(Range()))Targets.Add(E);if(!Targets.IsEmpty()){auto* E=Targets[SupportRandom.RandRange(0,Targets.Num()-1)];E->RootRemaining=Values.VortexDuration;E->VortexImmuneRemaining=Values.VortexDuration+(Game->Balance->CandidateVersion.IsEmpty() ? 0 : 4);E->RootSource=PigstyTelemetry::Context(this).Source;Game->FX(TEXT("Vortex"),E->GetActorLocation()+FVector(0,0,9),FLinearColor(.15f,.6f,.52f,.6f),1.5f,E);VortexClock=Values.VortexInterval;}else VortexClock=.25f;}}

        if(FireClock<=0){FireClock=1;for(APigstyInvader* E:Game->Invaders)
            if(E && E->IsAlive() && E->MudVisualUntil<=GetWorld()->GetTimeSeconds() && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=FMath::Square(Range())){
                E->MudVisualUntil=GetWorld()->GetTimeSeconds()+1;Game->FX(TEXT("MudFoot"),E->GetActorLocation()+FVector(0,0,8),FLinearColor(.38f,.2f,.07f,.65f),Level>=2 ? 1.8f : 1.4f,E);}}
        return;
    }
    if(IsBeam()){UpdateBeam(Delta);return;}
    if(Kind==EDefenseKind::CornLauncher && Level>=4 && Branch==2){UpdateCornBurst(Delta);return;}
    FireClock-=Delta;
    auto* Target=Game->FindTarget(GetActorLocation(),Range(),Priority);
    if (!Target) return;
    const FRotator Aim=(Target->GetActorLocation()-GetActorLocation()).Rotation();
    Turret->SetRelativeRotation(FRotator(0,Aim.Yaw,0));
    if (FireClock>0) return;
    FireClock=Values.Interval/RateFactor();FireKick=1;
    const float Side=Level==3 && Kind==EDefenseKind::CornLauncher && Branch==2 ? (++ShotSequence%2 ? -29.f : 29.f) : 0;
    const FVector Start=GetActorLocation()+Aim.Vector()*100+FVector(-Aim.Vector().Y,Aim.Vector().X,0)*Side+FVector(0,0,135);
    auto* Shot=GetWorld()->SpawnActor<APigstyProjectile>(Start,FRotator::ZeroRotator);
    const auto Payload=RollWarhead();if(Shot){Shot->SetOwner(this);Shot->CombatContext=PigstyTelemetry::Context(this,Kind==EDefenseKind::PumpkinMortar ? EPigstyHitStyle::Blast : EPigstyHitStyle::Normal);Shot->Configure(Game,Target,Kind==EDefenseKind::PumpkinMortar,Values.Damage*DamageFactor(),Values.Radius,Values.IgnoreArmor,Level,Branch,Values.MidDamage,Values.EdgeDamage,Kind==EDefenseKind::PumpkinMortar ? &Values : nullptr,Payload,Priority);}
    Game->FX(Level>=3 ? TEXT("EliteMuzzle") : TEXT("Impact"),Start,Branch==1 && Level>=3 ? FLinearColor(.55f,.9f,1) : Spec().Color,Level>=3 ? 1.2f : Level==2 ? .8f : .4f);
    Game->PlaySound(Kind==EDefenseKind::PumpkinMortar ? TEXT("mortar") : TEXT("launch"),.3f);
}
void APigstyDefense::Died()
{
    StopBeam();
    if (!Game) return;
    Game->Grid->Release(Cell,this); Game->Defenses.Remove(this);
    Game->Burst(GetActorLocation()+FVector(0,0,60),Spec().Color,2);
    Game->PlaySound(TEXT("break")); Destroy();
}

APigstyInvader::APigstyInvader()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Invader")));
    Health=CreateDefaultSubobject<UPigstyHealth>(TEXT("Health"));
}
void APigstyInvader::Configure(APigstyGameMode* InGame,EInvaderKind InKind,int32 InLane,int32 InTier)
{
    Game=InGame; Kind=InKind; Lane=InLane;Tier=FMath::Clamp(InTier,1,PigstyRules::MaxInvaderTier(InKind));RuntimeSpec=PigstyRules::Ranked(Game->Balance->Invader(Kind),Tier);
    MaxShield=Game->Balance->GuardShield*PigstyRules::ShieldFactor(Tier);HealAmount=Game->Balance->PriestHeal*PigstyRules::HealFactor(Tier);
    Shield=Kind==EInvaderKind::Heavy ? MaxShield : 0;
    Health->Initialize(Spec().MaxHealth); Health->OnDepleted.AddDynamic(this,&APigstyInvader::Died);
    SetActorLocation(Game->Routes[Lane]->ColumnPosition(0,Column)); BuildVisual();InitializeElite();
    AddTickPrerequisiteActor(Game);
}
const FInvaderSpec& APigstyInvader::Spec() const { return RuntimeSpec; }
bool APigstyInvader::IsAlive() const { return !bRemoved && Health->IsAlive() && !IsActorBeingDestroyed(); }
void APigstyInvader::BuildVisual()
{
    using namespace PigstyVisual;
    if (auto* Mesh=Spec().Mesh.LoadSynchronous())
    {
        ImportedMesh=NewObject<USkeletalMeshComponent>(this);
        ImportedMesh->SetupAttachment(RootComponent); ImportedMesh->SetSkeletalMesh(Mesh);
        ImportedMesh->SetRelativeRotation(Spec().MeshRotation); ImportedMesh->SetRelativeScale3D(Spec().MeshScale);
        ImportedMesh->SetRelativeLocation(Spec().MeshOffset); ImportedMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        ImportedMesh->bComponentUseFixedSkelBounds=true;
        ImportedMesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
        ImportedMesh->RegisterComponent();
        ImportedMesh->SetAnimInstanceClass(UPigstyHumanoidAnim::StaticClass());
        ImportedMesh->AddTickPrerequisiteActor(this);
    }
    else if (auto* StaticVisual=Spec().StaticMesh.LoadSynchronous())
    {
        ImportedStaticMesh=Part(this,RootComponent,TEXT("Cube"),Spec().MeshOffset,Spec().MeshScale,FLinearColor::White,Spec().MeshRotation);
        ImportedStaticMesh->SetStaticMesh(StaticVisual); ImportedStaticMesh->SetMaterial(0,StaticVisual->GetMaterial(0));
    }
    else
    {
        const float Bulk=Kind==EInvaderKind::Heavy ? 1.38f : Kind==EInvaderKind::Runner ? .86f : 1;
        auto* Body=Pivot(this,RootComponent,FVector::ZeroVector);
        Body->SetRelativeScale3D(FVector(Bulk,Bulk,Kind==EInvaderKind::Heavy ? 1.14f : 1));
        Part(this,Body,TEXT("Sphere"),FVector(0,0,90),FVector(.58f,.7f,.75f),Spec().Color);
        Part(this,Body,TEXT("Sphere"),FVector(0,0,152),FVector(.79f,.79f,.76f),Skin);
        Part(this,Body,TEXT("Sphere"),FVector(-10,0,174),FVector(.72f,.84f,.43f),Dark);
        Part(this,Body,TEXT("Cone"),FVector(-8,0,199),FVector(.35f,.5f,.3f),Dark,FRotator(20,0,-20));
        for (int32 Sign : {-1,1})
        {
            Part(this,Body,TEXT("Sphere"),FVector(35,Sign*15,154),FVector(.09f,.11f,.14f),Dark);
            Part(this,Body,TEXT("Sphere"),FVector(39,Sign*15,158),FVector(.025f),FLinearColor::White);
            auto* Leg=Pivot(this,Body,FVector(0,Sign*19,48));
            Part(this,Leg,TEXT("Cylinder"),FVector(0,0,-10),FVector(.25f,.25f,.5f),Spec().Color*.65f);
            Part(this,Leg,TEXT("Cube"),FVector(10,0,-36),FVector(.42f,.28f,.19f),Wood); Legs.Add(Leg);
            auto* Arm=Pivot(this,Body,FVector(0,Sign*43,112));
            Part(this,Arm,TEXT("Sphere"),FVector(0,0,-15),FVector(.32f,.32f,.48f),Skin);
            Part(this,Arm,TEXT("Sphere"),FVector(0,0,-43),FVector(.25f),Kind==EInvaderKind::Heavy ? Wood : Skin);
            Arms.Add(Arm);
        }
        if (Kind==EInvaderKind::Captain)
        {
            Part(this,Body,TEXT("Cube"),FVector(-30,0,104),FVector(.10f,.8f,.78f),FLinearColor(.92f,.88f,.72f));
            Part(this,Body,TEXT("Sphere"),FVector(31,0,114),FVector(.15f),FLinearColor(.08f,.75f,1));
        }
        if (Kind==EInvaderKind::Runner)
            Part(this,Body,TEXT("Cylinder"),FVector(0,0,170),FVector(.82f,.82f,.075f),FLinearColor(1,.6f,.08f));
    }
    if(Kind==EInvaderKind::Heavy)
    {
        auto* P=Pivot(this,RootComponent,FVector(18,-52,88));
        Part(this,P,TEXT("Cube"),FVector::ZeroVector,FVector(.22f,.68f,.95f),FLinearColor(.34f,.19f,.08f),FRotator(0,0,-10));
        Part(this,P,TEXT("Cube"),FVector(13,0,0),FVector(.04f,.62f,.1f),FLinearColor(.6f,.72f,.75f));
        Part(this,P,TEXT("Sphere"),FVector(17,0,0),FVector(.17f,.2f,.2f),FLinearColor(.8f,.67f,.3f));
    }
    if(Kind==EInvaderKind::Slinger && Spec().Mesh.IsNull() && Spec().StaticMesh.IsNull())
    {
        Part(this,RootComponent,TEXT("Sphere"),FVector(-20,48,78),FVector(.35f,.24f,.35f),FLinearColor(.4f,.2f,.08f));
        Part(this,RootComponent,TEXT("Cube"),FVector(8,0,139),FVector(.6f,.8f,.12f),FLinearColor(.28f,.55f,.15f));
    }
    if(Kind==EInvaderKind::Priest)
    {
        if(Spec().Mesh.IsNull() && Spec().StaticMesh.IsNull()){
        Part(this,RootComponent,TEXT("Cube"),FVector(-18,48,88),FVector(.38f,.22f,.34f),FLinearColor(.85f,.98f,.88f));
        Part(this,RootComponent,TEXT("Cube"),FVector(-18,61,89),FVector(.22f,.025f,.07f),Spec().Color);
        Part(this,RootComponent,TEXT("Cube"),FVector(-18,61,89),FVector(.07f,.025f,.22f),Spec().Color);
        }
        Aura=Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,6),FVector(1.6f,1.6f,.018f),FLinearColor(.35f,.8f,.59f));Aura->SetVisibility(false);
    }
    if (Kind==EInvaderKind::Captain){
        Aura=Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,8),FVector(1.5f,1.5f,.025f),FLinearColor(.57f,.42f,.87f));Aura->SetVisibility(false);}
}
void APigstyInvader::AdvanceMovement(float Delta,float Limit)
{
    if(!IsAlive() || !IsActorTickEnabled())return;

    const FVector Old=GetActorLocation();const float Before=Progress;
    auto* B=Game->FirstBlocker(Lane,Progress,Column);
    const bool RangedStop=Kind==EInvaderKind::Slinger && (B ? B->RouteDistance-Progress<=Spec().AttackRange : Progress>=Game->Routes[Lane]->Length()-Spec().AttackRange);
    if(Limit<Progress-1)Progress=FMath::Max(0.f,Limit);
    Progress=FMath::Clamp(Progress+(RangedStop ? 0 : Spec().Speed*SpeedMultiplier*SlowMultiplier*Delta),0.f,FMath::Max(Progress,Limit));
    SetActorLocation(Game->Routes[Lane]->ColumnPosition(Progress,Column));
    // A one-time overlap correction is not locomotion and must not drive the gait.
    MoveVelocity=Progress<Before-.01f ? FVector::ZeroVector : (GetActorLocation()-Old)/FMath::Max(Delta,.001f);
    const FVector Ahead=Game->Routes[Lane]->ColumnPosition(Progress+35,Column)-GetActorLocation();
    if(!Ahead.IsNearlyZero())SetActorRotation(FRotator(0,Ahead.Rotation().Yaw,0));
}
void APigstyInvader::Tick(float Delta)
{
    Super::Tick(Delta);
    if(!Game || !IsAlive() || Game->State()->Phase!=EPigstyPhase::WaveActive || GetWorld()->IsPaused())return;
    EffectClock-=Delta;
    if(Kind==EInvaderKind::Captain && EffectClock<=0){EffectClock=.9f;Game->FX(TEXT("Aura"),GetActorLocation()+FVector(0,0,7),FLinearColor(.65f,.4f,.95f),3.4f,this);}
    ShieldFlash=FMath::Max(0.f,ShieldFlash-Delta);
    if(Kind==EInvaderKind::Heavy && !IsBoss() && ShieldCooldown>0){ShieldCooldown=FMath::Max(0.f,ShieldCooldown-Delta);if(ShieldCooldown<=0)Shield=MaxShield;}
    AdvanceStatuses(Delta);if(!IsAlive())return;
    UpdateElite(Delta);
    UpdateFireThrow(Delta);
    AttackClock-=Delta;HealClock-=Delta;HealPose=FMath::Max(0.f,HealPose-Delta);
    auto* Blocker=Game->FirstBlocker(Lane,Progress,Column);
    auto* Taunt=TauntTarget();const bool AtTaunt=Taunt && CanStrike(Taunt);
    const bool AtBlocker=!Taunt && Blocker && CanStrike(Blocker);
    const bool AtSty=!Taunt && !Blocker && CanStrike(Game->Sty);
    if((AtTaunt || AtBlocker || AtSty) && AttackClock<=0 && WeakRemaining<=0 && ReviveWindup<=0 && BossWindup<=0 && BossChannel<=0 && EscortCallWindup<=0 && GuardWindup<=0 && SkillWindup<=0 && !Charging)
    {
        AttackClock=Spec().AttackInterval/((RallyRemaining>0 ? RallyRate : 1)*FatigueRate());
        if(Kind==EInvaderKind::Slinger)LaunchStone(Blocker);
        else if(AtTaunt)Taunt->Health->ApplyDamage(Spec().AttackDamage*FMath::Max(DamageMultiplier,RoyalRageDamage));
        else if(AtBlocker){Blocker->ReceiveMeleeHit(this,Spec().AttackDamage*FMath::Max(DamageMultiplier,RoyalRageDamage));if(!IsAlive())return;}
        else {Game->DamageSty(this,Spec().AttackDamage*FMath::Max(DamageMultiplier,RoyalRageDamage),TEXT("melee"));Game->PlaySound(TEXT("sty_hit"),.35f);}
    }
    if(Kind==EInvaderKind::Priest && HealClock<=0 && WeakRemaining<=0 && ReviveWindup<=0 && BossWindup<=0 && EscortCallWindup<=0 && SkillWindup<=0)
    {
        HealClock=HealingInterval();
        if(Game->HealAllies(this)>0){HealPose=FMath::Min(PigstyRules::PriestHealCast,HealingInterval()-.15f);++FireAttackSerial;}
    }
    const float Time=GetWorld()->GetTimeSeconds(), Speed=MoveVelocity.Size2D();
    const bool WantsWalk=bWalking ? Speed>(IsBoss() ? .3f : 5.f) : Speed>(IsBoss() ? .5f : 14.f);
        if(WantsWalk!=bWalking){WalkIntentAge+=Delta;if(WalkIntentAge>(WantsWalk ? .16f : .3f)){bWalking=WantsWalk;WalkIntentAge=0;}}else WalkIntentAge=0;
    SmoothedSpeed=FMath::FInterpTo(SmoothedSpeed,Speed,Delta,9);
    if(ImportedStaticMesh)ImportedStaticMesh->SetRelativeLocation(Spec().MeshOffset+FVector(0,0,bWalking ? FMath::Sin(Time*9)*1.5f : 0));
    FootClock-=Delta;
    if(bWalking && FootClock<=0 && Game->Pig){FootClock=.42f;const float Dist=FVector::Dist2D(GetActorLocation(),Game->Pig->GetActorLocation());if(Dist<1200)Game->PlaySound(TEXT("human_step"),.09f*(1-Dist/1200));}
    for(int32 I=0;I<Legs.Num();++I)Legs[I]->SetRelativeRotation(FRotator(FMath::Sin(Time*9+I*PI)*(bWalking ? 27 : 0),0,0));
    for(int32 I=0;I<Arms.Num();++I)Arms[I]->SetRelativeRotation(FRotator((AtTaunt || AtBlocker || AtSty || HealPose>0) ? -55+FMath::Sin(Time*8+I)*30 : FMath::Sin(Time*9+I*PI)*(bWalking ? 20 : 0),0,0));
    if(ImportedMesh)if(auto* Anim=Cast<UPigstyHumanoidAnim>(ImportedMesh->GetAnimInstance()))
    {
        const bool Throwing=Kind==EInvaderKind::Saboteur && (FireWindupRemaining>0 || FirePoseRemaining>0);
        const bool Attacking=(AtTaunt || AtBlocker || AtSty || HealPose>0 || Throwing || SkillWindup>0 || Charging || BossWindup>0 || BossChannel>0 || ReviveWindup>0 || EscortCallWindup>0 || GuardWindup>0) && WeakRemaining<=0;
        if(Anim->Walking!=bWalking || Anim->Attacking!=Attacking)++AnimationSwitches;
        Anim->GroundSpeed=SmoothedSpeed;Anim->Walking=bWalking;Anim->Attacking=Attacking;Anim->AttackPeriod=Spec().AttackInterval/((RallyRemaining>0 ? RallyRate : 1)*FatigueRate());Anim->AlternateBlock=Kind==EInvaderKind::Heavy;Anim->Blocking=!bWalking && IsProtected() && (ShieldFlash>0 || (Kind==EInvaderKind::Heavy && AtBlocker));
        Anim->AttackSerial=FireAttackSerial;const bool SkillAction=SkillWindup>0 || Charging || Throwing || HealPose>0 || ReviveWindup>0 || BossWindup>0 || BossChannel>0 || EscortCallWindup>0;
        Anim->AttackClip=SkillAction && Anim->SkillClip ? Anim->SkillClip : Anim->BaseAttackClip;
        if(SkillAction && Anim->SkillClip){Anim->AttackPeriod=Kind==EInvaderKind::Saboteur ? 2.6f : ReviveWindup>0 ? PigstyRules::PriestReviveCast : EscortCallWindup>0 ? 2.5f : BossWindup>0 ? 2.f : PigstyRules::PriestHealCast;Anim->Blocking=false;}
        else if(Throwing){Anim->AttackPeriod=1;Anim->Blocking=false;}
    }
    if(Aura){Aura->SetVisibility(false);const float R=Kind==EInvaderKind::Captain ? 1.8f : 1.6f;
        Aura->SetRelativeScale3D(FVector(R+FMath::Sin(Time*3)*.06f,R+FMath::Sin(Time*3)*.06f,.018f));}
}
void APigstyInvader::Died()
{
    if (bRemoved || !Game) return;
    if(IsBoss()){++Game->BossDeathsThisWave;Game->CancelPortalCall(this);for(APigstyDefense* D:Game->Defenses)if(D)D->UpdateHolyControl(0);}
    Game->FieldObjectiveKill(this);Game->RecordFallen(this);Game->ReleaseRevival(this);
    if(IsBanner)for(APigstyInvader* E:Game->Invaders)if(E && E->Lane==Lane && E->RallySource.Get()==this)E->RallyRemaining=0;
    if(!bBossSummon && !bRevived && !IsBoss())for(APigstyInvader* B:Game->Invaders)if(B && B->IsBoss() && B->Kind==EInvaderKind::Farmhand && B->IsAlive()){const float Bonus=FMath::Min(2.f,8-B->ChargeBonusThisCycle);B->BossCharge=FMath::Max(0.f,B->BossCharge-Bonus);B->ChargeBonusThisCycle+=Bonus;}
    if(auto* R=PigstyTelemetry::Get(this))R->Event(TEXT("enemy_died"),0,0,this);bRemoved=true;
    Game->PlaySound(TEXT("enemy_out"),.13f);
    Game->Burst(GetActorLocation()+FVector(0,0,80),Spec().Color,1);
    auto* Corn=Spec().CornDrop>0 && !bRevived ? GetWorld()->SpawnActor<APigstyCorn>(GetActorLocation(),FRotator::ZeroRotator) : nullptr;
    if (Corn) {Corn->Configure(Game,FMath::RoundToInt(Spec().CornDrop)); Game->Pickups.Add(Corn);}
    Game->RemoveInvader(this);Game->UpdateProtection(); Destroy();
}

APigstyProjectile::APigstyProjectile()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Projectile")));
}
void APigstyProjectile::Configure(APigstyGameMode* InGame,APigstyInvader* Target,bool Mortar,float InDamage,float InRadius,bool IgnoreArmor,int32 Tier,int32 Branch,float Mid,float Edge,const FDefenseStats* Atomic,EPigstyWarheadKind Warhead,EPigstyPriority InPriority)
{
    if(!CombatContext.Attack)CombatContext.Attack=GetUniqueID();MidDamage=Mid;EdgeDamage=Edge;Game=InGame;EffectTier=Tier;EffectBranch=Branch; HomingTarget=Target; bMortar=Mortar;bIgnoreArmor=IgnoreArmor; Damage=InDamage; Radius=InRadius; Start=GetActorLocation();
    End=Game->Routes[Target->Lane]->ColumnPosition(Target->Progress+Target->MoveVelocity.Size2D()*1.6f,Target->Column);End.Z=15;
    bAtomic=Mortar && Atomic!=nullptr && Warhead!=EPigstyWarheadKind::Conventional;WarheadKind=Warhead;
    if(Atomic && Mortar && Branch==2){ClusterCount=Atomic->ClusterCount;ClusterDamage=Atomic->ClusterDamage*InDamage/FMath::Max(.01f,Atomic->Damage);ClusterPriority=InPriority;}
    if(bAtomic){AtomicDamage=(Warhead==EPigstyWarheadKind::Fusion ? Atomic->SuperDamage : Atomic->NuclearDamage)*InDamage/FMath::Max(.01f,Atomic->Damage);AtomicRadius=Warhead==EPigstyWarheadKind::Fusion ? Atomic->SuperRadius : Atomic->NuclearRadius;AtomicDelay=Warhead==EPigstyWarheadKind::Fusion ? Atomic->SuperDelay : Atomic->NuclearDelay;auto* Route=Game->Routes[Target->Lane].Get();float Speed=Target->MoveVelocity.Size2D();if(Target->HoldsPosition() || Target->RootRemaining>0 || Target->bInContact)Speed=0;
        const float Probe=FMath::Min(50.f,Route->Length()-Target->Progress);const float PathScale=Probe>1 ? FVector::Dist2D(Route->ColumnPosition(Target->Progress+Probe,Target->Column),Route->ColumnPosition(Target->Progress,Target->Column))/Probe : 1;
        float Prediction=FMath::Min(Route->Length()-80,Target->Progress+Speed/FMath::Clamp(PathScale,.5f,1.5f)*(1.6f+AtomicDelay));if(auto* Wall=Game->FirstBlocker(Target->Lane,Target->Progress,Target->Column))Prediction=FMath::Min(Prediction,FMath::Max(Target->Progress,Wall->RouteDistance-150));
        const FVector Offset=Target->GetActorLocation()-Route->ColumnPosition(Target->Progress,Target->Column);End=Route->ColumnPosition(Prediction,Target->Column)+Offset;End.Z=15;
        auto* Head=PigstyVisual::Warhead(this,RootComponent,Game->Balance,{0,0,-35},.9f);if(Warhead==EPigstyWarheadKind::Fusion)if(auto* Solar=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_SolarWarhead.M_SolarWarhead")))for(int I=0;I<Head->GetNumMaterials();++I)Head->SetMaterial(I,Solar);}
    else if(Mortar){
        auto* Fruit=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Pigsty/Accessories/Handcrafted/PumpkinFruit.PumpkinFruit"));
        auto* C=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),Fruit ? -Fruit->GetBounds().Origin*.72f : FVector::ZeroVector,Fruit ? FVector(.72f) : FVector(.48f,.48f,.4f),FLinearColor(1,.28f,.04f));
        if(Fruit){C->SetStaticMesh(Fruit);for(int I=0;I<Fruit->GetStaticMaterials().Num();++I)C->SetMaterial(I,Fruit->GetMaterial(I));}
        else PigstyVisual::Part(this,RootComponent,TEXT("Cylinder"),FVector(0,0,24),FVector(.07f,.07f,.15f),FLinearColor(.24f,.42f,.08f));
    }else PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),FVector::ZeroVector,FVector(.17f,.12f,.12f),FLinearColor(1,.8f,.1f));
    if(auto* R=PigstyTelemetry::Get(this)){R->Add(CombatContext.Source,EPigstyMetric::Shots,1);auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("attack"),double(CombatContext.Attack));O->SetNumberField(TEXT("payload"),int(WarheadKind));O->SetNumberField(TEXT("tier"),CombatContext.Tier);O->SetNumberField(TEXT("branch"),CombatContext.Branch);O->SetNumberField(TEXT("landing_x"),End.X);O->SetNumberField(TEXT("landing_y"),End.Y);O->SetNumberField(TEXT("target"),Target->GetUniqueID());O->SetNumberField(TEXT("fuse"),AtomicDelay);R->Detail(TEXT("projectile_fired"),CombatContext.Source,O);}SetLifeSpan(6);
}
void APigstyProjectile::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return;
    if (!Game || bImpacted) return;
    if (Game->State()->Phase!=EPigstyPhase::WaveActive) { Destroy(); return; }
    Age+=Delta;
    if(EffectTier>=2){TrailClock-=Delta;if(TrailClock<=0){TrailClock=.10f;Game->FX(EffectBranch==1 && !bMortar ? TEXT("Link") : EffectTier>=3 ? TEXT("EliteTrail") : TEXT("Trail"),GetActorLocation(),bAtomic ? FLinearColor(.15f,1,.18f,.6f) : bMortar ? FLinearColor(1,.55f,.16f) : EffectBranch==1 ? FLinearColor(.7f,.95f,1) : FLinearColor(1,.85f,.23f),EffectTier>=3 ? .95f : .4f,nullptr,GetActorLocation()-GetActorForwardVector()*85);}}
    if (bMortar)
    {
        const float T=FMath::Clamp(Age/1.6f,0.f,1.f);
        SetActorLocation(FMath::Lerp(Start,End,T)+FVector(0,0,4*300*T*(1-T)));
        if(bAtomic){if(auto* PC=GetWorld()->GetFirstPlayerController())if(PC->PlayerCameraManager){FRotator Face=(PC->PlayerCameraManager->GetCameraLocation()-GetActorLocation()).Rotation();Face.Roll=FMath::Sin(Age*5)*5;SetActorRotation(Face);}}
        else AddActorLocalRotation(FRotator(Delta*160,Delta*90,0));
        if (T>=1) Impact();
    }
    else
    {
        auto* Target=HomingTarget.Get();
        if (!Target || !Target->IsAlive()) {if(auto* R=PigstyTelemetry::Get(this)){auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("attack"),double(CombatContext.Attack));O->SetStringField(TEXT("reason"),TEXT("target_died_before_impact"));R->Detail(TEXT("projectile_miss"),CombatContext.Source,O);}Destroy(); return;}
        const FVector Goal=Target->GetActorLocation()+FVector(0,0,100);
        SetActorRotation((Goal-GetActorLocation()).Rotation());
        if (FVector::Dist(GetActorLocation(),Goal)<1300*Delta+35) Impact();
        else SetActorLocation(FMath::VInterpConstantTo(GetActorLocation(),Goal,Delta,1300));
    }
}
void APigstyProjectile::Impact()
{
    if (bImpacted) return; bImpacted=true;
    if(bAtomic){if(auto* Bomb=GetWorld()->SpawnActor<APigstyWarhead>(FVector(End.X,End.Y,1),FRotator::ZeroRotator)){Bomb->CombatContext=CombatContext;Bomb->CombatContext.Style=EPigstyHitStyle::Nuclear;Bomb->Configure(Game,AtomicDamage,AtomicRadius,AtomicDelay,WarheadKind==EPigstyWarheadKind::Fusion);}Game->PlaySound(TEXT("impact"),.3f);Destroy();return;}
    if(bMortar){if(Game->Balance->CandidateVersion.IsEmpty())Game->ApplySplash(End,Radius,Damage,MidDamage,EdgeDamage,CombatContext);else Game->ApplyCandidateSplash(End,Radius,Damage,EffectBranch==1,CombatContext);if(ClusterCount>0){if(!Game->Effects)Game->Effects=GetWorld()->SpawnActor<APigstyEffects>();if(Game->Effects)Game->Effects->LaunchCluster(Game,End,Radius,ClusterCount,ClusterDamage,Cast<APigstyDefense>(GetOwner()) && Cast<APigstyDefense>(GetOwner())->Health->IsAlive() ? Cast<APigstyDefense>(GetOwner())->Priority : ClusterPriority,CombatContext,Game->Balance->CandidateVersion.IsEmpty() ? nullptr : HomingTarget.Get());}}
    else if (auto* E=HomingTarget.Get()) { if (E->IsAlive()) E->ReceiveDamage(Damage,EPigstyDamage::Direct,bIgnoreArmor,false,CombatContext.Attack,CombatContext); }
    Game->FX(bMortar && EffectTier>=3 ? EffectBranch==1 ? TEXT("HeavyImpact") : TEXT("ScatterImpact") : TEXT("Impact"),GetActorLocation(),bMortar ? FLinearColor(1,.55f,.12f) : FLinearColor(1,.86f,.2f),bMortar ? EffectBranch==1 ? 2.4f : 1.7f : EffectTier>=2 ? .9f : .5f);
    if(bMortar){Game->FX(TEXT("Ring"),End+FVector(0,0,8),FLinearColor(1,.65f,.15f),Radius/50);if(EffectTier>=2)Game->FX(TEXT("Puff"),End+FVector(0,0,45),FLinearColor(.75f,.56f,.32f),EffectBranch==2 ? 3.5f : 2.5f);}
    Game->PlaySound(bMortar ? TEXT("explosion") : TEXT("impact"),.25f); Destroy();
}

APigstyCorn::APigstyCorn()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Corn")));
}
void APigstyCorn::Configure(APigstyGameMode* InGame,int32 InValue)
{
    Game=InGame; Value=InValue;
    Visual=Pivot(this,RootComponent,FVector(0,0,40));
    if(auto* Mesh=Game->Balance->CornPickupMesh.LoadSynchronous())
    {
        auto* V=PigstyVisual::Part(this,Visual,TEXT("Cube"),Game->Balance->CornPickupOffset,Game->Balance->CornPickupScale,FLinearColor::White,Game->Balance->CornPickupRotation);
        V->SetStaticMesh(Mesh);V->SetMaterial(0,Mesh->GetMaterial(0));return;
    }
    PigstyVisual::Part(this,Visual,TEXT("Sphere"),FVector::ZeroVector,FVector(.22f,.22f,.43f),FLinearColor(1,.8f,.06f),FRotator(0,0,20));
    PigstyVisual::Part(this,Visual,TEXT("Sphere"),FVector(0,0,-12),FVector(.33f,.15f,.23f),FLinearColor(.3f,.57f,.12f));
}
void APigstyCorn::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return; if (!Game || bCollected) return;
    Age+=Delta; Visual->SetRelativeLocation(FVector(0,0,40+FMath::Sin(Age*3)*8));
    Visual->AddLocalRotation(FRotator(0,Delta*60,0));
    if (Game->IsPlayable() && Game->Pig && FVector::DistSquared2D(GetActorLocation(),Game->Pig->GetActorLocation())<FMath::Square(150.f)) Collect();
}
void APigstyCorn::Collect()
{
    if (bCollected || !Game || !Game->IsPlayable() || GetWorld()->IsPaused()) return;
    bCollected=true; Game->State()->AddCorn(Value); Game->Pickups.Remove(this);
    Game->Burst(GetActorLocation()+FVector(0,0,50),FLinearColor(1,.85f,.15f),.6f);
    Game->PlaySound(TEXT("collect"),.5f); Destroy();
}

APigstyBurst::APigstyBurst()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Burst")));
}
void APigstyBurst::Configure(FLinearColor Color,float Size)
{
    for (int32 I=0; I<6; ++I)
    {
        Bits.Add(PigstyVisual::Part(this,RootComponent,TEXT("Cube"),FVector::ZeroVector,FVector(.07f*Size),Color));
        const float A=I*PI/3;
        Velocities.Add(FVector(FMath::Cos(A)*100,FMath::Sin(A)*100,130+I*15)*Size);
    }
    SetLifeSpan(.65f);
}
void APigstyBurst::Tick(float Delta)
{
    Super::Tick(Delta);if(GetWorld()->IsPaused())return; Age+=Delta;
    for (int32 I=0; I<Bits.Num(); ++I)
    {
        Velocities[I].Z-=400*Delta;
        Bits[I]->AddRelativeLocation(Velocities[I]*Delta);
        Bits[I]->AddLocalRotation(FRotator(Delta*200,Delta*130,0));
        Bits[I]->SetRelativeScale3D(FVector(FMath::Max(0.f,.12f*(1-Age/.65f))));
    }
}

APigstyGameMode::APigstyGameMode()
{
    PrimaryActorTick.bCanEverTick=true;
    SetActorHiddenInGame(false);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("FarmVisuals")));
    DefaultPawnClass=APigstyPlayer::StaticClass(); PlayerControllerClass=APigstyController::StaticClass();
    GameStateClass=APigstyGameState::StaticClass();
}
APigstyGameState* APigstyGameMode::State() const { return GetGameState<APigstyGameState>(); }
bool APigstyGameMode::IsPlayable() const
{
    return State() && (State()->Phase==EPigstyPhase::Preparing || State()->Phase==EPigstyPhase::WaveActive);
}
void APigstyGameMode::BeginPlay()
{
    Super::BeginPlay();
    Balance=LoadObject<UPigstyBalance>(nullptr,TEXT("/Game/Pigsty/Data/DA_Balance.DA_Balance"));
    if (!Balance) Balance=NewObject<UPigstyBalance>(this);
    Balance=UPigstyBalance::WithCandidate(Balance,this);
    FString Error;
    if (!Balance->Validate(Error))
    { UE_LOG(LogTemp,Error,TEXT("Pigsty balance invalid: %s; using safe defaults"),*Error); Balance=NewObject<UPigstyBalance>(this); }
    FParse::Value(FCommandLine::Get(),TEXT("PigstySmoke="),SmokeScenario);bSmoke=!SmokeScenario.IsEmpty();
    bTestUnlocks=bSmoke && FParse::Param(FCommandLine::Get(),TEXT("PigstyAllUnlocks"));LoadProgress();
    int32 LevelNumber=FCString::Atoi(*UGameplayStatics::ParseOption(OptionsString,TEXT("Level")));
    if(bSmoke)FParse::Value(FCommandLine::Get(),TEXT("PigstyLevel="),LevelNumber);
    State()->CurrentLevel=FMath::Clamp(LevelNumber,1,bSmoke ? PigstyCampaignLevels : UnlockedLevel());
    State()->Corn=LevelSpec().StartingCorn;
    Pig=Cast<APigstyPlayer>(UGameplayStatics::GetPlayerPawn(this,0));
    NextLaneOrder.SetNumZeroed(MapSpec().Routes.Num());LaneShift.SetNumZeroed(MapSpec().Routes.Num());
    for(int Lane=0;Lane<MapSpec().Routes.Num();++Lane){auto* Route=GetWorld()->SpawnActor<APigstyRoute>();Route->Configure(Lane,Balance->CellSize,MapSpec().Routes[Lane].Corners,MapSpec().Routes[Lane].WidthCells);Routes.Add(Route);}
    Grid=GetWorld()->SpawnActor<APigstyGrid>(); Grid->Configure(this);
    Sty=GetWorld()->SpawnActor<APigstySty>(PigstyRules::CellToWorld(FIntPoint(12,1),Balance->CellSize),FRotator::ZeroRotator); Sty->Configure(this);
    BuildFarm();ConfigureFieldObjectives();
    Recorder=MakeUnique<FPigstyCombatRecorder>(this);
    if (FApp::CanEverRender())
        if (auto* Sound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Pigsty/Audio/ambience.ambience")))
            Ambience=UGameplayStatics::SpawnSound2D(this,Sound,.12f,1,0,nullptr,true,false);
    PrimaryActorTick.bTickEvenWhenPaused=bSmoke && (SmokeScenario.StartsWith(TEXT("inspect")) || SmokeScenario.StartsWith(TEXT("frontend")) || SmokeScenario==TEXT("rig-preview") || SmokeScenario.StartsWith(TEXT("telemetry")));
    if(bSmoke || UGameplayStatics::ParseOption(OptionsString,TEXT("AutoStart"))==TEXT("1"))StartMatch();
    UE_LOG(LogTemp,Display,TEXT("PIGSTY_READY UE5.2 | %d defenses | %d invaders | %d waves"),Balance->Defenses.Num(),Balance->Invaders.Num(),LevelWaves().Num());
}
void APigstyGameMode::EndPlay(const EEndPlayReason::Type Reason){if(Recorder)Recorder->Flush(true);Super::EndPlay(Reason);}
void APigstyGameMode::BuildFarm()
{
    using namespace PigstyVisual;
    auto* Dome=Part(this,RootComponent,TEXT("Sphere"),FVector::ZeroVector,FVector(400),FLinearColor(.25f,.45f,.65f));
    if (auto* SkyMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/Materials/M_Sky.M_Sky"))) Dome->SetMaterial(0,SkyMaterial);
    Dome->SetCastShadow(false); Dome->SetReceivesDecals(false);
    const auto& Layout=MapSpec();const FVector Low=PigstyRules::CellToWorld(Layout.Minimum,Balance->CellSize),High=PigstyRules::CellToWorld(Layout.Maximum,Balance->CellSize);
    auto* Ground=Part(this,RootComponent,TEXT("Cube"),FVector((Low.X+High.X)*.5,(Low.Y+High.Y)*.5,-35),FVector((Layout.Maximum.X-Layout.Minimum.X+1)*2,(Layout.Maximum.Y-Layout.Minimum.Y+1)*2,.7f),Layout.GroundColor);
    Ground->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Ground->SetCollisionResponseToAllChannels(ECR_Block);
    for (int32 Y=0; Y<=Layout.Maximum.Y; ++Y) for (int32 X=Layout.Minimum.X; X<=Layout.Maximum.X; ++X)
    {
        const FIntPoint Cell(X,Y); const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);
        if (Grid->RoadLanes.Contains(Cell))
        {
            const int32 Lane=Grid->RoadLanes[Cell];
            auto* Road=Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,2),FVector(Balance->CellSize/100,Balance->CellSize/100,.04f),Lane==0 ? FLinearColor(.63f,.39f,.19f) : FLinearColor(.71f,.48f,.24f));
            Road->ComponentTags.Add(TEXT("RoadTile"));
            if ((X+Y)%3==0)
                Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,5),FVector(.23f,.23f,.02f),FLinearColor(.88f,.70f,.40f),FRotator(0,45,0));
        }
        else if ((X*7+Y*11)%13==0 && Y>3)
            Part(this,RootComponent,TEXT("Sphere"),P+FVector(0,0,1),FVector(.6f,.5f,.025f),FLinearColor(.36f,.51f,.21f));
    }
    for (int32 X=Layout.Minimum.X; X<=Layout.Maximum.X; ++X)
        for (int32 Y : {Layout.Minimum.Y,Layout.Maximum.Y})
        {
            const FVector P=PigstyRules::CellToWorld(FIntPoint(X,Y),Balance->CellSize);
            Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,60),FVector(.13f,.13f,1.2f),Wood);
            Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,75),FVector(2,.09f,.12f),FLinearColor(.74f,.55f,.31f));
        }
    for (int32 Y=Layout.Minimum.Y+1; Y<Layout.Maximum.Y; ++Y)
        for (int32 X : {Layout.Minimum.X,Layout.Maximum.X})
        {
            const FVector P=PigstyRules::CellToWorld(FIntPoint(X,Y),Balance->CellSize);
            Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,60),FVector(.13f,.13f,1.2f),Wood);
            Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,75),FVector(.09f,2,.12f),FLinearColor(.74f,.55f,.31f));
        }
    for (FIntPoint Cell : {FIntPoint(0,3),FIntPoint(23,3),FIntPoint(0,9),FIntPoint(23,9),FIntPoint(0,15),FIntPoint(23,15)})
    {
        const FVector P=PigstyRules::CellToWorld({Cell.X==0 ? Layout.Minimum.X : Layout.Maximum.X,FMath::Min(Cell.Y,Layout.Maximum.Y-1)},Balance->CellSize);
        Part(this,RootComponent,TEXT("Cylinder"),P+FVector(0,0,130),FVector(.4f,.4f,2.6f),Wood);
        Part(this,RootComponent,TEXT("Sphere"),P+FVector(0,0,330),FVector(3.1f,2.5f,2.9f),FLinearColor(.17f,.36f,.12f));
        Part(this,RootComponent,TEXT("Sphere"),P+FVector(60,20,415),FVector(2.1f,2,1.8f),FLinearColor(.24f,.43f,.14f));
    }
    for (int32 Lane=0; Lane<Routes.Num(); ++Lane)
    {
        const FVector P=Routes[Lane]->Position(0);
        Part(this,RootComponent,TEXT("Cube"),P+FVector(-105*Routes[Lane]->WidthCells,0,95),FVector(.14f,.14f,1.9f),Wood);
        Part(this,RootComponent,TEXT("Cube"),P+FVector(105*Routes[Lane]->WidthCells,0,95),FVector(.14f,.14f,1.9f),Wood);
        Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,195),FVector(2.4f*Routes[Lane]->WidthCells,.16f,.24f),Lane==0 ? FLinearColor(.9f,.5f,.17f) : FLinearColor(.75f,.65f,.33f));
    }
    // Themes occupy border cells only and never hide valid build space.
    if(Layout.Theme==3)for(int Y=4;Y<Layout.Maximum.Y;++Y){const FVector P=PigstyRules::CellToWorld({Layout.Minimum.X,Y},Balance->CellSize);Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,3),FVector(1.3f,2,.025f),FLinearColor(.18f,.61f,.69f));}
    if(Layout.Theme==4 || Layout.Theme==6)for(int Y=5;Y<Layout.Maximum.Y;Y+=3){const FVector P=PigstyRules::CellToWorld({Layout.Maximum.X,Y},Balance->CellSize);Part(this,RootComponent,TEXT("Sphere"),P+FVector(0,0,25),FVector(.6f,.6f,.45f),Layout.Theme==6 ? FLinearColor(.97f,.39f,.08f) : FLinearColor(.9f,.22f,.1f));}
    // Small reusable farm props stay in the reserved border cells.
    for (int32 Side : {Layout.Minimum.X,Layout.Maximum.X}) for (int32 Row : {5,10,Layout.Maximum.Y-2})
    {
        const FVector P=PigstyRules::CellToWorld(FIntPoint(Side,Row),Balance->CellSize);
        Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,24),FVector(.7f,.55f,.48f),FLinearColor(.34f,.38f,.33f),FRotator(12,27,7));
        Part(this,RootComponent,TEXT("Sphere"),P+FVector(45,55,30),FVector(.8f,.65f,.6f),FLinearColor(.22f,.40f,.12f));
        Part(this,RootComponent,TEXT("Sphere"),P+FVector(12,50,40),FVector(.55f,.55f,.5f),FLinearColor(.30f,.49f,.15f));
    }
    for (int32 X : {8,16})
    {
        const FVector P=PigstyRules::CellToWorld(FIntPoint(X,1),Balance->CellSize);
        Part(this,RootComponent,TEXT("Cube"),P+FVector(0,0,40),FVector(.8f),FLinearColor(.54f,.30f,.12f));
        Part(this,RootComponent,TEXT("Cube"),P+FVector(0,42,40),FVector(.9f,.05f,.1f),Wood,FRotator(0,0,45));
        Part(this,RootComponent,TEXT("Cube"),P+FVector(0,43,40),FVector(.9f,.05f,.1f),Wood,FRotator(0,0,-45));
        const FVector B=P+FVector(X<12 ? 110 : -110,30,0);
        Part(this,RootComponent,TEXT("Cylinder"),B+FVector(0,0,45),FVector(.65f,.65f,.9f),FLinearColor(.49f,.26f,.10f));
        for (float Z : {20.f,70.f}) Part(this,RootComponent,TEXT("Cylinder"),B+FVector(0,0,Z),FVector(.68f,.68f,.065f),FLinearColor(.15f,.17f,.15f));
    }
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1000),FRotator(-55,-35,0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetIntensity(.9f);
    Sun->GetLightComponent()->SetLightColor(Layout.Theme==6 ? FLinearColor(1,.87f,.78f) : Layout.Theme==3 ? FLinearColor(.91f,.97f,1) : FLinearColor(1,.94f,.85f));
    auto* SunComponent=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    SunComponent->SetShadowAmount(.16f);
    SunComponent->SetLightSourceAngle(8.f);
    SunComponent->SetForwardShadingPriority(1);
    // A shadow-free opposing fill keeps faces and the sides of farm equipment readable.
    auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1000),FRotator(-20,-90,0));
    Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Fill->GetLightComponent()->SetIntensity(1.0f);
    Fill->GetLightComponent()->SetLightColor(FLinearColor(1,.96f,.91f));
    Fill->GetLightComponent()->SetCastShadows(false);
    auto* SideFill=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1000),FRotator(-25,140,0));
    SideFill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    SideFill->GetLightComponent()->SetIntensity(.45f);
    SideFill->GetLightComponent()->SetLightColor(FLinearColor(.96f,.98f,1));
    SideFill->GetLightComponent()->SetCastShadows(false);
    auto* Sky=GetWorld()->SpawnActor<ASkyLight>();
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    // The procedural dome is 20,000 cm away; the engine's default 150,000 cm
    // threshold would exclude it and capture black instead of ambient light.
    Sky->GetLightComponent()->SkyDistanceThreshold=10000;
    Sky->GetLightComponent()->SetIntensity(2.0f);
    // Balance the blue dome's captured radiance into neutral ambient illumination.
    Sky->GetLightComponent()->SetLightColor(FLinearColor(1,.56f,.39f));
    Sky->GetLightComponent()->bLowerHemisphereIsBlack=false;
    Sky->GetLightComponent()->RecaptureSky();
    auto* Post=GetWorld()->SpawnActor<APostProcessVolume>(); Post->bUnbound=true;
    Post->Settings.bOverride_AmbientOcclusionIntensity=true; Post->Settings.AmbientOcclusionIntensity=.15f;
    Post->Settings.bOverride_AmbientOcclusionRadius=true; Post->Settings.AmbientOcclusionRadius=60;
    Post->Settings.bOverride_AmbientOcclusionRadiusInWS=true; Post->Settings.AmbientOcclusionRadiusInWS=true;
}
void APigstyGameMode::StartMatch()
{
    if (State()->Phase!=EPigstyPhase::Menu) return;
    State()->SetPhase(EPigstyPhase::Preparing);if(Recorder)Recorder->Start(); SetMusic(false); PlaySound(TEXT("pig_oink"),.4f);
}
void APigstyGameMode::StartNextWave()
{
    if (State()->Phase!=EPigstyPhase::Preparing || State()->Wave>=LevelWaves().Num()) return;
    SpawnSchedule=PigstyRules::MakeWaveSchedule(LevelWaves()[State()->Wave]);
    SpawnEntries=LevelWaves()[State()->Wave].Spawns;
    SpawnIndex=0;SpawnClock=.5f;WaveElapsed=0;Fallen.Empty();ResurrectedSouls.Empty();EscortQueue.Empty();for(APigstyAbyssPortal* Portal:AbyssPortals)if(IsValid(Portal))Portal->Destroy();AbyssPortals.Empty();ReinforcementClock=4;BossDeathsThisWave=0;BossRelayReadyAt=-1;Spawned.Init(false,SpawnEntries.Num());LaneShift.Init(0,Routes.Num());++State()->Wave;
    State()->RemainingToSpawn=SpawnSchedule.Num(); State()->SetPhase(EPigstyPhase::WaveActive);if(Recorder)Recorder->Tick(0);
    FieldWaveTime=0;FieldChannel=0;bFieldHolding=false;bFieldWindow=false;
    SetMusic(true); PlaySound(TEXT("wave"));
}
APigstyInvader* APigstyGameMode::SpawnInvader(EInvaderKind Kind,int32 Lane,int32 Tier)
{
    if (Lane<0 || Lane>=Routes.Num() || !IsPlayable()) return nullptr;
    auto* E=GetWorld()->SpawnActor<APigstyInvader>();
    if (E) { const bool New=SeenTier(Kind)==0;E->SpawnOrder=NextSpawnOrder++;E->SoulID=NextSoul++;E->Column=(NextLaneOrder[Lane]++)%Routes[Lane]->ColumnCount(); E->Configure(this,Kind,Lane,Tier);MarkSeen(Kind,Tier); Invaders.Add(E); State()->LivingInvaders=Invaders.Num();if(Recorder)Recorder->Event(TEXT("enemy_spawned"),0,0,E);
        if(New && Kind==EInvaderKind::Saboteur && !bSmoke)if(auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController()))PC->Notify(TEXT("NEW: FIRE SABOTEUR - threatens nearby corn patches")); }
    return E;
}
void APigstyGameMode::RemoveInvader(APigstyInvader* Enemy)
{
    if (Invaders.Remove(Enemy)==0) return;
    ++State()->Defeated; State()->LivingInvaders=Invaders.Num();
}
APigstyDefense* APigstyGameMode::FirstBlocker(int32 Lane,float Distance,int32 Column) const
{
    APigstyDefense* Best=nullptr;
    for (APigstyDefense* D : Defenses)
        if (IsValid(D) && D->Health->IsAlive() && D->IsBarricade() && D->Lane==Lane && (Column==INDEX_NONE || Routes[Lane]->BandForCell(D->Cell,Balance->CellSize)==Column/3) && D->RouteDistance>=Distance-20 && (!Best || D->RouteDistance<Best->RouteDistance)) Best=D;
    return Best;
}
APigstyInvader* APigstyGameMode::FindTarget(FVector P,float Range,EPigstyPriority Priority) const
{
    APigstyInvader* Best=nullptr; float Remaining=MAX_flt;
    for (APigstyInvader* E : Invaders)
    {
        if (!E || !E->IsAlive() || FVector::DistSquared2D(P,E->GetActorLocation())>FMath::Square(Range)) continue;
        const float R=Routes[E->Lane]->Length()-E->Progress;
        float Score=R;
        if(Priority==EPigstyPriority::LowestHealth)Score=E->Health->Current/E->Health->Maximum*1.e6f;
        if(Priority==EPigstyPriority::Nearest)Score=FVector::DistSquared2D(P,E->GetActorLocation());
        if(Priority==EPigstyPriority::Boss && E->IsBoss())Score-=1.e8f;
        if(Priority==EPigstyPriority::Heavy)Score-=E->Health->Maximum*100;
        if(Priority==EPigstyPriority::Support){const int Rank=E->Kind==EInvaderKind::Priest ? 3 : E->Kind==EInvaderKind::Captain ? 2 : (E->Kind==EInvaderKind::Slinger || E->Kind==EInvaderKind::Saboteur) ? 1 : 0;Score-=Rank*100000;}
        if(Score<Remaining){Best=E;Remaining=Score;}
    }
    return Best;
}
void APigstyGameMode::Tick(float Delta)
{
    Super::Tick(Delta); if (!State() || !Balance) return;
    if(Recorder)Recorder->Tick(Delta);
    // Only this explicit diagnostic owns its scene; normal wave/crowd logic is untouched.
    if(bSmoke && SmokeScenario==TEXT("balance-audit")){
        if(GetWorld()->IsPaused())UGameplayStatics::SetGamePaused(this,false);
        const float Step=Delta>0 ? Delta : FApp::GetDeltaTime();SmokeAge+=Step;RunBalanceAudit(Step);return;
    }
    if(GetWorld()->IsPaused())
    {
        if(bSmoke && (SmokeScenario.StartsWith(TEXT("inspect")) || SmokeScenario.StartsWith(TEXT("frontend")) || SmokeScenario==TEXT("rig-preview") || SmokeScenario.StartsWith(TEXT("telemetry"))))
        {
#if WITH_EDITOR
            if(GShaderCompilingManager && GShaderCompilingManager->IsCompiling())return;
#endif
            SmokeAge+=FMath::Min(.05f,float(FApp::GetDeltaTime()));RunSmokeChecks();
        }
        return;
    }
    if (State()->Phase==EPigstyPhase::WaveActive)
    {
        BattleTime+=Delta;UpdateFieldObjectives(Delta);
        Fallen.RemoveAll([this](const FPigstyFallen& F){return F.Expires<BattleTime;});
        SpawnDueInvaders(Delta);UpdateBossReinforcements(Delta);
        AuraClock-=Delta;
        if (AuraClock<=0) {UpdateAuras(); AuraClock=.2f;}
        AdvanceQueues(Delta);
        if (!Sty->Health->IsAlive()) LoseMatch();
        else if (SpawnIndex==SpawnSchedule.Num() && Invaders.IsEmpty()) ResolveWave();
    }
    if (bSmoke)
    {
#if WITH_EDITOR
        // Capture warm-up and frame samples start after editor shader compilation.
        // Gameplay and player input continue normally outside validation fixtures.
        if(GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
        SmokeAge+=Delta; RunSmokeChecks();
    }
}
FPigstyHarvestForecast APigstyGameMode::HarvestForecast(const APigstyDefense* Patch) const
{
    // Retained only for source compatibility with archived wave-income fixtures.
    return FPigstyHarvestForecast();
}
void APigstyGameMode::ResolveWave()
{
    if (State()->Phase!=EPigstyPhase::WaveActive || !Invaders.IsEmpty() || SpawnIndex<SpawnSchedule.Num()) return;
    if (!Sty->Health->IsAlive()) {LoseMatch(); return;}
    const int Reward=Balance->WaveReward+FMath::Max(0,LevelWaves()[State()->Wave-1].ClearRewardBonus);
    State()->AddCorn(Reward);
    State()->LastHarvest=0;State()->LastWaveReward=Reward;
    State()->OnHarvestSettled.Broadcast(0,Reward);
    if(Recorder){Recorder->WaveEnded();Recorder->Flush();}
    const bool Won=State()->Wave==LevelWaves().Num();
    bFieldWindow=false;bFieldHolding=false;FieldChannel=0;if(State()->Wave>=2)for(AActor* A:FieldMarkers)if(IsValid(A))A->SetActorHiddenInGame(true);
    if(Won)RecordVictory();
    State()->SetPhase(Won ? EPigstyPhase::Won : EPigstyPhase::Preparing);
    State()->OnWaveCleared.Broadcast(State()->Wave);
    if (Won) { if (Music) Music->Stop(); PlaySound(TEXT("victory")); }
    else {SetMusic(false); PlaySound(TEXT("harvest"));}
}
void APigstyGameMode::LoseMatch()
{
    if (!IsPlayable()) return;
    if(Recorder)Recorder->Flush(true);
    State()->SetPhase(EPigstyPhase::Lost);
    if (Music) Music->Stop(); PlaySound(TEXT("defeat"));
}
void APigstyGameMode::RestartMatch(){LaunchLevel(State()->CurrentLevel,true);}
void APigstyGameMode::UpdateAuras()
{
    for(APigstyInvader* E:Invaders)
    {
        if(!E || !E->IsAlive())continue;E->DamageMultiplier=E->SpeedMultiplier=1;
        for(APigstyInvader* C:Invaders)
            if(C && C!=E && C->IsAlive() && C->Kind==EInvaderKind::Captain && C->Lane==E->Lane && FVector::DistSquared2D(C->GetActorLocation(),E->GetActorLocation())<=FMath::Square(Balance->CaptainRadius))
            {E->DamageMultiplier=Balance->CaptainDamageMultiplier;E->SpeedMultiplier=Balance->CaptainSpeedMultiplier;break;}
        if(E->IsBoss())E->SpeedMultiplier=1;
        else {if(E->RallyRemaining>0)E->SpeedMultiplier=FMath::Max(E->SpeedMultiplier,1+E->RallyMove);if(E->RoyalRageRemaining>0)E->SpeedMultiplier=FMath::Max(E->SpeedMultiplier,1.25f);}
        for(APigstyDefense* D:Defenses)if(D && D->Kind==EDefenseKind::MudSprinkler && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),E->GetActorLocation())<=FMath::Square(D->Range()))
            E->ApplySlow(D->Stats().Slow,.35f,D);
    }
    UpdateProtection();
}
int32 APigstyGameMode::HealAllies(APigstyInvader* Priest,bool Group)
{
    if(!Priest || !Priest->IsAlive() || Priest->Kind!=EInvaderKind::Priest || Priest->WeakRemaining>0 || GetWorld()->IsPaused())return 0;
    const float Now=GetWorld()->GetTimeSeconds(),Radius=Priest->IsBoss() ? 800 : Balance->PriestRadius;TArray<APigstyInvader*> Wounded;
    for(APigstyInvader* E:Invaders)if(E && E!=Priest && E->IsAlive() && (Priest->IsBoss() || E->Lane==Priest->Lane) && E->Health->Current<E->Health->Maximum && Now-E->LastHealed>1 && FVector::DistSquared2D(E->GetActorLocation(),Priest->GetActorLocation())<=FMath::Square(Radius))Wounded.Add(E);
    Wounded.Sort([](const APigstyInvader& A,const APigstyInvader& B){return A.Health->Current/A.Health->Maximum<B.Health->Current/B.Health->Maximum;});
    int32 Count=0;float Actual=0;for(APigstyInvader* E:Wounded){if(Count==(Group ? 6 : 3))break;const float Amount=Priest->IsBoss() ? FMath::Clamp(E->Health->Maximum*(Group ? .05f : .02f),Group ? 120.f : 72.f,Group ? 600.f : 300.f) : Priest->HealAmount;
        const float Missing=E->Health->Maximum-E->Health->Current;const float CutPrevented=FMath::Max(0.f,FMath::Min(Missing,Amount)-FMath::Min(Missing,Amount*(1-E->HealCut)));if(Recorder)Recorder->Add(E->HealCutSource,EPigstyMetric::AntiHeal,CutPrevented);
        const float Restored=E->Health->Heal(Amount*(1-E->HealCut));if(Restored>0){E->LastHealed=Now;++Count;Actual+=Restored;HealingFX(E,Restored,false,Priest);E->LastHealAmount=Restored;}}
    Priest->RecordHealing(Actual);
    if(Count>0)FX(TEXT("CastHeal"),Priest->GetActorLocation()+FVector(0,0,105),FLinearColor(.6f,1,.75f),Group ? 2 : 1.2f,Priest);
    return Count;
}
void APigstyGameMode::ApplySplash(FVector P,float Radius,float Damage,float Mid,float Edge,const FPigstyCombatContext& Context)
{
    if(Radius<=0 || Damage<=0)return;const auto Snapshot=Invaders;
    for(APigstyInvader* E:Snapshot)if(E && E->IsAlive())
    {
        const float Distance=FVector::Dist2D(P,E->GetActorLocation());if(Distance>Radius)continue;
        // Equal-width distance bands: inner third full, middle half, outer quarter.
        const float Falloff=Distance<=Radius/3.f ? 1.f : Distance<=Radius*2.f/3.f ? Mid : Edge;
        E->ReceiveDamage(Damage*Falloff,EPigstyDamage::Splash,false,false,Context.Attack,Context);
    }
}
void APigstyGameMode::Burst(FVector P,FLinearColor Color,float Size)
{
    if (!FApp::CanEverRender()) return;
    if (auto* Effect=GetWorld()->SpawnActor<APigstyBurst>(P,FRotator::ZeroRotator)) Effect->Configure(Color,Size);
}
void APigstyGameMode::PlaySound(FName Name,float Volume)
{
    if (!FApp::CanEverRender()) return;
    const FString Path=FString::Printf(TEXT("/Game/Pigsty/Audio/%s.%s"),*Name.ToString(),*Name.ToString());
    if (auto* Sound=LoadObject<USoundBase>(nullptr,*Path)) UGameplayStatics::PlaySound2D(this,Sound,Volume);
}
void APigstyGameMode::SetMusic(bool Combat)
{
    if (Music && bCombatMusic==Combat && Music->IsPlaying()) return;
    if (Music) Music->Stop(); bCombatMusic=Combat;
    const TCHAR* Path=Combat ? TEXT("/Game/Pigsty/Audio/music_combat.music_combat") : TEXT("/Game/Pigsty/Audio/music_prepare.music_prepare");
    if (auto* Sound=LoadObject<USoundBase>(nullptr,Path)) Music=UGameplayStatics::SpawnSound2D(this,Sound,.18f,1,0,nullptr,true,false);
}
void APigstyGameMode::PauseAudio(bool Paused)
{
    if (Music) Music->SetPaused(Paused);
    if (Ambience) Ambience->SetPaused(Paused);
}

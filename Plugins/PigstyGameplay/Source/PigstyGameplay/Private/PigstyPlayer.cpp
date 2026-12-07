#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraActor.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Animation/AnimationAsset.h"
#include "Engine/GameViewportClient.h"
#include "PigstyMacWindow.h"

APigstyPlayer::APigstyPlayer()
{
    PrimaryActorTick.bCanEverTick=true;
    GetCapsuleComponent()->InitCapsuleSize(32,48);
    GetCharacterMovement()->MaxWalkSpeed=450;
    GetCharacterMovement()->bOrientRotationToMovement=true;
    GetCharacterMovement()->RotationRate=FRotator(0,650,0);
    // CharacterMovement needs its vertical sweep to land and enter Walking mode.
    GetCharacterMovement()->bConstrainToPlane=false;
    bUseControllerRotationYaw=false;
    CameraBoom=CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent); CameraBoom->TargetArmLength=2100;
    CameraBoom->SetUsingAbsoluteRotation(true); CameraBoom->SetRelativeRotation(FRotator(-55,-90,0));
    CameraBoom->bDoCollisionTest=false; CameraBoom->bEnableCameraLag=true; CameraBoom->CameraLagSpeed=7;
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("FarmCamera"));
    Camera->SetupAttachment(CameraBoom); Camera->FieldOfView=65;
}
void APigstyPlayer::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocation(PigstyRules::CellToWorld(FIntPoint(12,11),200)+FVector(0,0,50));
    auto* Data=LoadObject<UPigstyBalance>(nullptr,TEXT("/Game/Pigsty/Data/DA_Balance.DA_Balance"));
    if (Data && Data->PigMesh.LoadSynchronous())
    {
        GetMesh()->SetSkeletalMesh(Data->PigMesh.LoadSynchronous());
        GetMesh()->SetRelativeLocation(FVector(0,0,-48)+Data->PigMeshOffset);
        GetMesh()->SetRelativeRotation(Data->PigMeshRotation); GetMesh()->SetRelativeScale3D(Data->PigMeshScale);
        return;
    }
    Proxy=NewObject<USceneComponent>(this); Proxy->SetupAttachment(RootComponent);
    Proxy->SetRelativeLocation(FVector(0,0,-48)); Proxy->RegisterComponent();
    if (Data && Data->PigStaticMesh.LoadSynchronous())
    {
        auto* Mesh=Data->PigStaticMesh.LoadSynchronous();
        auto* Visual=PigstyVisual::Part(this,Proxy,TEXT("Cube"),Data->PigMeshOffset,Data->PigMeshScale,FLinearColor::White,Data->PigMeshRotation);
        Visual->SetStaticMesh(Mesh); Visual->SetMaterial(0,Mesh->GetMaterial(0)); return;
    }
    using namespace PigstyVisual;
    const FLinearColor Pink(1,.57f,.65f), Nose(.95f,.35f,.45f), Hoof(.45f,.24f,.25f), Eye(.035f,.025f,.025f);
    Part(this,Proxy,TEXT("Sphere"),FVector(-5,0,58),FVector(1.15f,.68f,.74f),Pink);
    Part(this,Proxy,TEXT("Sphere"),FVector(48,0,67),FVector(.72f,.65f,.64f),Pink);
    Part(this,Proxy,TEXT("Sphere"),FVector(79,0,59),FVector(.25f,.39f,.26f),Nose);
    for (int32 Sign : {-1,1})
    {
        Part(this,Proxy,TEXT("Sphere"),FVector(91,Sign*9,61),FVector(.025f,.055f,.07f),Hoof);
        Part(this,Proxy,TEXT("Sphere"),FVector(65,Sign*24,78),FVector(.07f,.09f,.11f),Eye);
        Part(this,Proxy,TEXT("Sphere"),FVector(68,Sign*25,81),FVector(.025f),FLinearColor::White);
        Part(this,Proxy,TEXT("Cone"),FVector(39,Sign*29,101),FVector(.29f,.35f,.39f),Pink,FRotator(0,0,Sign*28));
        for (int32 Front : {-1,1})
        {
            auto* Leg=NewObject<USceneComponent>(this); Leg->SetupAttachment(Proxy);
            Leg->SetRelativeLocation(FVector(Front*31,Sign*22,35)); Leg->RegisterComponent();
            Part(this,Leg,TEXT("Cylinder"),FVector(0,0,-10),FVector(.16f,.16f,.35f),Pink);
            Part(this,Leg,TEXT("Sphere"),FVector(2,0,-27),FVector(.19f,.17f,.13f),Hoof); Legs.Add(Leg);
        }
    }
    Part(this,Proxy,TEXT("Sphere"),FVector(-63,0,67),FVector(.25f,.12f,.13f),Pink);
    Part(this,Proxy,TEXT("Cube"),FVector(2,-37,48),FVector(.31f,.10f,.29f),FLinearColor(1,.34f,.045f),FRotator(0,0,10));
    Part(this,Proxy,TEXT("Cube"),FVector(0,-33,73),FVector(.055f,.045f,.5f),FLinearColor(1,.45f,.10f),FRotator(0,0,28));
}
void APigstyPlayer::Tick(float Delta)
{
    Super::Tick(Delta);
    FVector P=GetActorLocation();FVector Low(-2170,-1770,0),High(2170,1770,0);if(auto* G=Cast<APigstyGameMode>(GetWorld()->GetAuthGameMode()))if(G->Balance){const auto& M=G->MapSpec();Low=PigstyRules::CellToWorld(M.Minimum,G->Balance->CellSize)+FVector(130,130,0);High=PigstyRules::CellToWorld(M.Maximum,G->Balance->CellSize)-FVector(130,130,0);}const FVector Clamped(FMath::Clamp(P.X,Low.X,High.X),FMath::Clamp(P.Y,Low.Y,High.Y),P.Z);
    if (!P.Equals(Clamped)) SetActorLocation(Clamped);
    const float Speed=GetVelocity().Size2D(); WalkClock+=Delta*(Speed>10 ? 12 : 2);
    FootClock-=Delta;
    if (Speed>20 && FootClock<=0)
    {
        FootClock=.23f;
        if (auto* G=Cast<APigstyGameMode>(GetWorld()->GetAuthGameMode()))
            if (G->IsPlayable()) G->PlaySound(TEXT("pig_step"),.15f);
    }
    for (int32 I=0; I<Legs.Num(); ++I)
        Legs[I]->SetRelativeRotation(FRotator(FMath::Sin(WalkClock+(I==0 || I==3 ? 0 : PI))*(Speed>10 ? 28 : 0),0,0));
    if (Proxy) Proxy->SetRelativeLocation(FVector(0,0,-48+FMath::Sin(WalkClock*2)*(Speed>10 ? 1.5f : .6f)));
    if (GetMesh()->GetSkeletalMeshAsset())
    {
        if (auto* G=Cast<APigstyGameMode>(GetWorld()->GetAuthGameMode()))
        {
            auto Wanted=Speed>300 && !G->Balance->PigRun.IsNull() ? G->Balance->PigRun : Speed>10 ? G->Balance->PigWalk : G->Balance->PigIdle;
            if (Wanted!=PlayingAnimation && !Wanted.IsNull())
                if (auto* Clip=Wanted.LoadSynchronous()) {GetMesh()->PlayAnimation(Clip,true); PlayingAnimation=Wanted;}
        }
    }
}

APigstyController::APigstyController()
{
    bShowMouseCursor=true; bEnableClickEvents=true; bEnableMouseOverEvents=false;
    PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bTickEvenWhenPaused=true;bShouldPerformFullTickWhenPaused=true;
}
APigstyGameMode* APigstyController::Game() const { return Cast<APigstyGameMode>(GetWorld()->GetAuthGameMode()); }
void APigstyController::BeginPlay()
{
    Super::BeginPlay();
    FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock); SetInputMode(Mode);
    Interface=CreateWidget<UPigstyWidget>(this,UPigstyWidget::StaticClass()); Interface->AddToViewport();
    InstallMovementContext();
}
void APigstyController::InstallMovementContext()
{
    if (!MovementContext) return;
    if (auto* Local=GetLocalPlayer())
        if (auto* Input=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Local)) Input->AddMappingContext(MovementContext,0);
}
void APigstyController::SetupInputComponent()
{
    Super::SetupInputComponent();
    ForwardAction=NewObject<UInputAction>(this); ForwardAction->ValueType=EInputActionValueType::Axis1D;
    RightAction=NewObject<UInputAction>(this); RightAction->ValueType=EInputActionValueType::Axis1D;
    MovementContext=NewObject<UInputMappingContext>(this);
    MovementContext->MapKey(ForwardAction,EKeys::W); MovementContext->MapKey(ForwardAction,EKeys::Up);
    MovementContext->MapKey(RightAction,EKeys::D); MovementContext->MapKey(RightAction,EKeys::Right);
    auto* Negate=NewObject<UInputModifierNegate>(this);
    MovementContext->MapKey(ForwardAction,EKeys::S).Modifiers.Add(Negate);
    MovementContext->MapKey(ForwardAction,EKeys::Down).Modifiers.Add(Negate);
    MovementContext->MapKey(RightAction,EKeys::A).Modifiers.Add(Negate);
    MovementContext->MapKey(RightAction,EKeys::Left).Modifiers.Add(Negate);
    if (auto* Input=Cast<UEnhancedInputComponent>(InputComponent))
    {
        Input->BindAction(ForwardAction,ETriggerEvent::Triggered,this,&APigstyController::Forward);
        Input->BindAction(RightAction,ETriggerEvent::Triggered,this,&APigstyController::Right);
    }
    InputComponent->BindAxisKey(EKeys::MouseWheelAxis,this,&APigstyController::ZoomAxis).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::One,IE_Pressed,this,&APigstyController::PatchKey);
    InputComponent->BindKey(EKeys::Two,IE_Pressed,this,&APigstyController::LauncherKey);
    InputComponent->BindKey(EKeys::Three,IE_Pressed,this,&APigstyController::HayKey);
    InputComponent->BindKey(EKeys::Four,IE_Pressed,this,&APigstyController::MortarKey);
    InputComponent->BindKey(EKeys::Five,IE_Pressed,this,&APigstyController::MudKey);
    InputComponent->BindKey(EKeys::F,IE_Pressed,this,&APigstyController::InspectKey).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Six,IE_Pressed,this,&APigstyController::HiveKey);
    InputComponent->BindKey(EKeys::Seven,IE_Pressed,this,&APigstyController::ScarecrowKey);
    InputComponent->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&APigstyController::ConfirmBuild);
    InputComponent->BindKey(EKeys::RightMouseButton,IE_Pressed,this,&APigstyController::CancelBuild).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::E,IE_Pressed,this,&APigstyController::InteractPressed);
    InputComponent->BindKey(EKeys::E,IE_Released,this,&APigstyController::InteractReleased).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Q,IE_Pressed,this,&APigstyController::PickHiveTarget);
    InputComponent->BindKey(EKeys::SpaceBar,IE_Pressed,this,&APigstyController::NextWave);
    InputComponent->BindKey(EKeys::Tab,IE_Pressed,this,&APigstyController::ToggleStats).bExecuteWhenPaused=true;
    InputComponent->BindKey(EKeys::Escape,IE_Pressed,this,&APigstyController::TogglePause).bExecuteWhenPaused=true;
    // SetPlayer may initialize input after BeginPlay; install after actions exist as well.
    InstallMovementContext();
}
void APigstyController::Forward(const FInputActionValue& Value)
{ if (Game() && Game()->IsPlayable() && !IsPaused() && GetPawn()) {GetPawn()->AddMovementInput(FVector(0,-1,0),Value.Get<float>());} }
void APigstyController::Right(const FInputActionValue& Value)
{ ++MoveEvents; if (Game() && Game()->IsPlayable() && !IsPaused() && GetPawn()) {GetPawn()->AddMovementInput(FVector(1,0,0),Value.Get<float>());} }
FString APigstyController::InputDiagnostics() const
{
    bool Context=false;
    if (auto* Local=GetLocalPlayer())
        if (auto* Input=ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Local)) Context=Input->HasMappingContext(MovementContext);
    float Value=0;
    if (auto* Enhanced=Cast<UEnhancedPlayerInput>(PlayerInput)) Value=Enhanced->GetActionValue(RightAction).Get<float>();
    const auto* Pawn=Cast<APigstyPlayer>(GetPawn());
    return FString::Printf(TEXT("PlayerInput=%s Component=%s Local=%d Context=%d State=%s Ignored=%d Right=%.1f D=%d Events=%d Mode=%d Pos=%s Velocity=%s"),
        *GetNameSafe(PlayerInput ? PlayerInput->GetClass() : nullptr),*GetNameSafe(InputComponent ? InputComponent->GetClass() : nullptr),
        GetLocalPlayer()!=nullptr,Context,*GetStateName().ToString(),IsMoveInputIgnored(),Value,IsInputKeyDown(EKeys::D),MoveEvents,
        Pawn ? static_cast<int32>(Pawn->GetCharacterMovement()->MovementMode) : -1,
        Pawn ? *Pawn->GetActorLocation().ToString() : TEXT("none"),Pawn ? *Pawn->GetVelocity().ToString() : TEXT("none"));
}
void APigstyController::PlayerTick(float Delta)
{
    Super::PlayerTick(Delta);
#if PLATFORM_MAC
    if(auto* Viewport=GetWorld()->GetGameViewport())PigstySyncMacWindowGeometry(Viewport->GetWindow());
#endif
    auto* G=Game(); if (!G || !G->Grid || !G->Balance || !GetPawn()) return;
    if(bZoomRequested && !bInspecting && !IsPaused() && G->IsPlayable())if(auto* Pawn=Cast<APigstyPlayer>(GetPawn()))
        Pawn->CameraBoom->TargetArmLength=FMath::FInterpTo(Pawn->CameraBoom->TargetArmLength,OverviewZoom,Delta,10);
    if(bInspecting)
    {
        auto* Target=InspectTarget();
        if(!IsValid(Target) || Target->IsActorBeingDestroyed() || !G->IsPlayable())CloseInspect();
        else if(DetailCamera)
        {
            const FVector Focus=Target->GetActorLocation()+FVector(0,0,Cast<APigstyInvader>(Target) ? 95 : 85);
            const FVector Eye=Focus+Target->GetActorForwardVector()*InspectionZoom+Target->GetActorRightVector()*(InspectionZoom*.14f)+FVector(0,0,InspectionZoom*.36f);
            DetailCamera->SetActorLocation(FMath::VInterpTo(DetailCamera->GetActorLocation(),Eye,float(FApp::GetDeltaTime()),8));
            DetailCamera->SetActorRotation(FMath::RInterpTo(DetailCamera->GetActorRotation(),(Focus-DetailCamera->GetActorLocation()).Rotation(),float(FApp::GetDeltaTime()),8));
        }
    }
    if(bDetailsOpen){if(!G->IsPlayable() || (bDetailsHasTarget && !ReadingTarget.IsValid()))CloseInspect();else {G->Grid->ShowPreview(false,HoverCell,false,0);return;}}
    FVector Origin,Direction;
    HoverCell=FIntPoint(-1,-1);
    HoverInvader.Reset();
    const bool OverUI=Interface && Interface->IsPointerOverPanel();HoverFieldObjective=INDEX_NONE;
    float FX=0,FY=0;if(!OverUI && GetMousePosition(FX,FY))for(int I=0;I<G->FieldPoints.Num();++I){const bool Visible=G->FieldObjectiveKind()==1 ? G->State()->Wave<=2 && G->FieldReward<60 && (G->FieldChoice==INDEX_NONE || G->FieldChoice==I) : G->bFieldWindow && G->FieldChoice==I;FVector2D Screen;if(Visible && ProjectWorldLocationToScreen(G->FieldPoints[I]+FVector(0,0,120),Screen,true) && FVector2D::Distance(Screen,FVector2D(FX,FY))<32)HoverFieldObjective=I;}
    if (!OverUI && DeprojectMousePositionToWorld(Origin,Direction) && Direction.Z<-.001f)
        HoverCell=PigstyRules::WorldToCell(Origin+Direction*(-Origin.Z/Direction.Z),G->Balance->CellSize);
    FHitResult Hit;
    if (!OverUI && GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility),false,Hit))
        if (const auto* Defense=Cast<APigstyDefense>(Hit.GetActor())) HoverCell=Defense->Cell;
    float MX,MY;
    if (!OverUI && GetMousePosition(MX,MY))
    {
        float Closest=MAX_flt;
        for (APigstyInvader* E : G->Invaders)
        {
            FVector2D Feet,Head;
            FVector Top=E->GetActorLocation(); Top.Z=E->GetComponentsBoundingBox(true).Max.Z;
            if (!ProjectWorldLocationToScreen(E->GetActorLocation(),Feet,true) || !ProjectWorldLocationToScreen(Top,Head,true)) continue;
            const float Height=FMath::Abs(Feet.Y-Head.Y), Width=FMath::Max(18.f,Height*.45f);
            const float Distance=FMath::Abs(MX-Feet.X);
            if (Distance<Width && MY>=Head.Y-10 && MY<=Feet.Y+8 && Distance<Closest) {HoverInvader=E;Closest=Distance;}
        }
    }
    FString Error=G->Grid->ValidatePlacement(SelectedKind,HoverCell,GetPawn()->GetActorLocation());
    G->Grid->ShowPreview(bBuilding && G->IsPlayable() && !IsPaused() && !OverUI,HoverCell,Error.IsEmpty(),G->Balance->Defense(SelectedKind).Range);
}
APigstyDefense* APigstyController::HoverDefense() const
{ return Game() && Game()->Grid ? Game()->Grid->DefenseAt(HoverCell) : nullptr; }
APigstyDefense* APigstyController::UpgradeTarget() const
{ if(SelectedInvader.IsValid())return nullptr; if (SelectedDefense.IsValid()) return SelectedDefense.Get(); return HoverDefense(); }
void APigstyController::SelectBuild(EDefenseKind Kind)
{
    if (!Game() || !Game()->IsPlayable() || IsPaused()) return;
    if(!Game()->DefenseUnlocked(Kind)){Notify(TEXT("Blueprint locked"),true);return;}
    if (Game()->State()->Corn<Game()->Balance->Defense(Kind).Cost) {Notify(TEXT("Not enough corn"),true); return;}
    CloseInspect(); SelectedInvader.Reset(); SelectedDefense.Reset(); SelectedKind=Kind; bBuilding=true; Notice.Empty(); Game()->PlaySound(TEXT("click"),.3f);
}
void APigstyController::PatchKey(){SelectBuild(EDefenseKind::CornPatch);}
void APigstyController::LauncherKey(){SelectBuild(EDefenseKind::CornLauncher);}
void APigstyController::HayKey(){SelectBuild(EDefenseKind::HayBarricade);}
void APigstyController::MortarKey(){SelectBuild(EDefenseKind::PumpkinMortar);}
void APigstyController::MudKey(){SelectBuild(EDefenseKind::MudSprinkler);}
void APigstyController::InspectKey(){if(bInspecting)CloseInspect();else Inspect(InspectTarget());}
void APigstyController::HiveKey(){SelectBuild(EDefenseKind::Beehive);}
void APigstyController::ScarecrowKey(){SelectBuild(EDefenseKind::Scarecrow);}
void APigstyController::ConfirmBuild()
{
    if (!Game() || !Game()->Grid || !Game()->IsPlayable() || IsPaused() || !GetPawn()) return;
    if (Interface && Interface->IsPointerOverPanel()) return;
    if(Interface && Interface->CloseContextPopup())return;
    if(!bBuilding && HoverFieldObjective!=INDEX_NONE){SelectedFieldObjective=HoverFieldObjective;SelectedDefense.Reset();SelectedInvader.Reset();if(Interface)Interface->OpenTaskPanel(HoverFieldObjective);return;}SelectedFieldObjective=INDEX_NONE;
    if(Interface && Interface->CloseTaskPanel())return;
    if(bPickingTarget){if(auto* D=SelectedDefense.Get())if(HoverInvader.IsValid()){if(D->IsBeam() && FVector::DistSquared2D(D->GetActorLocation(),HoverInvader->GetActorLocation())>FMath::Square(D->Range())){Notify(TEXT("Out of range"),true);return;}D->SetFocus(HoverInvader.Get());bPickingTarget=false;Notify(TEXT("Target locked"));}return;}
    if(!bBuilding){if(HoverInvader.IsValid()){SelectedInvader=HoverInvader;SelectedDefense.Reset();}else{SelectedDefense=HoverDefense();SelectedInvader.Reset();}return;}
    FString Error;
    if (auto* Built=Game()->Grid->TryBuild(SelectedKind,HoverCell,GetPawn()->GetActorLocation(),Error))
    {
        SelectedDefense=Built;
        bBuilding=false;
        if (Built->Kind==EDefenseKind::CornPatch)
        {
            Notify(TEXT("Harvest: 10s"));
        }
        else Notice.Empty();
    }
    else {if(auto* R=PigstyTelemetry::Get(this))R->Rejected(TEXT("build"),Error,HoverCell);Notify(Error,true);}
}
void APigstyController::CancelBuild(){if(Interface && Interface->CloseTaskPanel())return;if(Interface && Interface->FrontendBack())return;if(Interface && Interface->CloseStatistics())return;if(Interface && Interface->CloseContextPopup())return;bPickingTarget=false;bBuilding=false;CloseInspect();}
void APigstyController::Upgrade()
{
    if (IsPaused() || !GetPawn()) return;
    if (auto* D=UpgradeTarget())
    {
        SelectedDefense=D;
        FString Error;
        if(D->EvolutionPrice()>0){if(D->Evolve(GetPawn()->GetActorLocation(),Error))Notify(TEXT("Evolution installed"));else {if(auto* R=PigstyTelemetry::Get(this))R->Rejected(TEXT("evolve"),Error,D->Cell,D);Notify(Error,true);}return;}
        if(D->Level>=2){Notify(D->Level==2 ? TEXT("Choose a specialty in the panel") : TEXT("Fully specialized"));return;}
        if (D->TryUpgrade(GetPawn()->GetActorLocation(),Error)) Notify(TEXT("Upgraded")); else {if(auto* R=PigstyTelemetry::Get(this))R->Rejected(TEXT("upgrade"),Error,D->Cell,D);Notify(Error,true);}
    }
    else Notify(TEXT("Select a defense first"),true);
}
void APigstyController::NextWave()
{ if(Interface && Interface->HasUnlockPrompt()){Interface->UnlockDismissed();return;}if (Game() && !IsPaused()) {CancelBuild(); Game()->StartNextWave();} }
void APigstyController::ToggleStats(){if(Interface)Interface->StatisticsClicked();}
void APigstyController::TogglePause()
{
    if(Interface && Interface->CloseTaskPanel())return;
    if(Interface && Interface->CloseStatistics())return;
    if(Interface && Interface->HasUnlockPrompt()){Interface->UnlockDismissed();return;}
    if(Interface && Interface->FrontendBack())return;
    if(bInspecting || bDetailsOpen){CloseInspect();return;}
    if(Interface && Interface->CloseContextPopup())return;
    if (Game() && Game()->IsPlayable()) {CancelBuild(); SetPause(!IsPaused()); Game()->PauseAudio(IsPaused());}
}
void APigstyController::Notify(const FString& Text,bool Error)
{
    Notice=Text; NoticeUntil=GetWorld()->GetTimeSeconds()+2;
    if (Error && Game()) Game()->PlaySound(TEXT("invalid"),.35f);
}

AActor* APigstyController::InspectTarget() const
{
    return SelectedInvader.IsValid() ? static_cast<AActor*>(SelectedInvader.Get()) : static_cast<AActor*>(SelectedDefense.Get());
}
void APigstyController::Inspect(AActor* Target)
{
    if(bStatsDetails || !IsValid(Target) || !Game() || !Game()->IsPlayable())return;
    if(auto* E=Cast<APigstyInvader>(Target)){if(!E->IsAlive())return;SelectedInvader=E;SelectedDefense.Reset();}
    else if(auto* D=Cast<APigstyDefense>(Target)){SelectedDefense=D;SelectedInvader.Reset();}else return;
    bBuilding=false;InspectionZoom=430;
    if(!DetailCamera){DetailCamera=GetWorld()->SpawnActor<ACameraActor>();DetailCamera->GetCameraComponent()->SetFieldOfView(45);DetailCamera->GetCameraComponent()->bConstrainAspectRatio=false;DetailCamera->PrimaryActorTick.bTickEvenWhenPaused=true;}
    const FVector Focus=Target->GetActorLocation()+FVector(0,0,90);
    const FVector Eye=Focus+Target->GetActorForwardVector()*InspectionZoom+Target->GetActorRightVector()*(InspectionZoom*.14f)+FVector(0,0,InspectionZoom*.36f);
    DetailCamera->SetActorLocation(Eye);DetailCamera->SetActorRotation((Focus-Eye).Rotation());
    if(!bDetailsOpen && !bInspecting)bInspectWasPaused=IsPaused();bDetailsOpen=false;ReadingTarget.Reset();bInspecting=true;CameraBlendRemaining=.4f;SetViewTargetWithBlend(DetailCamera,.35f);SetPause(true);Game()->PauseAudio(true);
}
void APigstyController::OpenDetails(AActor* Target)
{
    if(bStatsDetails || !Game() || !Game()->IsPlayable())return;
    if(Target && (!IsValid(Target) || Target->IsActorBeingDestroyed()))return;
    if(!bDetailsOpen && !bInspecting)bInspectWasPaused=IsPaused();
    bInspecting=false;bDetailsOpen=true;bDetailsHasTarget=Target!=nullptr;ReadingTarget=Target;bBuilding=false;bPickingTarget=false;HoverInvader.Reset();HoverCell=FIntPoint(-1,-1);
    SetPause(true);Game()->PauseAudio(true);
}
void APigstyController::CloseInspect()
{
    if(!bInspecting && !bDetailsOpen)return;bInspecting=false;bDetailsOpen=false;bDetailsHasTarget=false;ReadingTarget.Reset();CameraBlendRemaining=.4f;SetPause(bInspectWasPaused);if(Game())Game()->PauseAudio(bInspectWasPaused);if(GetPawn())SetViewTargetWithBlend(GetPawn(),.3f);
}

void APigstyController::UpdateCameraManager(float Delta)
{
    const float RealDelta=FMath::Clamp(float(FApp::GetDeltaTime()),0.f,.05f);
    Super::UpdateCameraManager(bInspecting || CameraBlendRemaining>0 ? RealDelta : Delta);
    CameraBlendRemaining=FMath::Max(0.f,CameraBlendRemaining-RealDelta);
}
void APigstyController::Specialize(int32 Choice)
{
    if(IsPaused() || !GetPawn())return;if(auto* D=SelectedDefense.Get()){FString Error;if(D->Specialize(Choice,GetPawn()->GetActorLocation(),Error))Notify(TEXT("Specialty installed"));else {if(auto* R=PigstyTelemetry::Get(this))R->Rejected(TEXT("specialize"),Error,D->Cell,D);Notify(Error,true);}}
}
void APigstyController::SellSelected()
{
    if(IsPaused())return;if(auto* D=SelectedDefense.Get()){FString Error;if(D->Sell(Error)){SelectedDefense.Reset();Notify(TEXT("Defense sold"));}else {if(auto* R=PigstyTelemetry::Get(this))R->Rejected(TEXT("sell"),Error,D->Cell,D);Notify(Error,true);}}
}
void APigstyController::RepairSelected()
{
    if(IsPaused() || !GetPawn())return;
    if(auto* D=SelectedDefense.Get()){FString Error;if(D->Repair(GetPawn()->GetActorLocation(),Error))Notify(TEXT("Hay repaired"));else {if(auto* R=PigstyTelemetry::Get(this))R->Rejected(TEXT("repair"),Error,D->Cell,D);Notify(Error,true);}}
}
void APigstyController::CyclePriority()
{
    if(IsPaused())return;if(auto* D=SelectedDefense.Get()){if(D->Kind==EDefenseKind::MudSprinkler){D->bMudPrefersOil=!D->bMudPrefersOil;return;}D->SelectPriority(static_cast<EPigstyPriority>((int(D->Priority)+1)%6));bPickingTarget=false;}
}

void APigstyController::PickHiveTarget(){if(IsPaused())return;if(auto* D=SelectedDefense.Get())if(D->CanManualTarget()){if(D->FocusTarget.IsValid()){D->SetFocus(nullptr);bPickingTarget=false;Notify(TEXT("Manual target cleared"));return;}bPickingTarget=!bPickingTarget;Notify(bPickingTarget ? TEXT("Choose target") : TEXT("Cancelled"));}}

void APigstyController::ZoomAxis(float Value)
{
    if(FMath::IsNearlyZero(Value,.001f) || !Game() || !Game()->IsPlayable() || (Interface && Interface->IsPointerOverPanel()))return;
    const float Factor=FMath::Exp(-FMath::Clamp(Value,-3.f,3.f)*.14f);
    if(bInspecting){InspectionZoom=FMath::Clamp(InspectionZoom*Factor,220.f,900.f);return;}
    if(IsPaused())return;
    if(auto* Pawn=Cast<APigstyPlayer>(GetPawn())){if(!bZoomRequested)OverviewZoom=Pawn->CameraBoom->TargetArmLength;OverviewZoom=FMath::Clamp(OverviewZoom*Factor,900.f,3300.f);bZoomRequested=true;}
}

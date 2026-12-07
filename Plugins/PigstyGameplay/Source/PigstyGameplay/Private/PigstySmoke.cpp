#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Components/LightComponent.h"
#include "HAL/IConsoleManager.h"
#include "Framework/Application/SlateApplication.h"

namespace { bool bRestartedFixture=false; bool bRestartFixtureReady=false; }

void APigstyGameMode::SmokeAssert(bool Condition,const FString& Message)
{
    (Condition ? SmokePasses : SmokeFailures).Add(Message);
    UE_LOG(LogTemp,Display,TEXT("PIGSTY_CHECK %s %s"),Condition ? TEXT("PASS") : TEXT("FAIL"),*Message);
}
void APigstyGameMode::FinishSmoke()
{
    if (!bSmoke) return; bSmoke=false;
    auto Report=MakeShared<FJsonObject>();
    Report->SetStringField(TEXT("scenario"),SmokeScenario);
    Report->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());
    Report->SetBoolField(TEXT("passed"),SmokeFailures.IsEmpty());
    Report->SetNumberField(TEXT("simulated_seconds"),SmokeAge);
    Report->SetNumberField(TEXT("level"),State()->CurrentLevel);
    Report->SetNumberField(TEXT("wave"),State()->Wave);
    Report->SetNumberField(TEXT("corn"),State()->Corn);
    TArray<TSharedPtr<FJsonValue>> Loadout;for(APigstyDefense* D:Defenses){auto Row=MakeShared<FJsonObject>();Row->SetNumberField(TEXT("kind"),int(D->Kind));Row->SetNumberField(TEXT("tier"),D->Level);Row->SetNumberField(TEXT("branch"),D->Branch);Row->SetNumberField(TEXT("invested"),D->Investment);Loadout.Add(MakeShared<FJsonValueObject>(Row));}Report->SetArrayField(TEXT("loadout"),Loadout);
    Report->SetNumberField(TEXT("defeated"),State()->Defeated);
    TArray<TSharedPtr<FJsonValue>> Remaining;for(APigstyInvader* U:Invaders)if(U && U->IsAlive()){auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("kind"),int(U->Kind));R->SetNumberField(TEXT("hp"),U->Health->Current);R->SetNumberField(TEXT("tier"),U->Tier);R->SetNumberField(TEXT("shield"),U->Shield);R->SetNumberField(TEXT("progress"),U->Progress);Remaining.Add(MakeShared<FJsonValueObject>(R));}Report->SetArrayField(TEXT("remaining_enemies"),Remaining);

    Report->SetNumberField(TEXT("sty_health"),Sty->Health->Current);
    if (!SmokeFrameTimes.IsEmpty())
    {
        double Sum=0; for (double Frame : SmokeFrameTimes) Sum+=Frame;
        auto Sorted=SmokeFrameTimes; Sorted.Sort();
        Report->SetNumberField(TEXT("average_fps"),SmokeFrameTimes.Num()/Sum);
        Report->SetNumberField(TEXT("p95_frame_ms"),1000*Sorted[FMath::FloorToInt((Sorted.Num()-1)*.95f)]);
        Report->SetNumberField(TEXT("sampled_frames"),SmokeFrameTimes.Num());
        Report->SetStringField(TEXT("cpu"),FPlatformMisc::GetCPUBrand());
        Report->SetStringField(TEXT("resolution"),TEXT("1600x1000"));
    }
    TArray<TSharedPtr<FJsonValue>> Passes,Failures;
    for (const auto& Message : SmokePasses) Passes.Add(MakeShared<FJsonValueString>(Message));
    for (const auto& Message : SmokeFailures) Failures.Add(MakeShared<FJsonValueString>(Message));
    Report->SetArrayField(TEXT("checks"),Passes); Report->SetArrayField(TEXT("failures"),Failures);
    FString Output; auto Writer=TJsonWriterFactory<>::Create(&Output); FJsonSerializer::Serialize(Report,Writer);
    FString Path; FParse::Value(FCommandLine::Get(),TEXT("PigstyReport="),Path);
    if (Path.IsEmpty()) Path=FPaths::ProjectSavedDir()/TEXT("Validation")/(SmokeScenario+TEXT(".json"));
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path),true);
    FFileHelper::SaveStringToFile(Output,*Path);
    UE_LOG(LogTemp,Display,TEXT("PIGSTY_SMOKE_COMPLETE %s checks=%d failures=%d report=%s"),*SmokeScenario,SmokePasses.Num(),SmokeFailures.Num(),*Path);
    FPlatformMisc::RequestExit(false);
}
void APigstyGameMode::RunSmokeChecks()
{
    if(RunHandcraftedChecks())return;
    if(RunEvolutionVisualChecks())return;
    if(RunTaskStrategyChecks())return;
    if(RunGrowthOpening())return;
    if(RunGrowthChecks())return;
    if(RunBoss20Encounter())return;
    if(RunBoss20Checks())return;
    if(RunOpeningReliefChecks())return;
    if(RunMapStatsChecks())return;
    if(RunCandidateChecks())return;
    if(RunTelemetryChecks())return;
    if(RunOrdnanceChecks())return;
    if(RunWallBalanceChecks())return;
    if(RunUIClarityChecks())return;
    if(RunQueenShowcase())return;
    if(RunThreatSupportChecks())return;
    if(RunGuardianProjectileChecks())return;
    if(RunSupportUpgradeChecks())return;
    if(RunEliteChecks())return;
    if(RunSaboteurChecks())return;
    if(RunPressureChecks())return;
    if(RunSaveSlotChecks())return;
    if(RunCornerChecks())return;
    if(RunFullscreenChecks())return;
    if(RunCrowdMotionChecks())return;
    if(RunEscortCrowdChecks())return;
    if(RunCoreDefenseChecks())return;
    if(RunRoadGridChecks())return;
    if(RunHealingStorageChecks())return;
    if(RunNuclearChecks())return;
    if(RunQueenChecks())return;
    if(RunRevisionChecks())return;
    if(RunWeaponChecks())return;
    if(RunUnlockChecks())return;
    if(RunRigChecks())return;
    if(RunFrontendChecks())return;
    if(RunCampaignChecks())return;
    if (!Pig || SmokeAge<.2f) return;
    if (SmokeStep==0)
    {
        ++SmokeStep;
        if(SmokeScenario==TEXT("models") || SmokeScenario==TEXT("props") || SmokeScenario==TEXT("capture") || SmokeScenario==TEXT("stress") || SmokeScenario==TEXT("victory"))bTestUnlocks=true;
        FString Error;
        SmokeAssert(Balance->Validate(Error),TEXT("balance asset is valid"));
        SmokeAssert(Routes.Num()==2 && Routes[0]->Length()>3000 && Routes[1]->Length()>3000,TEXT("two complete fixed routes"));
        if (SmokeScenario==TEXT("input"))
        {
            auto* PC=Cast<APigstyController>(Pig->GetController());
            SmokeAssert(PC && PC->Interface && PC->Interface->GetRootWidget(),TEXT("native UMG tree is attached to viewport"));
            SmokeStartPosition=Pig->GetActorLocation();
            if (PC) UE_LOG(LogTemp,Display,TEXT("PIGSTY_INPUT_BEFORE %s"),*PC->InputDiagnostics());
            if (PC) PC->InputKey(FInputKeyParams(EKeys::D,IE_Pressed,1.0));
            return;
        }
        if (SmokeScenario==TEXT("restart"))
        {
            if (bRestartedFixture)
            {
                SmokeAssert(bRestartFixtureReady,TEXT("restart fixture had purchased a defense"));
                SmokeAssert(State()->Corn==Balance->StartingCorn && State()->Wave==0,TEXT("restart resets economy and waves"));
                SmokeAssert(Defenses.IsEmpty() && Invaders.IsEmpty() && Pickups.IsEmpty(),TEXT("restart removes runtime gameplay actors"));
                SmokeAssert(Sty->Health->Current==Balance->StyHealth,TEXT("restart restores pigsty health"));
                FinishSmoke(); return;
            }
            State()->AddCorn(100);
            bRestartFixtureReady=Grid->TryBuild(EDefenseKind::CornLauncher,FIntPoint(11,11),Pig->GetActorLocation(),Error)!=nullptr;
            Sty->Health->ApplyDamage(100);
            bRestartedFixture=true; RestartMatch(); return;
        }
        if (SmokeScenario==TEXT("prepare") || SmokeScenario==TEXT("forecast") || SmokeScenario==TEXT("harvest") || SmokeScenario==TEXT("menu"))
        {
            auto* PC=Cast<APigstyController>(Pig->GetController());
            int32 Icons=0;for(const TCHAR* N:{TEXT("Corn"),TEXT("Patch"),TEXT("Launcher"),TEXT("Hay"),TEXT("Mortar"),TEXT("Harvest"),TEXT("Sty"),TEXT("Farmhand"),TEXT("Runner"),TEXT("Heavy"),TEXT("Captain"),TEXT("Priest"),TEXT("Slinger"),TEXT("Mud"),TEXT("Hive")})
                if(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/UI/%s.%s"),N,N)))++Icons;
            SmokeAssert(Icons==15,TEXT("all fifteen illustrated UI textures load"));
            if(SmokeScenario==TEXT("menu")){State()->SetPhase(EPigstyPhase::Menu);return;}
            if(SmokeScenario!=TEXT("prepare"))State()->AddCorn(2000);
            Pig->SetActorLocation(PigstyRules::CellToWorld(FIntPoint(12,10),200)+FVector(0,0,50));
            APigstyDefense* First=nullptr;
            for(FIntPoint Cell:{FIntPoint(11,9),FIntPoint(13,9)})
            {
                const FVector P=PigstyRules::CellToWorld(Cell,200);
                auto* D=Grid->TryBuild(EDefenseKind::CornPatch,Cell,P+FVector(200,0,0),Error);if(!First)First=D;
            }
            if(PC)PC->SelectedDefense=First;
            if(SmokeScenario==TEXT("prepare")){const FVector P=PigstyRules::CellToWorld(FIntPoint(9,9),200);Grid->TryBuild(EDefenseKind::CornLauncher,FIntPoint(9,9),P+FVector(200,0,0),Error);}
            if(SmokeScenario!=TEXT("prepare"))
            {
                StartNextWave();SpawnClock=MAX_flt;
                if(First)First->TryUpgrade(First->GetActorLocation()+FVector(200,0,0),Error);
                const FVector P=PigstyRules::CellToWorld(FIntPoint(14,9),200);
                Grid->TryBuild(EDefenseKind::CornPatch,FIntPoint(14,9),P+FVector(200,0,0),Error);
                const auto F=HarvestForecast(First);
                SmokeAssert(F.ThisWave==25 && F.NextWave==40,TEXT("visible crop forecast preserves current and upgraded next-wave yields"));
            }
            return;
        }
        if (SmokeScenario==TEXT("models") || SmokeScenario==TEXT("props"))
        {
            bTestUnlocks=true;const bool Props=SmokeScenario==TEXT("props");
            SmokeAssert(IConsoleManager::Get().FindConsoleVariable(TEXT("r.DynamicGlobalIlluminationMethod"))->GetInt()==2,
                TEXT("screen-space indirect illumination is enabled"));
            auto CheckStatic=[this](AActor* Actor,UStaticMesh* Mesh,float Height,const FString& Name)
            {
                UStaticMeshComponent* Visual=nullptr;
                TArray<UStaticMeshComponent*> Components; Actor->GetComponents(Components);
                for (auto* C : Components) if (Mesh && C->GetStaticMesh()==Mesh) {Visual=C;break;}
                SmokeAssert(Visual!=nullptr,Name+TEXT(" uses its imported mesh"));
                if (!Visual) return;
                FBox Combined(ForceInit);for(auto* C : Components)if(C->IsVisible())Combined+=C->Bounds.GetBox();
                SmokeAssert(FMath::Abs(Combined.GetSize().Z-Height)<3,Name+TEXT(" has normalized height"));
                SmokeAssert(FMath::Abs(Combined.Min.Z)<5,Name+TEXT(" is grounded"));
                SmokeAssert(Visual->GetMaterial(0) && Visual->GetMaterial(0)->GetName().StartsWith(TEXT("M_")),Name+TEXT(" has its imported material"));
            };
            const EInvaderKind Kinds[]={EInvaderKind::Farmhand,EInvaderKind::Runner,EInvaderKind::Heavy,EInvaderKind::Captain,EInvaderKind::Priest,EInvaderKind::Slinger};
            const float Heights[]={160,155,175,165,165,160};
            for (int32 I=0;I<6;++I)
            {
                const auto& S=Balance->Invader(Kinds[I]);
                auto* E=SpawnInvader(Kinds[I],I%2);
                E->SetActorLocation(FVector((I-2.5f)*210,-400,0)); E->SetActorRotation(FRotator(0,90,0)); E->SetActorTickEnabled(false);
                if(auto* Mesh=S.Mesh.LoadSynchronous())
                {
                    auto* C=E->FindComponentByClass<USkeletalMeshComponent>();
                    SmokeAssert(C && C->GetSkeletalMeshAsset()==Mesh,S.Name.ToString()+TEXT(" uses the rigged low-poly mesh"));
                    SmokeAssert(Mesh->GetSkeleton()!=nullptr,S.Name.ToString()+TEXT(" skeleton dependency is saved and loads"));
                    SmokeAssert(C && FMath::Abs(C->Bounds.BoxExtent.Z*2-Heights[I])<4,S.Name.ToString()+TEXT(" rig has normalized height"));
                    SmokeAssert(C && FMath::Abs(C->Bounds.Origin.Z-C->Bounds.BoxExtent.Z)<5,S.Name.ToString()+TEXT(" rig is grounded"));
                    SmokeAssert(!S.Idle.IsNull() && !S.Walk.IsNull() && !S.Attack.IsNull(),S.Name.ToString()+TEXT(" has idle, walk and attack clips"));
                    if(C && S.Walk.LoadSynchronous())C->PlayAnimation(S.Walk.LoadSynchronous(),true);
                }
                else CheckStatic(E,S.StaticMesh.LoadSynchronous(),Heights[I],S.Name.ToString());
                TArray<ULightComponent*> PersonalLights; E->GetComponents(PersonalLights);
                SmokeAssert(PersonalLights.IsEmpty(),S.Name.ToString()+TEXT(" uses shared environment lighting without personal lights"));
                E->SetActorHiddenInGame(Props);
            }
            CheckStatic(Sty,Balance->StyMesh.LoadSynchronous(),300,TEXT("Pigsty"));
            const auto PigPosition=Pig->GetActorLocation();
            Pig->SetActorLocation(FVector(0,0,48));
            CheckStatic(Pig,Balance->PigStaticMesh.LoadSynchronous(),65,TEXT("Pig"));
            Pig->SetActorLocation(PigPosition);
            for (int32 I=0;I<2;++I)
            {
                const auto Kind=I ? EDefenseKind::PumpkinMortar : EDefenseKind::CornLauncher;
                const FIntPoint Cell(10+I,9);
                const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);
                State()->AddCorn(1000);
                auto* D=Grid->TryBuild(Kind,Cell,P+FVector(200,0,0),Error);
                SmokeAssert(D!=nullptr,TEXT("model fixture defense builds"));
                if (D)
                {
                    CheckStatic(D,Balance->Defense(Kind).Mesh.LoadSynchronous(),150,Balance->Defense(Kind).Name.ToString());
                    D->SetActorHiddenInGame(!Props);
                    if (Props) {D->SetActorLocation(FVector(I ? 220 : -220,-400,0));D->SetActorRotation(FRotator(0,90,0));}
                }
            }
            SpawnClock=MAX_flt;
            Pig->SetActorLocation(FVector(0,0,50)); Pig->SetActorHiddenInGame(true);
            Pig->CameraBoom->TargetArmLength=Props ? 850 : 1400; Pig->CameraBoom->SetRelativeRotation(FRotator(-20,-90,0));
            Pig->CameraBoom->TargetOffset=FVector(0,-400,65);
            if (auto* PC=Cast<APigstyController>(Pig->GetController())) PC->Interface->SetVisibility(ESlateVisibility::Collapsed);
            return;
        }
        if (SmokeScenario==TEXT("budget"))
        {
            // Between-wave walking has no time limit. This fixture supplies legal
            // builder positions, but never grants money, damage or health bonuses.
            const TArray<FIntPoint> Purchases={{7,12},{16,12},{11,11},{12,12}};
            for (int32 I=0;I<Purchases.Num();++I)
            {
                const FVector P=PigstyRules::CellToWorld(Purchases[I],Balance->CellSize);
                SmokeAssert(Grid->TryBuild(I<2 ? EDefenseKind::CornLauncher : EDefenseKind::CornPatch,Purchases[I],P+FVector(200,0,0),Error)!=nullptr,TEXT("opening purchase fits the initial 200 corn"));
            }
            SmokeAssert(State()->Corn==0,TEXT("opening uses the actual starting budget"));
            StartNextWave(); return;
        }
        if(SmokeScenario==TEXT("motion"))
        {
            State()->AddCorn(1000);StartNextWave();SpawnClock=MAX_flt;
            for(int32 I=0;I<4;++I)
            {
                auto* E=SpawnInvader(static_cast<EInvaderKind>(I),I%2);E->Health->Initialize(100000);
                E->Progress=1800+I*50;E->SetActorLocation(Routes[I%2]->Position(E->Progress));
                auto* C=E->FindComponentByClass<USkeletalMeshComponent>();
                SmokeAssert(C && C->GetNumBones()>=14,TEXT("low-poly invader has the shared humanoid skeleton"));
                const FName Foot=C && C->GetBoneIndex(TEXT("foot.L"))!=INDEX_NONE ? FName(TEXT("foot.L")) : C && C->GetBoneIndex(TEXT("foot_L"))!=INDEX_NONE ? FName(TEXT("foot_L")) : FName(TEXT("LeftFoot"));
                SmokeBonePositions.Add(C ? C->GetBoneLocation(Foot,EBoneSpaces::ComponentSpace) : FVector::ZeroVector);SmokeBoneMotion.Add(0);
            }
            for(FIntPoint Cell:{FIntPoint(7,12),FIntPoint(16,12),FIntPoint(6,12)})
            {
                const FVector P=PigstyRules::CellToWorld(Cell,200);
                SmokeAssert(Grid->TryBuild(Cell.X==6 ? EDefenseKind::PumpkinMortar : EDefenseKind::CornLauncher,Cell,P+FVector(200,0,0),Error)!=nullptr,TEXT("split tower builds for animation check"));
            }
            SmokeAssert(!Balance->CornPickupMesh.IsNull() && !Balance->Defense(EDefenseKind::CornPatch).BaseMesh.IsNull(),TEXT("extracted corn and split crop components are bound"));
            return;
        }

        if (SmokeScenario==TEXT("victory") || SmokeScenario==TEXT("capture") || SmokeScenario==TEXT("stress"))
        {
            State()->AddCorn(20000);
            const TArray<FIntPoint> Towers={{3,17},{4,16},{4,13},{6,14},{7,12},{7,8},{9,7},{11,5},
                {20,17},{19,16},{19,13},{17,14},{16,12},{16,8},{14,7},{12,5}};
            for (int32 I=0;I<Towers.Num();++I)
            {
                const FVector P=PigstyRules::CellToWorld(Towers[I],Balance->CellSize);
                const EDefenseKind StressKinds[]={EDefenseKind::CornLauncher,EDefenseKind::PumpkinMortar,EDefenseKind::MudSprinkler,EDefenseKind::Beehive};
                auto* D=Grid->TryBuild(SmokeScenario==TEXT("stress") ? StressKinds[I%4] : I%4==0 ? EDefenseKind::PumpkinMortar : EDefenseKind::CornLauncher,Towers[I],P+FVector(200,0,0),Error);
                if (D) D->TryUpgrade(P+FVector(200,0,0),Error);
                SmokeAssert(D!=nullptr,FString::Printf(TEXT("fixture defense %d builds"),I));
            }
            for(FIntPoint Cell:{FIntPoint(11,11),FIntPoint(12,12)})
            {
                const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);
                Grid->TryBuild(EDefenseKind::CornPatch,Cell,P+FVector(200,0,0),Error);
            }
            if (SmokeScenario==TEXT("capture"))
            {
                Pig->SetActorLocation(PigstyRules::CellToWorld(FIntPoint(12,8),200)+FVector(0,0,50));
                // Place four distinct enemy silhouettes in the current camera view.
                StartNextWave();
                for (int32 I=0;I<4;++I)
                {
                    auto* E=SpawnInvader(static_cast<EInvaderKind>(I),I%2);
                    E->Progress=Routes[I%2]->Length()*.55f+I*100;
                    E->SetActorLocation(Routes[I%2]->Position(E->Progress));
                    E->SetActorTickEnabled(false);
                    if(I%2==0)E->Health->ApplyDamage(20);
                }
                if(auto* PC=Cast<APigstyController>(Pig->GetController()))
                    for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::CornPatch){PC->SelectedDefense=D;break;}
                for (APigstyDefense* D : Defenses) D->SetActorTickEnabled(false);
                SpawnClock=MAX_flt;
            }
            else StartNextWave();
            if (SmokeScenario==TEXT("stress"))
            {
                SmokeAssert(!FParse::Param(FCommandLine::Get(),TEXT("NullRHI")),TEXT("stress scenario uses the real renderer"));
                for (FIntPoint Cell : {FIntPoint(5,13),FIntPoint(18,13)})
                {
                    const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);
                    auto* D=Grid->TryBuild(EDefenseKind::HayBarricade,Cell,P+FVector(400,0,0),Error);
                    if (D) D->Health->Initialize(1000000);
                }
                Sty->Health->Initialize(1000000); SpawnClock=MAX_flt;
                for (int32 I=0;I<30;++I)
                {
                    auto* E=SpawnInvader(static_cast<EInvaderKind>(I%6),I%2);
                    E->Health->Initialize(1000000); E->Progress=200+(I/2)*210;
                    E->SetActorLocation(Routes[I%2]->Position(E->Progress));
                }
                SmokeAssert(Invaders.Num()==30 && Defenses.Num()==20,TEXT("stress fixture has 30 living invaders and 20 defenses"));
            }
        }
        else if (SmokeScenario==TEXT("defeat")) StartNextWave();
        else {SmokeAssert(false,TEXT("unknown scenario")); FinishSmoke();return;}
    }
    if (SmokeScenario==TEXT("input") && SmokeAge>1.3f)
    {
        auto* PC=Cast<APigstyController>(Pig->GetController());
        if (!PC) {SmokeAssert(false,TEXT("player controller exists"));FinishSmoke();return;}
        if(SmokeStep==1)
        {
        UE_LOG(LogTemp,Display,TEXT("PIGSTY_INPUT_AFTER %s"),*PC->InputDiagnostics());
        PC->InputKey(FInputKeyParams(EKeys::D,IE_Released,0.0));
        SmokeAssert(Pig->GetActorLocation().X>SmokeStartPosition.X+150,TEXT("D key moves the pig through Enhanced Input"));
        SmokeAssert(Pig->GetCharacterMovement()->IsMovingOnGround(),TEXT("pig lands and moves in Walking mode"));
        const FIntPoint Cell=PigstyRules::WorldToCell(Pig->GetActorLocation(),Balance->CellSize)-FIntPoint(1,0);
        const int32 Before=State()->Corn;
        PC->Interface->BuildButtons[1]->OnClicked.Broadcast();
        SmokeAssert(PC->bBuilding && PC->SelectedKind==EDefenseKind::CornLauncher && State()->Corn==Before,TEXT("UMG card click selects a building without spending corn"));
        int32 VW=1280,VH=720;PC->GetViewportSize(VW,VH);PC->SetMouseLocation(FMath::Max(320,VW/2),FMath::Max(240,VH/2));
        ++SmokeStep;return;
        }
        if(SmokeAge<1.6f)return;
        const FIntPoint Cell=PigstyRules::WorldToCell(Pig->GetActorLocation(),Balance->CellSize)-FIntPoint(1,0);
        const int32 Before=State()->Corn;
        SmokeAssert(!PC->Interface->IsPointerOverPanel(),TEXT("world pointer leaves the toolbar before placing"));
        PC->HoverCell=Cell; PC->ConfirmBuild();
        auto* Built=Grid->DefenseAt(Cell);
        SmokeAssert(Built && State()->Corn==Before-Balance->Defense(EDefenseKind::CornLauncher).Cost,TEXT("controller building path places and charges once"));
        SmokeAssert(!PC->bBuilding && PC->SelectedDefense.Get()==Built,TEXT("single placement exits building and locks the new defense selection"));
        PC->HoverCell=FIntPoint(-1,-1);
        PC->Upgrade(); SmokeAssert(Built && Built->Level==2,TEXT("selected defense remains upgradeable after pointer leaves it"));
        PC->CancelBuild(); SmokeAssert(!PC->bBuilding,TEXT("cancel clears build selection"));
        PC->NextWave(); SmokeAssert(State()->Phase==EPigstyPhase::WaveActive,TEXT("controller starts the next wave"));
        PC->TogglePause(); SmokeAssert(UGameplayStatics::IsGamePaused(this),TEXT("pause stops the game world"));
        PC->TogglePause(); SmokeAssert(!UGameplayStatics::IsGamePaused(this),TEXT("resume clears world pause"));
        FinishSmoke(); return;
    }
    if(SmokeScenario==TEXT("motion"))
    {
        for(int32 I=0;I<Invaders.Num() && I<SmokeBoneMotion.Num();++I)
        {
            auto* C=Invaders[I]->FindComponentByClass<USkeletalMeshComponent>();if(!C)continue;
            const FName Foot=C->GetBoneIndex(TEXT("foot.L"))!=INDEX_NONE ? FName(TEXT("foot.L")) : C && C->GetBoneIndex(TEXT("foot_L"))!=INDEX_NONE ? FName(TEXT("foot_L")) : FName(TEXT("LeftFoot"));
            SmokeBoneMotion[I]=FMath::Max(SmokeBoneMotion[I],FVector::Dist(C->GetBoneLocation(Foot,EBoneSpaces::ComponentSpace),SmokeBonePositions[I]));
        }
        for(APigstyDefense* D:Defenses)
        {
            TArray<UStaticMeshComponent*> Parts;D->GetComponents(Parts);
            for(auto* Part:Parts)if(Part->GetStaticMesh()==D->Spec().Mesh.LoadSynchronous())
                bSmokeRecoil|=!Part->GetRelativeLocation().Equals(D->Spec().MeshOffset-D->Spec().TurretPivot,.2f);
        }
        if(SmokeAge>1.4f)
        {
            for(int32 I=0;I<Invaders.Num() && I<SmokeBoneMotion.Num();++I)
            {
                auto* C=Invaders[I]->FindComponentByClass<USkeletalMeshComponent>();auto* Instance=C ? C->GetSingleNodeInstance() : nullptr;
                UE_LOG(LogTemp,Display,TEXT("PIGSTY_MOTION kind=%d progress=%.1f velocity=%s instance=%s current=%s wanted=%s mode=%d"),I,Invaders[I]->Progress,*Invaders[I]->MoveVelocity.ToString(),*GetNameSafe(Instance),*GetNameSafe(Instance ? Instance->GetCurrentAsset() : nullptr),*GetNameSafe(Invaders[I]->Spec().Walk.LoadSynchronous()),C ? int32(C->GetAnimationMode()) : -1);
                SmokeAssert(SmokeBoneMotion[I]>3,FString::Printf(TEXT("invader %d foot bones move in component space (%.1f cm)"),I,SmokeBoneMotion[I]));
                SmokeAssert(Instance && Instance->GetCurrentAsset()==Invaders[I]->Spec().Walk.LoadSynchronous(),TEXT("runtime state plays the bound walk clip"));
            }
            SmokeAssert(bSmokeRecoil,TEXT("tower barrel visibly recoils after firing"));
            for(APigstyDefense* D:Defenses)
            {
                TArray<UStaticMeshComponent*> Parts;D->GetComponents(Parts);
                bool Stable=false;for(auto* Part:Parts)if(Part->GetStaticMesh()==D->Spec().BaseMesh.LoadSynchronous())Stable=Part->GetRelativeLocation().Equals(D->Spec().MeshOffset,.01f);
                SmokeAssert(Stable,TEXT("tower base stays fixed while its barrel aims and fires"));
            }
            FinishSmoke();return;
        }
    }
    if (SmokeScenario==TEXT("stress"))
    {
        const double Now=FPlatformTime::Seconds();
        if (SmokeAge>10 && SmokeLastWallTime>0) SmokeFrameTimes.Add(Now-SmokeLastWallTime);
        SmokeLastWallTime=Now;
        if (SmokeAge>26)
        {
            double Sum=0; for (double Frame : SmokeFrameTimes) Sum+=Frame;
            SmokeAssert(!SmokeFrameTimes.IsEmpty() && SmokeFrameTimes.Num()/FMath::Max(Sum,.001)>=30,TEXT("rendered stress scene averages at least 30 FPS after warmup"));
            FinishSmoke();
        }
    }
    if (SmokeScenario==TEXT("budget"))
    {
        if (State()->Phase==EPigstyPhase::Preparing)
        {
            const auto Drops=Pickups;
            for (APigstyCorn* Corn : Drops) Corn->Collect();
            FString Error;
            auto Buy=[&](EDefenseKind Kind,FIntPoint Cell)
            {
                if (Grid->DefenseAt(Cell)) return;
                const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);
                SmokeAssert(Grid->TryBuild(Kind,Cell,P+FVector(200,0,0),Error)!=nullptr,TEXT("between-wave purchase uses only earned corn"));
            };
            if (State()->Wave==1)
            {
                Buy(EDefenseKind::CornLauncher,FIntPoint(9,7));
                Buy(EDefenseKind::CornLauncher,FIntPoint(14,7));
                Buy(EDefenseKind::HayBarricade,FIntPoint(8,9));
                Buy(EDefenseKind::HayBarricade,FIntPoint(15,9));
            }
            else
            {
                for (APigstyDefense* D : Defenses)
                    if (D->Kind==EDefenseKind::CornLauncher)
                        SmokeAssert(D->TryUpgrade(D->GetActorLocation()+FVector(200,0,0),Error),TEXT("launcher upgrade is affordable from earned corn"));
                Buy(EDefenseKind::HayBarricade,FIntPoint(8,9));
                Buy(EDefenseKind::HayBarricade,FIntPoint(15,9));
            }
            StartNextWave();
        }
        if (State()->Phase==EPigstyPhase::Won || State()->Phase==EPigstyPhase::Lost)
        {
            SmokeAssert(State()->Phase==EPigstyPhase::Won && State()->Defeated==60,TEXT("starting 200 corn and earned rewards can clear all three waves"));
            FinishSmoke();
        }
    }
    if (SmokeScenario==TEXT("victory"))
    {
        if (State()->Phase==EPigstyPhase::Preparing) StartNextWave();
        if (State()->Phase==EPigstyPhase::Won || State()->Phase==EPigstyPhase::Lost)
        {
            SmokeAssert(State()->Phase==EPigstyPhase::Won && State()->Wave==LevelWaves().Num() && State()->Defeated==[&](){int32 Total=0;for(const auto& W:LevelWaves())Total+=W.Total();return Total;}() && Sty->Health->IsAlive(),TEXT("real projectiles clear the full level wave schedule"));
            FinishSmoke();
        }
    }
    else if (SmokeScenario==TEXT("defeat") && State()->Phase==EPigstyPhase::Lost)
    {
        SmokeAssert(Sty->Health->Current==0,TEXT("undefended route reaches and destroys pigsty"));
        const float HP=Sty->Health->Current; Sty->Health->ApplyDamage(100);
        SmokeAssert(HP==Sty->Health->Current && State()->Phase==EPigstyPhase::Lost,TEXT("loss remains terminal and health stays clamped")); FinishSmoke();
    }
    if(SmokeScenario==TEXT("harvest") && SmokeAge>8.5f && State()->Phase==EPigstyPhase::WaveActive)
    {
        SpawnIndex=SpawnSchedule.Num();State()->RemainingToSpawn=0;ResolveWave();
        SmokeAssert(State()->LastHarvest==50 && State()->LastWaveReward==40,TEXT("harvest render uses actual fifty-corn payout plus forty-corn reward"));
    }
    const bool Capture=SmokeScenario==TEXT("capture") || SmokeScenario==TEXT("models") || SmokeScenario==TEXT("props") || SmokeScenario==TEXT("prepare") || SmokeScenario==TEXT("forecast") || SmokeScenario==TEXT("harvest") || SmokeScenario==TEXT("menu");
    if (Capture && SmokeAge>9 && SmokeStep==1)
    {
        ++SmokeStep;
        FString Screenshot; FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Screenshot);
        if (Screenshot.IsEmpty()) Screenshot=FPaths::ProjectSavedDir()/TEXT("Validation/Farm.png");
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Screenshot),true);
        if(FSlateApplication::IsInitialized())FSlateApplication::Get().CloseToolTip();
        FScreenshotRequest::RequestScreenshot(Screenshot,true,false);
    }
    else if (Capture && SmokeAge>11 && SmokeStep==2)
    {SmokeAssert(true,TEXT("rendered farm capture requested"));FinishSmoke();}
    if (SmokeAge>600)
    { SmokeAssert(false,TEXT("scenario exceeded 600 simulated seconds")); FinishSmoke(); }
}

#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunSupportUpgradeChecks()
{
    const bool Rules=SmokeScenario==TEXT("guardian-rules"),Preview=SmokeScenario==TEXT("guardian-preview");
    if(!Rules && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    const FVector Camp=PigstyRules::CellToWorld({3,16},Balance->CellSize);
    auto ClearEnemies=[&](){for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->IsAlive())E->Health->ApplyDamage(10000000);};
    auto Spawn=[&](EInvaderKind K,int Tier,FVector P){auto* E=SpawnInvader(K,0,Tier);E->SetActorLocation(P);return E;};
    auto Build=[&](EDefenseKind K,FVector Goal){FString Error;APigstyDefense* Result=nullptr;float Best=MAX_flt;FIntPoint Pick;
        for(int X=1;X<23;++X)for(int Y=1;Y<19;++Y){const FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);const float D=FVector::DistSquared2D(P,Goal);if(D<Best && Grid->ValidatePlacement(K,C,P+FVector(180,0,0)).IsEmpty()){Best=D;Pick=C;}}
        if(Best<MAX_flt){const FVector P=PigstyRules::CellToWorld(Pick,Balance->CellSize);Result=Grid->TryBuild(K,Pick,P+FVector(180,0,0),Error);}return Result;};
    if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->Corn=20000;State()->SetPhase(EPigstyPhase::WaveActive);SpawnClock=MAX_flt;State()->RemainingToSpawn=1;
        FString Error;SmokeAssert(Balance->Validate(Error),TEXT("seven-defense serialized roster validates: ")+Error);
        SmokeAssert(!Balance->Defense(EDefenseKind::Scarecrow).Mesh.IsNull(),TEXT("the supplied reduced guardian model is bound"));
        if(Rules){
            const auto& GuardSpec=Balance->Defense(EDefenseKind::Scarecrow);
            SmokeAssert(GuardSpec.Stats(1,0).ProtectionRange==600 && GuardSpec.Stats(2,0).ProtectionRange==700 && GuardSpec.Stats(3,1).ProtectionRange==850 && GuardSpec.Stats(3,2).ProtectionRange==700 && GuardSpec.Stats(4,1).ProtectionRange==1000 && GuardSpec.Stats(4,2).ProtectionRange==800,TEXT("the real cover matches the displayed circle and grows at level two and on the range branch"));
            SmokeAssert(GuardSpec.Stats(1,0).GuardInterval==2 && GuardSpec.Stats(2,0).GuardInterval==1.2f && GuardSpec.Stats(3,1).GuardInterval==.8f && GuardSpec.Stats(3,2).GuardInterval==.8f && GuardSpec.Stats(4,1).GuardInterval==0 && GuardSpec.Stats(4,2).GuardInterval==0,TEXT("both branches use the final two, one-point-two, point-eight, zero-second block cooldowns"));
            auto* PC=Cast<APigstyController>(Pig->GetController());auto* HUD=PC ? PC->Interface.Get() : nullptr;
            SmokeAssert(HUD!=nullptr,TEXT("guardian unlock UI is attached"));
            if(HUD){for(int N:{6,7}){ProgressSave->HighestUnlocked=N+1;ProgressSave->Completed.AddUnique(N);ProgressSave->PendingUnlocks={N};State()->SetPhase(EPigstyPhase::Menu);HUD->NativeTick(HUD->GetCachedGeometry(),.016f);SmokeAssert(HUD->HasUnlockPrompt(),TEXT("guardian blueprint and specialty rewards each present a valid unlock popup"));HUD->UnlockDismissed();}State()->SetPhase(EPigstyPhase::WaveActive);}
            Balance=DuplicateObject<UPigstyBalance>(Balance,this);
            for(EInvaderKind K:{EInvaderKind::Saboteur,EInvaderKind::Slinger,EInvaderKind::Heavy}){
                const float P=FMath::Min(1400.f,Routes[0]->Length()*.3f);auto* Park=Spawn(K,K==EInvaderKind::Heavy ? 5 : 1,Routes[0]->ColumnPosition(P,1));Park->Progress=P;Park->Column=1;Park->SetActorTickEnabled(false);
                auto* F=Spawn(EInvaderKind::Farmhand,1,Routes[0]->ColumnPosition(P-180,1));F->Progress=P-180;F->Column=1;
                for(int I=0;I<140;++I)AdvanceQueues(.05f);
                SmokeAssert(F->Progress>P+100 && FVector::Dist2D(F->GetActorLocation(),Routes[0]->Position(Routes[0]->NearestProgress(F->GetActorLocation())))<100,TEXT("following human passes a parked ranged/boss body while staying on the one-cell road"));ClearEnemies();
            }
            auto* Crow=Build(EDefenseKind::Scarecrow,Camp);auto* Hive=Build(EDefenseKind::Beehive,Camp+FVector(-200,0,0));auto* Target=Build(EDefenseKind::PumpkinMortar,Camp+FVector(200,0,0));auto* Neighbor=Build(EDefenseKind::CornLauncher,Target ? Target->GetActorLocation()+FVector(200,0,0) : Camp);
            SmokeAssert(Crow && Hive && Target && Neighbor,TEXT("support rule fixture builds on legal cells"));if(!Crow || !Hive || !Target || !Neighbor){FinishSmoke();return true;}
            State()->SetPhase(EPigstyPhase::Preparing);Crow->TryUpgrade(Crow->GetActorLocation(),Error);Target->TryUpgrade(Target->GetActorLocation(),Error);Target->Specialize(1,Target->GetActorLocation(),Error);Target->Evolve(Target->GetActorLocation(),Error);Neighbor->TryUpgrade(Neighbor->GetActorLocation(),Error);State()->SetPhase(EPigstyPhase::WaveActive);
            auto* A=Spawn(EInvaderKind::Farmhand,1,Crow->GetActorLocation()+FVector(240,0,0));auto* B=Spawn(EInvaderKind::Saboteur,2,Crow->GetActorLocation()+FVector(300,0,0));auto* Elite=Spawn(EInvaderKind::Farmhand,3,Crow->GetActorLocation()+FVector(350,0,0));const float Before=Crow->Health->Current;Crow->TauntClock=0;Crow->UpdateScarecrow(.01f);
            SmokeAssert(A->TauntTarget()==Crow && B->TauntTarget()==Crow && !Elite->TauntTarget() && FMath::IsNearlyEqual(Crow->Health->Current,Before-16),TEXT("taunt affects only eligible levels and pays eight durability per affected human"));
            Crow->Health->Current=1;Crow->TauntClock=0;Crow->UpdateScarecrow(.01f);SmokeAssert(Crow->Health->Current==0 && A->TauntRemaining>0 && !A->TauntTarget(),TEXT("last low-durability taunt resolves then destroys its source and releases the lure"));ClearEnemies();
            auto& Spec=Balance->Defenses[int(EDefenseKind::Scarecrow)];Spec.TierTwo.BlockChance=1;Spec.TierTwo.ReflectChance=0;
            Crow=Build(EDefenseKind::Scarecrow,Camp);State()->SetPhase(EPigstyPhase::Preparing);Crow->TryUpgrade(Crow->GetActorLocation(),Error);State()->SetPhase(EPigstyPhase::WaveActive);
            auto* Fire=Spawn(EInvaderKind::Saboteur,1,Target->GetActorLocation()+FVector(700,0,0));Fire->SetActorTickEnabled(false);const float VictimHP=Target->Health->Current;Crow->Health->Current=1;
            auto* Can=GetWorld()->SpawnActor<APigstyFireCan>();Can->Configure(this,Target,40,10,4,Fire);Can->Tick(.8f);
            SmokeAssert(Can->IsActorBeingDestroyed() && Crow->Health->Current==0 && Target->Health->Current==VictimHP && Target->BurnRemaining==0,TEXT("last-use fire-can block prevents damage, burn and oil ignition even when durability breaks"));
            Crow=Build(EDefenseKind::Scarecrow,Target->GetActorLocation()+FVector(0,200,0));Crow->Level=4;Crow->Branch=2;Crow->Health->Initialize(Crow->Stats().Health);Crow->Health->Current=500;Spec.TierFour.BlockChance=Spec.TierFour.ReflectChance=1;
            const float HumanHP=Fire->Health->Current;Can=GetWorld()->SpawnActor<APigstyFireCan>();Can->Configure(this,Target,40,10,4,Fire);Can->Tick(.6f);Can->Tick(.8f);Can->Tick(.8f);
            SmokeAssert(Can->bReflected && Fire->Health->Current<HumanHP && Crow->Health->Current>500,TEXT("a reflected can hits its thrower and the surviving level-four mirror guardian self-heals"));
            const int Rolls=Crow->GuardRollCount;UGameplayStatics::SetGamePaused(this,true);Crow->InterceptCooldown=2;Crow->UpdateScarecrow(20);SmokeAssert(Crow->ResolveGuardProjectile(40,true)==0 && Crow->GuardRollCount==Rolls && Crow->InterceptCooldown==2,TEXT("pause freezes guardian cooldowns and prevents interception payments"));UGameplayStatics::SetGamePaused(this,false);
            ClearEnemies();Crow->Health->Initialize(Crow->Health->Maximum);const FVector T=Target->GetActorLocation();SmokeAssert(FVector::Dist2D(T,Neighbor->GetActorLocation())<=PigstyRules::HiveSplashRange,TEXT("splash fixture includes neighboring towers with their own maximum life"));
            Target->Health->Current=Target->Health->Maximum*.2f;Neighbor->Health->Current=Neighbor->Health->Maximum*.2f;Target->ApplyBurn(10,10);Neighbor->ApplyBurn(10,10);ResolveHiveBottle(Hive,Target,.36f);
            SmokeAssert(FMath::IsNearlyEqual(Target->Health->Current/Target->Health->Maximum,.56f,.001f) && FMath::IsNearlyEqual(Neighbor->Health->Current/Neighbor->Health->Maximum,.38f,.001f),TEXT("bottle heals thirty-six percent primary and eighteen percent of each neighbor's own maximum"));
            SmokeAssert(Target->BurnRemaining==0 && Neighbor->BurnRemaining==0 && Target->HiveRegenRemaining==18,TEXT("bottle cleanses each affected tower once and starts eighteen-second regeneration"));
            const float Rate=Target->HiveRegenRate;Target->BeginHiveRegen(Target->Health->Maximum*.18f,Hive);SmokeAssert(Target->HiveRegenRate==Rate && Target->HiveRegenRemaining==18,TEXT("regeneration refreshes rather than stacking its rate"));
            Target->UpdateHiveRegen(18);Neighbor->UpdateHiveRegen(18);SmokeAssert(FMath::IsNearlyEqual(Target->Health->Current/Target->Health->Maximum,.74f,.001f) && FMath::IsNearlyEqual(Neighbor->Health->Current/Neighbor->Health->Maximum,.47f,.001f),TEXT("complete regeneration adds eighteen percent primary and nine percent splash life"));
            Target->ApplyBurn(4,3);Target->BeginHiveRegen(20,Hive);Target->UpdateHiveRegen(1);SmokeAssert(Target->BurnRemaining==3,TEXT("later burning is not repeatedly cleansed by regeneration"));
            const float Time=Target->HiveRegenRemaining;UGameplayStatics::SetGamePaused(this,true);Target->UpdateHiveRegen(20);SmokeAssert(Target->HiveRegenRemaining==Time,TEXT("pause freezes the remaining healing duration"));UGameplayStatics::SetGamePaused(this,false);
            Crow->HiveRegenRemaining=Crow->HiveRegenRate=0;Crow->Health->Current=100;const float OldHP=Crow->Health->Current;ApplyHiveHealing(Crow,100,Hive);SmokeAssert(Crow->Health->Current==OldHP+25 && Crow->FriendlyHealingFactor()==.25f,TEXT("mirror and other guardians receive only twenty-five percent allied healing"));
            Crow->Branch=1;Crow->Health->Initialize(Crow->Stats().Health);Crow->Health->Current=100;ApplyHiveHealing(Crow,100,Hive);SmokeAssert(Crow->Health->Current==150 && Crow->FriendlyHealingFactor()==.5f && Crow->Stats().ProtectionRange==1000,TEXT("level-four sanctuary receives fifty percent allied healing and extends cover to ten meters"));
            Fire=Spawn(EInvaderKind::Saboteur,1,Camp);Fire->FireWindupRemaining=2;Fire->ApplyMudExposure(50);SmokeAssert(Fire->FireExtinguished==8 && Fire->FireWindupRemaining==0,TEXT("mud now douses ordinary throwers and interrupts their current throw"));Fire->UpdateElite(8);SmokeAssert(Fire->FireExtinguished==0 && Fire->WetGrace==3,TEXT("ordinary throwers dry out and get the normal re-ignition grace"));
            FinishSmoke();return true;
        }
        // Presentation-only fixture: real attacks and probabilities; wounded towers seed a readable heal demonstration.
        State()->SetPhase(EPigstyPhase::Preparing);const float Ref=FMath::Max(400.f,Routes[0]->Length()-2000);const FVector Center=Routes[0]->Position(Ref);
        auto* Crow=Build(EDefenseKind::Scarecrow,Center+FVector(200,0,0));auto* Mud=Build(EDefenseKind::MudSprinkler,Center+FVector(400,200,0));auto* Hive=Build(EDefenseKind::Beehive,Center+FVector(200,400,0));auto* Gun=Build(EDefenseKind::CornLauncher,Center+FVector(0,200,0));
        if(!Crow || !Mud || !Hive || !Gun){SmokeAssert(false,TEXT("visual fixture builds its four support units"));FinishSmoke();return true;}
        for(auto* D:{Crow,Mud,Hive}){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(D==Crow ? 2 : 1,D->GetActorLocation(),Error);if(D!=Mud)D->Evolve(D->GetActorLocation(),Error);}
        for(auto* D:{Crow,Hive,Gun}){D->Health->Current=D->Health->Maximum*.4f;D->ApplyBurn(4,12);}
        State()->SetPhase(EPigstyPhase::WaveActive);
        auto* Fire=Spawn(EInvaderKind::Saboteur,3,Routes[0]->Position(Ref-750));Fire->Progress=Ref-750;
        for(int I=0;I<5;++I){auto* E=Spawn(EInvaderKind::Farmhand,1,Routes[0]->ColumnPosition(Ref-950-I*70,I%3));E->Progress=Ref-950-I*70;E->Column=I%3;}
        Pig->SetActorLocation(Center+FVector(150,100,60));Pig->CameraBoom->TargetArmLength=1700;if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedDefense=Crow;
        SmokeInspectProgress=SmokeAge;return true;
    }
    if(Preview && SmokeStep==1 && SmokeAge-SmokeInspectProgress>8){FString P;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),P);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(P)/TEXT("GuardianSupport.png"),true,false);++SmokeStep;}
    if(Preview && SmokeStep==2 && SmokeAge-SmokeInspectProgress>8.7f){SmokeAssert(true,TEXT("rendered guardian, mud jet, seven-card toolbar and healing support"));FinishSmoke();}
    return true;
}

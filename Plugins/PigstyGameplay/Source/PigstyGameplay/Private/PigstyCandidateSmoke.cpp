#include "PigstyWorld.h"
#include "PigstyEffects.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

bool APigstyGameMode::RunCandidateChecks()
{
    if(SmokeScenario!=TEXT("candidate-basic"))return false;if(SmokeAge<.5f)return true;
    SmokeAssert(!Balance->CandidateVersion.IsEmpty(),TEXT("candidate preset is explicitly active"));
    bTestUnlocks=true;State()->Corn=100000;State()->SetPhase(EPigstyPhase::Preparing);
    int Count=0;for(const auto& S:Balance->Defenses)for(int T=1;T<=S.MaximumTier();++T)for(int B=T<3 ? 0 : 1;B<=(T<3 ? 0 : 2);++B)if(S.StagePrice(T,B)>0)++Count;
    SmokeAssert(Count==46,TEXT("all 46 stages are addressable"));
    auto Build=[&](EDefenseKind K,int T,int B,FVector P){auto* D=GetWorld()->SpawnActor<APigstyDefense>(P,FRotator::ZeroRotator);D->Configure(this,K,{12,8});D->SetActorTickEnabled(false);Defenses.Add(D);State()->TrySpendCorn(D->Spec().Cost);FString Error;bool OK=true;if(T>=2)OK&=D->TryUpgrade(P,Error);if(T>=3)OK&=D->Specialize(B,P,Error);while(D->Level<T && OK)OK&=D->Evolve(P,Error);SmokeAssert(OK,TEXT("candidate builds through paid upgrade APIs"));return D;};
    auto* HealPatch=Build(EDefenseKind::CornPatch,3,1,{0,0,0});auto* Gather=Build(EDefenseKind::CornPatch,3,2,{200,0,0});
    SmokeAssert(HealPatch->Investment==175 && Gather->Investment==130,TEXT("branch-specific prices produce distinct real investment"));
    auto* Rapid=Build(EDefenseKind::CornLauncher,5,2,{0,-200,0});auto* Heavy=Build(EDefenseKind::PumpkinMortar,5,1,{200,-200,0});auto* Cluster=Build(EDefenseKind::PumpkinMortar,5,2,{400,-200,0});
    SmokeAssert(Rapid->Investment==885 && Heavy->Investment==1320 && Cluster->Investment==1220,TEXT("late-stage cumulative prices match approved plan"));
    auto* Swarm=Build(EDefenseKind::Beehive,4,1,{0,200,0});Swarm->HealingCharges=2;Swarm->NectarCharges=1;FString Error;Swarm->Evolve(Swarm->GetActorLocation(),Error);
    SmokeAssert(Swarm->Level==5 && Swarm->Investment==950 && Swarm->HealingCharges==2 && Swarm->NectarCharges==2,TEXT("fifth-tier swarm preserves bottles and grants one emergency charge"));
    auto* Queen=Build(EDefenseKind::Beehive,5,2,{-200,-200,0});
    SmokeAssert(Queen->Investment==1280 && Queen->Stats().Vulnerability==0 && Queen->Range()==1400,TEXT("queen has dedicated damage role and reduced reach"));
    State()->SetPhase(EPigstyPhase::WaveActive);Defenses.Empty();Defenses.Add(Swarm);Defenses.Add(Rapid);Rapid->Health->Current=Rapid->Health->Maximum*.36f;
    Swarm->NectarCharges=2;const float Before=Rapid->Health->Current;Rapid->Health->ApplyDamage(1);
    SmokeAssert(Swarm->NectarCharges==1 && Rapid->Health->Current>Before,TEXT("surviving low-health buildings receive immediate emergency healing"));
    Rapid->Health->Current=20;Rapid->Health->ApplyDamage(1);SmokeAssert(Swarm->NectarCharges==1,TEXT("shared four-second target lock prevents emergency chaining"));
    Rapid->NectarLockUntil=0;Rapid->Health->Current=1;Rapid->Health->ApplyDamage(10000);SmokeAssert(Rapid->Health->Current==0 && Swarm->NectarCharges==1,TEXT("nectar cannot counter damage larger than health plus one charge"));
    Defenses.Empty();Defenses.Add(Queen);Queen->RoyalChargeRemaining=0;Queen->QueenClock=0;Queen->UpdateCandidateSupport(.1f);
    SmokeAssert(Queen->RoyalChargeRemaining>0 && Queen->RageRemaining==0,TEXT("king enchants without self-rage or team-rage"));
    Queen->ApplyRateSupport(6,.25f,17);SmokeAssert(FMath::IsNearlyEqual(Queen->RateFactor(),1.25f) && Queen->DamageFactor()==1,TEXT("swarm support has attack rate only and no hidden damage multiplier"));
    Queen->RageRemaining=0;const float Charges=Swarm->NectarCharges;UGameplayStatics::SetGamePaused(this,true);Swarm->Tick(3);SmokeAssert(Swarm->NectarCharges==Charges,TEXT("pause freezes emergency charge production"));UGameplayStatics::SetGamePaused(this,false);
    auto* Guard=Build(EDefenseKind::Scarecrow,4,2,{800,0,0});Defenses.Empty();Defenses.Add(Guard);Guard->SpendGuardDurability(100);Guard->RewardReflection();
    SmokeAssert(FMath::IsNearlyEqual(Guard->Health->Current,975),TEXT("reflection refund is capped by actual durability spent"));Guard->SpendGuardDurability(100);const float GuardHP=Guard->Health->Current;Guard->RewardReflection();SmokeAssert(Guard->Health->Current==GuardHP,TEXT("reflection heal has separate cooldown"));
    Guard->HiveRegenEffects.Empty();Guard->BeginHiveRegen(180,Swarm);Guard->UpdateHiveRegen(9);Guard->BeginHiveRegen(18,Swarm);
    SmokeAssert(Guard->HiveRegenEffects.Num()==1 && Guard->HiveRegenEffects[0].Remaining<9.01f,TEXT("weaker regeneration cannot refresh the stronger expiration"));
    Invaders.Empty();auto Person=[&](FVector P){auto* E=GetWorld()->SpawnActor<APigstyInvader>();E->Configure(this,EInvaderKind::Farmhand,0,1);E->SetActorTickEnabled(false);E->SetActorLocation(P);E->Health->Initialize(10000);E->Shield=0;Invaders.Add(E);return E;};
    auto* E1=Person({40,0,0});auto* E2=Person({-50,0,0});ApplyCandidateSplash(FVector::ZeroVector,200,100,true,FPigstyCombatContext());SmokeAssert(E1->Health->Current<10000 && E2->Health->Current<10000,TEXT("heavy splash reaches multiple enemies"));
    E1->Health->Initialize(10000);E2->Health->Initialize(10000);auto* Bomb=GetWorld()->SpawnActor<APigstyWarhead>();Bomb->Configure(this,1000,700,.1f);Bomb->Tick(.11f);
    SmokeAssert(FMath::IsNearlyEqual(E1->Health->Current,9000) && FMath::IsNearlyEqual(E2->Health->Current,9000),TEXT("all enemies within the nuclear core take full damage"));const float Lost=E1->Health->Current;Bomb->Tick(1);SmokeAssert(E1->Health->Current==Lost,TEXT("nuclear expansion never damages the same enemy twice"));
    E1->Health->Initialize(10000);E2->Health->Initialize(10000);Effects=GetWorld()->SpawnActor<APigstyEffects>();Effects->LaunchCluster(this,FVector::ZeroVector,300,6,110,EPigstyPriority::First,FPigstyCombatContext(),E1);Effects->UpdateCluster(.36f);
    SmokeAssert(E1->Health->Current==10000 && FMath::IsNearlyEqual(E2->Health->Current,9890),TEXT("cluster excludes primary and hits each secondary at most once"));
    auto* Wide=Build(EDefenseKind::MudSprinkler,3,2,{0,0,0});Invaders.Empty();Invaders.Add(E1);E1->RootRemaining=0;E1->VortexImmuneRemaining=4;Wide->VortexClock=0;Wide->Tick(.1f);
    SmokeAssert(E1->RootRemaining==0,TEXT("post-vortex immunity prevents another wide tower from immediately rooting again"));
    E1->ApplySlow(.25f,4,Heavy);E1->ApplySlow(.7f,4,Wide);SmokeAssert(FMath::IsNearlyEqual(E1->SlowMultiplier,.175f),TEXT("independent slows multiply remaining movement speed"));
    FinishSmoke();return true;
}

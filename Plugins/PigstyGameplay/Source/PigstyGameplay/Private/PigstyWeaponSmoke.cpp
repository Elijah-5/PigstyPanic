#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

bool APigstyGameMode::RunWeaponChecks()
{
    if(SmokeScenario!=TEXT("weapon-rules"))return false;
    if(!Pig || SmokeAge<.3f)return true;if(SmokeStep++)return true;
    const auto& Corn=Balance->Defense(EDefenseKind::CornLauncher);const auto& Mortar=Balance->Defense(EDefenseKind::PumpkinMortar);
    SmokeAssert(Corn.Damage==30 && Corn.Stats(2,0).Damage==32 && Corn.Stats(3,1).Damage==52 && Corn.Stats(3,2).Damage==17,TEXT("corn cannon strengthens all tiers with its largest proportional buff at level one"));
    SmokeAssert(Corn.FireInterval==1 && Corn.Stats(2,0).Interval==.65f && Corn.Stats(3,1).Interval==.65f && Corn.Stats(3,2).Interval==.18f && Corn.Cost==60 && Corn.UpgradeCost==45 && Corn.SpecialtyCost==110,TEXT("corn cannon retains attack intervals and purchase prices"));
    SmokeAssert(Mortar.Damage==37.5f && Mortar.Stats(2,0).Damage==45 && Mortar.Stats(3,1).Damage==80 && Mortar.Stats(3,2).Damage==32.5f,TEXT("mortar damage profiles include the eighty-damage heavy shell"));
    SmokeAssert(Mortar.SplashRadius==260 && Mortar.Stats(2,0).Radius==280 && Mortar.Stats(3,1).Radius==190 && Mortar.Stats(3,2).Radius==420 && Mortar.FireInterval==4.8f && Mortar.Stats(3,1).Interval==6 && Mortar.Stats(3,2).Interval==5.4f,TEXT("mortar blast radii and reloads stay unchanged"));
    StartNextWave();SpawnClock=MAX_flt;
    auto Spawn=[&](EInvaderKind K,FVector P){auto* E=SpawnInvader(K,0);E->SetActorLocation(P);E->SetActorTickEnabled(false);return E;};
    auto* Direct=Spawn(EInvaderKind::Farmhand,{-2000,0,0});
    auto* Shot=GetWorld()->SpawnActor<APigstyProjectile>(Direct->GetActorLocation()+FVector(0,0,100),FRotator::ZeroRotator);Shot->Configure(this,Direct,false,Corn.Damage,0);Shot->Tick(.001f);
    SmokeAssert(Direct->Health->Current==120,TEXT("actual first-level corn projectile delivers thirty HP damage"));
    const float Distances[]={0,199,200,201,399,400,401,600,601};const float Expected[]={37.5f,37.5f,37.5f,18.75f,18.75f,18.75f,9.375f,9.375f,0};TArray<APigstyInvader*> Targets;
    for(float Distance:Distances)Targets.Add(Spawn(EInvaderKind::Farmhand,{Distance,0,0}));ApplySplash(FVector::ZeroVector,600,Mortar.Damage);
    bool Inner=true,Middle=true,Outer=true;for(int I=0;I<Targets.Num();++I){const bool Correct=FMath::IsNearlyEqual(150-Targets[I]->Health->Current,Expected[I],.001f);if(I<3)Inner&=Correct;else if(I<6)Middle&=Correct;else Outer&=Correct;}
    SmokeAssert(Inner,TEXT("inner third including boundary receives full mortar damage"));SmokeAssert(Middle,TEXT("middle third including boundary receives fifty percent damage"));SmokeAssert(Outer,TEXT("outer third receives twenty-five percent and targets beyond radius are excluded"));
    ApplySplash(FVector::ZeroVector,600,Mortar.Damage);SmokeAssert(Targets[0]->Health->Current==75 && Targets.Last()->Health->Current==150,TEXT("two ordinary mortar explosions still leave a full-health farmhand alive"));
    auto* Guard=Spawn(EInvaderKind::Heavy,{2000,0,0});auto* Ally=Spawn(EInvaderKind::Farmhand,{2100,0,0});UpdateProtection();ApplySplash({2000,0,0},600,Mortar.Damage);
    SmokeAssert(Guard->Shield==165 && Guard->Health->Current==520 && Ally->Health->Current==150,TEXT("one blast on two protected allies consumes their single shared shield pool"));
    Guard->Shield=0;ApplySplash({2000,0,0},600,Mortar.Damage);
    SmokeAssert(FMath::IsNearlyEqual(Guard->Health->Current,491.875f) && Ally->Health->Current==112.5f,TEXT("unshielded splash retains guard explosion resistance and fractional HP damage"));
    FString Error;bTestUnlocks=true;State()->Corn=1000;const FVector FieldPosition=PigstyRules::CellToWorld({11,11},Balance->CellSize);
    auto* Field=Grid->TryBuild(EDefenseKind::CornPatch,{11,11},FieldPosition+FVector(220,0,0),Error);
    SmokeAssert(Field && Field->Production()==5 && Field->TryUpgrade(FieldPosition,Error) && Field->Production()==9,TEXT("crop level two rounds the requested increase to nine whole corn"));
    if(Field){Field->UpdateProduction(10);const double Wallet=State()->Corn;auto* Pile=Field->HarvestPile.Get();const bool Amount=Pile && Pile->Value==9;if(Pile)Pile->Collect();
        SmokeAssert(Amount && State()->Corn==Wallet+9,TEXT("actual crop cycle and collection award exactly nine whole corn"));
        const auto& Crop=Field->Spec();SmokeAssert(Crop.Cost==40 && Crop.UpgradeCost==45 && Crop.Stats(3,1).Production==13 && Crop.Stats(3,2).Production==13 && Crop.Stats(3,2).CollectionRange==850 && Crop.Stats(3,1).HealFraction==.10f,TEXT("both crop specialties produce thirteen; gathering expands to eight point five meters and healing restores ten percent"));
        auto Build=[&](EDefenseKind K,FIntPoint Cell){const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);return Grid->TryBuild(K,Cell,P+FVector(220,0,0),Error);};
        auto* Wall=Build(EDefenseKind::HayBarricade,{8,10});auto* Hurt=Build(EDefenseKind::CornLauncher,{12,11});auto* Outside=Build(EDefenseKind::HayBarricade,{8,9});
        const bool Fixtures=Wall && Hurt && Outside && Field->Specialize(1,FieldPosition,Error);SmokeAssert(Fixtures,TEXT("healing harvest upgrades through the normal purchase interface"));
        if(Fixtures){Wall->Health->ApplyDamage(104);Hurt->Health->ApplyDamage(100);Outside->Health->ApplyDamage(234);Field->UpdateHealing(5.9f);
            SmokeAssert(Hurt->Health->Current==120,TEXT("crop healing waits for its six-second interval"));
            UGameplayStatics::SetGamePaused(this,true);Field->UpdateHealing(10);SmokeAssert(Hurt->Health->Current==120,TEXT("crop healing timer freezes while paused"));UGameplayStatics::SetGamePaused(this,false);Field->UpdateHealing(.11f);
            SmokeAssert(FMath::IsNearlyEqual(Hurt->Health->Current,142.f,.001f) && Wall->Health->Current==156 && Outside->Health->Current==26,TEXT("one pulse heals the lowest health ratio in range by ten percent maximum HP"));
            State()->SetPhase(EPigstyPhase::Preparing);Field->UpdateHealing(100);SmokeAssert(Wall->Health->Current==156,TEXT("crop healing cannot farm free repairs during preparation"));State()->SetPhase(EPigstyPhase::WaveActive);Field->UpdateHealing(6);
            SmokeAssert(FMath::IsNearlyEqual(Wall->Health->Current,182.f,.001f) && FMath::IsNearlyEqual(Hurt->Health->Current,142.f,.001f) && Outside->Health->Current==26,TEXT("next pulse selects the newly lowest ratio and excludes distant walls"));
            Wall->Health->Heal(10000);Hurt->Health->Heal(10000);Hurt->Health->ApplyDamage(1);Field->UpdateHealing(6);SmokeAssert(Hurt->Health->Current==220,TEXT("healing crop cannot exceed a tower maximum health"));
        }
        auto* Gathering=Build(EDefenseKind::CornPatch,{10,10});if(Gathering && Gathering->TryUpgrade(Gathering->GetActorLocation(),Error) && Gathering->Specialize(2,Gathering->GetActorLocation(),Error)){
            auto* Loose=GetWorld()->SpawnActor<APigstyCorn>(Gathering->GetActorLocation()+FVector(800,0,0),FRotator::ZeroRotator);Loose->Configure(this,7);Pickups.Add(Loose);const int Before=State()->Corn;Gathering->UpdateProduction(10);Gathering->Tick(.01f);
            SmokeAssert(Gathering->Production()==13 && Loose->IsCollected() && State()->Corn==Before+20,TEXT("gathering specialty produces thirteen and collects drops eight meters away"));
        }else SmokeAssert(false,TEXT("gathering fixture can upgrade"));
    }
    bool WholeDrops=true;for(const auto& Spec:Balance->Invaders)for(int Rank=1;Rank<=3;++Rank){const auto Ranked=PigstyRules::Ranked(Spec,Rank);WholeDrops&=Ranked.CornDrop==FMath::RoundToInt(Ranked.CornDrop);}
    auto* LootEnemy=SpawnInvader(EInvaderKind::Runner,1,2);const int BeforePickups=Pickups.Num();LootEnemy->ReceiveDamage(10000);const int WalletBeforeLoot=State()->Corn;const int Loot=Pickups.Num()>BeforePickups ? Pickups.Last()->Value : 0;if(Loot>0)Pickups.Last()->Collect();
    SmokeAssert(WholeDrops && Loot==6 && State()->Corn==WalletBeforeLoot+6,TEXT("ranked enemy drops round to whole corn and actual pickup pays six for a rank-two runner"));
    FinishSmoke();return true;
}

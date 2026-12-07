#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyEffects.h"
#include "PigstyStatusPresentation.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "Materials/MaterialInterface.h"

bool APigstyGameMode::RunThreatSupportChecks()
{
    const bool Rules=SmokeScenario==TEXT("threat-rules"),Preview=SmokeScenario==TEXT("threat-preview");
    if(!Rules && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    auto Spawn=[&](EInvaderKind K,int T,float P){auto* E=SpawnInvader(K,0,T);E->SetActorTickEnabled(false);E->Progress=P;E->SetActorLocation(Routes[0]->ColumnPosition(P,E->Column));return E;};
    auto Capture=[&](const TCHAR* Name){FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Path);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Path)/(FString(Name)+TEXT(".png")),true,false);};
    if(SmokeStep==0){
        ++SmokeStep;bTestUnlocks=true;State()->Corn=5000;State()->SetPhase(EPigstyPhase::Preparing);FString Error;APigstyDefense* Hive=nullptr;
        float Best=MAX_flt;FIntPoint Cell;
        for(int X=1;X<23;++X)for(int Y=3;Y<18;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);
            if(Grid->ValidatePlacement(EDefenseKind::Beehive,C,P+FVector(100,0,0)).IsEmpty() && P.SizeSquared2D()<Best){Best=P.SizeSquared2D();Cell=C;}}
        if(Best<MAX_flt){const FVector P=PigstyRules::CellToWorld(Cell,Balance->CellSize);Hive=Grid->TryBuild(EDefenseKind::Beehive,Cell,P+FVector(100,0,0),Error);}
        SmokeAssert(Hive && Hive->TryUpgrade(Hive->GetActorLocation(),Error) && Hive->Specialize(2,Hive->GetActorLocation(),Error) && Hive->Evolve(Hive->GetActorLocation(),Error),TEXT("Queen uses paid build, tier-two, specialty and tier-four interfaces"));
        if(!Hive){FinishSmoke();return true;}const double Wallet=State()->Corn;
        SmokeAssert(Hive->EvolutionPrice()==600 && Hive->Evolve(Hive->GetActorLocation(),Error) && State()->Corn==Wallet-600 && Hive->Level==5 && Hive->EvolutionPrice()==0,TEXT("fifth Queen costs 600 once, preserves investment and cannot evolve again"));
        Hive->SetActorTickEnabled(false);StartNextWave();SpawnClock=MAX_flt;State()->RemainingToSpawn=1;
        const auto V=Hive->Stats();
        SmokeAssert(V.Range==1600 && FMath::IsNearlyEqual(V.Interval,1.8f) && FMath::IsNearlyEqual(V.Vulnerability,.4f) && V.HealCut==.75f,TEXT("serialized fifth Queen has 16m targeting, 1.8s interval, 40% vulnerability and 75% healing reduction"));
        const auto& Crow=Balance->Defense(EDefenseKind::Scarecrow);
        SmokeAssert(Crow.Stats(1,0).BlockChance==.6f && Crow.TierTwo.BlockChance==.8f && Crow.BranchA.BlockChance==1 && Crow.BranchB.BlockChance==1 && Crow.TierFour.BlockChance==1 && Crow.TierFourA.BlockChance==1,TEXT("scarecrow block chance is 60/80/100/100 percent"));
        SmokeAssert(Crow.Stats(1,0).GuardInterval==2 && Crow.TierTwo.GuardInterval==1.2f && Crow.BranchA.GuardInterval==.8f && Crow.TierFour.GuardInterval==0,TEXT("scarecrow cooldown remains 2/1.2/0.8/0 seconds"));
        auto* Priest=Spawn(EInvaderKind::Priest,5,FMath::Min(2100.f,Routes[0]->Length()-800));Priest->bBossEngaged=true;Priest->EscortCallClock=999;
        auto* Ally=Spawn(EInvaderKind::Farmhand,4,Priest->Progress+130);Ally->Health->Current=10;
        if(Preview){
            Priest->RecordHealing(120);Priest->GrantHolyBlessings();Ally->ApplySting(V.StingDPS,V.HealCut,4,V.Vulnerability);
            QueueBossEscorts(Priest);CancelPortalCall(Priest); // Stage a single, clearly sourced visual opening below.
            QueueBossEscorts(Priest);
            Pig->SetActorLocation(Routes[0]->Position(Priest->Progress-250)+FVector(-420,0,50));Pig->CameraBoom->TargetArmLength=1500;
            if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedInvader=Ally;
            SmokeInspectProgress=SmokeAge;return true;
        }
        SmokeAssert(Ally->Health->Maximum==900 && Balance->Invader(EInvaderKind::Farmhand).MaxHealth==150 && PigstyRules::Ranked(Balance->Invader(EInvaderKind::Heavy),4).MaxHealth==3120,TEXT("fourth elites have six times base life while bosses retain separate stats"));
        const auto Base=Balance->Invader(EInvaderKind::Saboteur);
        SmokeAssert(Base.Speed==125 && Base.FireRange==550 && Base.FireDamage==26 && Base.BurnDPS==7.5f && PigstyRules::Ranked(Base,4).FireRange==600 && PigstyRules::Ranked(Base,5).FireRange==650,TEXT("fire throwers approach to fair 5.5/6/6.5m ranges and hit harder"));
        Priest->RecordHealing(120);SmokeAssert(Priest->HolyDurability==600 && Priest->HolyLayerMax==5,TEXT("boss priest earns five 120-point seals"));
        Priest->GrantHolyBlessings();
        auto BadgeNumber=[](const PigstyStatusUI::FList& List,PigstyStatusUI::EIcon Kind){const auto* B=List.FindByPredicate([Kind](const PigstyStatusUI::FBadge& V){return V.Icon==Kind;});return B ? B->Number : -999;};
        SmokeAssert(BadgeNumber(PigstyStatusUI::Collect(Priest),PigstyStatusUI::EIcon::Blessing)==12 && BadgeNumber(PigstyStatusUI::Collect(Priest),PigstyStatusUI::EIcon::Seal)==5,TEXT("unified status badges expose blessing and holy-seal stack counts"));
        const float Max=Ally->Health->Maximum;Ally->ReceiveDamage(2000,EPigstyDamage::Direct,true);
        SmokeAssert(Ally->IsAlive() && FMath::IsNearlyEqual(Ally->Health->Current,Max*.45f) && Priest->HolyBlessings==11,TEXT("a blessing resolves immediately and rescues a lethal hit before depletion"));
        SmokeAssert(BadgeNumber(PigstyStatusUI::Collect(Priest),PigstyStatusUI::EIcon::Blessing)==11,TEXT("reactive healing immediately updates the blessing corner count"));
        Ally->ReceiveDamage(1);SmokeAssert(Priest->HolyBlessings==11,TEXT("one target cannot consume multiple blessings inside 0.8 seconds"));
        BattleTime+=1;Ally->BlessingLockUntil=0;Ally->Health->Current=10;Ally->ApplySting(10,.75f,4,.15f);Ally->ApplySting(10,.65f,4,.4f);Ally->ApplySting(10,.75f,4,.4f);
        SmokeAssert(FMath::IsNearlyEqual(Ally->Vulnerability,.4f) && Ally->HealCut==.75f,TEXT("venom weakness and healing reduction use the strongest source without addition"));
        Ally->ReceiveDamage(2000,EPigstyDamage::Direct,true);
        SmokeAssert(Ally->IsAlive() && FMath::IsNearlyEqual(Ally->Health->Current,Max*.45f*.25f,.01f),TEXT("75-percent anti-heal leaves one quarter of reactive blessing healing"));
        Priest->GrantHolyBlessings();SmokeAssert(Priest->HolyBlessings==12,TEXT("ultimate refreshes to twelve charges without stacking"));
        Ally->Venoms.Empty();Ally->RefreshVenom();Priest->WeakRemaining=8;const int Charges=Priest->HolyBlessings;Ally->BlessingLockUntil=0;Ally->ReceiveDamage(1);
        SmokeAssert(Priest->HolyBlessings==Charges,TEXT("a weakened priest cannot trigger blessings"));Priest->WeakRemaining=0;
        Priest->HolyBlessings=0;TArray<int32> Souls;
        for(int I=0;I<3;++I){auto* E=Spawn(EInvaderKind::Farmhand,4,Priest->Progress-80-I*80);Souls.Add(E->SoulID);E->Health->ApplyDamage(100000);}
        Priest->ReviveCharge=Priest->RevivalThreshold();SmokeAssert(BeginRevival(Priest) && Priest->ReviveSouls.Num()==3 && Priest->ReviveWindup==1.4f,TEXT("one marked revival reserves three corpses and casts in 1.4 seconds"));
        CompleteRevival(Priest);int Raised=0;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && Souls.Contains(E->SoulID)){Raised+=E->bRevived && E->bBossSummon && E->Health->Current==E->Health->Maximum*.75f && E->RevivalGrace==3 && E->Spec().CornDrop==0;}
        SmokeAssert(Raised==3,TEXT("all three revived elites return at 75-percent life with three-second cover, no corn and their original souls"));
        auto* Covered=Spawn(EInvaderKind::Farmhand,4,300);Covered->RevivalGrace=3;const float HP=Covered->Health->Current;Covered->ReceiveDamage(100,EPigstyDamage::Direct,true);SmokeAssert(FMath::IsNearlyEqual(HP-Covered->Health->Current,50),TEXT("revival cover halves damage instead of adding life"));
        auto* Mark=Spawn(EInvaderKind::Farmhand,4,500);Mark->ApplySting(1,.4f,6,.15f);Mark->ApplySting(1,.75f,2,.4f);Mark->ApplySting(1,.75f,2,.4f);
        SmokeAssert(Mark->Venoms.Num()==2 && Mark->VulnerabilityRemaining==2 && Mark->StingRemaining==6,TEXT("vulnerability countdown tracks the strongest mark separately from weaker poison duration"));
        SmokeAssert(BadgeNumber(PigstyStatusUI::Collect(Mark),PigstyStatusUI::EIcon::Vulnerable)==40 && BadgeNumber(PigstyStatusUI::Collect(Mark),PigstyStatusUI::EIcon::AntiHeal)==75,TEXT("vulnerability and anti-heal badges show numeric percentages without countdowns"));
        Mark->AdvanceStatuses(2.1f);SmokeAssert(FMath::IsNearlyEqual(Mark->Vulnerability,.15f) && Mark->VulnerabilityRemaining>3.8f,TEXT("expired strong weakness falls back to a remaining weaker source"));
        SmokeAssert(BadgeNumber(PigstyStatusUI::Collect(Mark),PigstyStatusUI::EIcon::Vulnerable)==15,TEXT("badge falls back to the weaker remaining vulnerability when the strongest expires"));
        Hive->ApplyRage(6,.8f);Hive->ApplyRage(6,1.2f);Hive->ApplyRage(6,1.2f);SmokeAssert(Hive->RateFactor()==2.2f && Hive->DamageFactor()==1.35f && Hive->RageRemaining==6,TEXT("Emperor rage uses +120-percent attack rate and +35-percent damage without stacking"));
        Hive->RageRemaining=0;Hive->Tick(2.9f);const bool Wait=Hive->RoyalChargeRemaining==0;Hive->Tick(.11f);
        SmokeAssert(Wait && Hive->RoyalChargeRemaining==10,TEXT("fifth-tier king enchants the queen and buffs one attacker every three game seconds"));
        // Real actor flight: fifth-tier finisher is an extra hit, not another refreshed poison instance.
        Mark->Venoms.Empty();Mark->RefreshVenom();Mark->Health->Initialize(10000);Mark->SetActorLocation(Hive->GetActorLocation()+FVector(1500,0,0));
        auto* Edge=Spawn(EInvaderKind::Farmhand,4,500);Edge->Health->Initialize(10000);Edge->SetActorLocation(Mark->GetActorLocation()+FVector(180,0,0));
        auto* Outside=Spawn(EInvaderKind::Farmhand,4,500);Outside->Health->Initialize(10000);Outside->SetActorLocation(Mark->GetActorLocation()+FVector(185,0,0));
        auto* Bee=GetWorld()->SpawnActor<APigstyBee>();Bee->ConfigureChain(this,Hive,{Mark},V.StingDPS,V.HealCut,V.Vulnerability,4,true);Bee->SetActorTickEnabled(false);
        Bee->Tick(.30f);const float BeforeFinish=Mark->Health->Current;Bee->Tick(.45f);const float Hit=BeforeFinish-Mark->Health->Current;
        const float First=(V.StingDPS*2+PigstyRules::RoyalImpactDamage(V.StingDPS,0))*1.4f;
        SmokeAssert(FMath::IsNearlyEqual(Hit,First,.05f) || FMath::IsNearlyEqual(Hit,First*6,.1f),TEXT("an actual enchanted fifth Queen adds a vertical hit equal to first contact, or its sixfold critical"));
        SmokeAssert(FMath::IsNearlyEqual(10000-Edge->Health->Current,Hit/1.4f*.5f,.1f) && Outside->Health->Current==10000 && Edge->Venoms.IsEmpty(),TEXT("vertical finisher hits a 1.8m area with half damage at its edge, no extra poison, and no hit beyond the radius"));
        SmokeAssert(Mark->Venoms.Num()==1 && Mark->StingRemaining==4,TEXT("finisher critical does not duplicate venom or extend its duration"));Bee->Tick(1);SmokeAssert(Bee->IsActorBeingDestroyed(),TEXT("fifth Queen completes the finisher and returns home"));
        // Free previous revival slots, then test all four shared portal owners.
        for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->bBossSummon)E->Health->ApplyDamage(100000);
        for(EInvaderKind K:{EInvaderKind::Farmhand,EInvaderKind::Heavy,EInvaderKind::Priest,EInvaderKind::Saboteur}){
            auto* B=Spawn(K,5,1200);B->bBossEngaged=true;const int Before=Invaders.Num();QueueBossEscorts(B);
            SmokeAssert(!AbyssPortals.IsEmpty() && EscortQueue.Num()>=3 && AbyssPortals.Last()->Progress<=B->Progress-500 && B->EscortCallWindup==2.5f,TEXT("shared abyss portal is sourced behind its boss and telegraphs before spawning"));
            UpdateBossReinforcements(.1f);SmokeAssert(Invaders.Num()==Before,TEXT("portal warning cannot spawn a unit immediately"));BattleTime+=2.51f;UpdateBossReinforcements(2.51f);
            APigstyInvader* Born=nullptr;for(APigstyInvader* E:Invaders)if(E && E->bBossSummon && E->EscortBoss.Get()==B && E->IsAlive())Born=E;
            SmokeAssert(Born && Born->Tier==4 && Born->PortalGrace==2 && Born->Spec().CornDrop==0,TEXT("visible portal births a stronger elite with brief cover and no farmable corn"));
            CancelPortalCall(B);SmokeAssert(EscortQueue.IsEmpty() && Born && Born->IsAlive(),TEXT("interrupt closes pending portal tickets without killing already spawned allies"));if(Born)Born->Health->ApplyDamage(100000);B->Health->ApplyDamage(100000);
        }
        Mark->AdvanceStatuses(8);SmokeAssert(BadgeNumber(PigstyStatusUI::Collect(Mark),PigstyStatusUI::EIcon::Vulnerable)==-999 && BadgeNumber(PigstyStatusUI::Collect(Mark),PigstyStatusUI::EIcon::AntiHeal)==-999,TEXT("expired venom statuses remove their badges automatically"));
        FinishSmoke();return true;
    }
    // Short staged readability preview. Diagnostic setup, not a balance/playthrough claim.
    if(Preview){auto* Priest=Invaders.IsEmpty() ? nullptr : Invaders[0].Get();auto* Hive=Defenses.IsEmpty() ? nullptr : Defenses[0].Get();
        if(SmokeStep==1 && SmokeAge>SmokeInspectProgress+1){Capture(TEXT("Threat_Portal_Blessing"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
        else if(SmokeStep==2 && SmokeAge>SmokeInspectProgress+.4f){
            if(Priest){Priest->GrantHolyBlessings();auto* Ally=Invaders.Num()>1 ? Invaders[1].Get() : nullptr;if(Ally){Ally->ReceiveDamage(10000,EPigstyDamage::Direct,true);}}
            SmokeInspectProgress=SmokeAge;++SmokeStep;
        }else if(SmokeStep==3 && SmokeAge>SmokeInspectProgress+.12f){Capture(TEXT("Threat_Blessing_Rescue"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
        else if(SmokeStep==4 && SmokeAge>SmokeInspectProgress+.5f){
            TArray<APigstyInvader*> Targets;for(int I=0;I<4;++I){auto* E=Spawn(EInvaderKind::Farmhand,4,1400+I*90);E->Health->Initialize(10000);E->SetActorLocation(Priest->GetActorLocation()+FVector(150+(I%2)*150,-120+(I/2)*220,0));Targets.Add(E);}
            auto* Bee=GetWorld()->SpawnActor<APigstyBee>();Bee->ConfigureChain(this,Hive,Targets,Hive->Stats().StingDPS,.75f,.4f,4,true);Bee->SetActorTickEnabled(false);Bee->SetLifeSpan(0);Hive->ActiveQueen=Bee;
            Bee->Tick(1.48f);if(auto* PC=Cast<APigstyController>(Pig->GetController()))PC->SelectedInvader=Targets[0];SmokeInspectProgress=SmokeAge;++SmokeStep;
        }else if(SmokeStep==5 && SmokeAge>SmokeInspectProgress+.08f){Capture(TEXT("Queen5_VerticalSting_Vulnerability"));SmokeInspectProgress=SmokeAge;++SmokeStep;}
        else if(SmokeStep==6 && SmokeAge>SmokeInspectProgress+.3f){SmokeAssert(Effects && Effects->ActiveCount()<=64,TEXT("portal, blessing and Emperor effects share the bounded 64-slot pool"));SmokeAssert(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_AbyssPortal.M_AbyssPortal")) && LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_DivineBlessing.M_DivineBlessing")),TEXT("new generated portal and blessing materials load in the native renderer"));FinishSmoke();}
    }return true;
}

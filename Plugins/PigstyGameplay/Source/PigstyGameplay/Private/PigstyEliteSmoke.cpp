#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Paths.h"

bool APigstyGameMode::RunEliteChecks()
{
    const bool Rules=SmokeScenario==TEXT("elite-rules"),BalanceCheck=SmokeScenario==TEXT("elite-balance") || SmokeScenario==TEXT("priest-cycle") || SmokeScenario==TEXT("priest-balance") || SmokeScenario==TEXT("priest-visuals"),Preview=SmokeScenario==TEXT("elite-preview");
    if(!Rules && !BalanceCheck && !Preview)return false;if(!Pig || SmokeAge<.3f)return true;
    if(BalanceCheck)return RunBossBenchmark();
    const float Ref=FMath::Max(400.f,Routes[0]->Length()-2000);
    auto Spawn=[&](EInvaderKind K,int T,int Lane,float P){auto* E=SpawnInvader(K,Lane,T);E->Progress=P;E->SetActorLocation(Routes[Lane]->ColumnPosition(P,E->Column));return E;};
    if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->Corn=3600;State()->SetPhase(EPigstyPhase::WaveActive);SpawnClock=MAX_flt;State()->RemainingToSpawn=1;Sty->Health->Initialize(1000000);
        if(Rules){
            FString Error;SmokeAssert(Balance->Validate(Error),TEXT("serialized fifteen-level balance is valid: ")+Error);
            SmokeAssert(Balance->Levels.Num()==15 && Balance->Levels[14].Waves.Last().Spawns.Num()==16,TEXT("fifteen stages include a four-boss relay plus twelve paid-dropping elite escorts"));
            SmokeAssert(PigstyRules::ResistanceMultiplier(1)==.2f && PigstyRules::ResistanceMultiplier(-.1f)==1.05f,TEXT("high and negative resistance use the agreed curve"));
            auto* P=Spawn(EInvaderKind::Priest,3,0,400);SmokeAssert(P->HolyDurability==0,TEXT("elite priest enters without a seal"));P->RecordHealing(119);SmokeAssert(P->HolyDurability==0,TEXT("actual healing threshold cannot trigger early"));P->RecordHealing(1);SmokeAssert(P->HolyDurability==45 && P->HolyLayers()==1 && P->HealingInterval()==1.8f,TEXT("rank three earns one forty-five-point seal and faster healing"));
            P->ReceiveDamage(1);P->ApplyBeeHit(1,0,3,0,2);SmokeAssert(P->HolyDurability==41,TEXT("direct hit strips one and one compound venom impact strips exactly three"));P->AdvanceStatuses(1);SmokeAssert(P->HolyDurability==38,TEXT("one real poison second strips three regardless of frame subdivisions"));
            while(P->HolyDurability>0)P->MechanicHit(EPigstyDamage::Direct);P->RecordHealing(10000);SmokeAssert(P->HolyDurability==0 && P->bHolyTriggered,TEXT("ordinary elite cannot recharge its one-use seal"));
            auto* Q=Spawn(EInvaderKind::Priest,4,0,650);Q->RecordHealing(240);SmokeAssert(Q->HolyDurability==180 && Q->HolyLayerMax==3,TEXT("rank four earns three sixty-point layers"));for(int I=0;I<60;++I)Q->MechanicHit(EPigstyDamage::Direct);SmokeAssert(Q->HolyLayers()==2 && FMath::IsNearlyEqual(Q->MechanicResistance(),2.f/3),TEXT("resistance falls only when a complete layer shatters"));
            auto* B=Spawn(EInvaderKind::Priest,5,1,1600);B->RecordHealing(B->HealingThreshold()-1);SmokeAssert(B->HolyDurability==0,TEXT("boss still needs actual healing to earn its earlier seal"));B->RecordHealing(1);B->RecordHealing(600);SmokeAssert(B->Health->Maximum==PigstyRules::PriestBossHealth && B->HolyDurability==600 && B->ReviveCharge==B->RevivalThreshold() && B->HealingCharge==0,TEXT("boss gains seals at the lower threshold; sealed healing caps at the separate revival threshold"));
            auto* FallenUnit=Spawn(EInvaderKind::Priest,3,1,1800);FallenUnit->bHolyTriggered=true;const int Soul=FallenUnit->SoulID;FallenUnit->Health->ApplyDamage(100000);
            SmokeAssert(BeginRevival(B) && B->ReviveWindup==PigstyRules::PriestReviveCast,TEXT("eligible elite corpse starts a marked batch revival"));CompleteRevival(B);
            APigstyInvader* Revived=nullptr;for(APigstyInvader* E:Invaders)if(E && E->SoulID==Soul)Revived=E;
            SmokeAssert(Revived && Revived->bRevived && Revived->bHolyTriggered && Revived->HolyDurability==0 && Revived->Health->Current==Revived->Health->Maximum*.75f && Revived->Spec().CornDrop==0,TEXT("revival preserves soul/rank/one-use state, grants three-quarter life and no loot"));
            const int Loot=Pickups.Num();if(Revived)Revived->Health->ApplyDamage(100000);SmokeAssert(Pickups.Num()==Loot && !Fallen.ContainsByPredicate([&](const FPigstyFallen& F){return F.Soul==Soul;}),TEXT("a revived soul cannot yield another corpse or corn drop"));
            while(B->HolyDurability>0)B->MechanicHit(EPigstyDamage::Sting);B->RecordHealing(10000);SmokeAssert(B->WeakRemaining==8 && B->HoldsPosition() && B->MechanicResistance()==-.1f && B->HealingCharge==0,TEXT("all seals broken gives eight seconds helplessness and minus-ten resistance with no recharge"));B->UpdateElite(8);B->RecordHealing(1600);SmokeAssert(B->HolyDurability==600,TEXT("boss may earn seals again only after weakness recovers"));
            const float Charge=B->HealingCharge;const int Seal=B->HolyDurability;UGameplayStatics::SetGamePaused(this,true);B->UpdateElite(50);SmokeAssert(B->HolyDurability==Seal && B->HealingCharge==Charge,TEXT("pause freezes elite timers"));UGameplayStatics::SetGamePaused(this,false);
            auto* Guard=Spawn(EInvaderKind::Heavy,3,0,2200);auto* Friend=Spawn(EInvaderKind::Farmhand,1,0,2250);UpdateProtection();const float Pool=Guard->Shield;Friend->ReceiveDamage(100);SmokeAssert(Guard->Shield==Pool-100 && Friend->Health->Current==Friend->Health->Maximum,TEXT("escort damage consumes one finite shared pool rather than team life"));Guard->BreakMechanic();SmokeAssert(Guard->Shield==0 && Guard->ShieldCooldown==12,TEXT("guard keeps the full twelve-second coverage gap"));
            auto* Fire=Spawn(EInvaderKind::Saboteur,5,0,3000);Fire->ApplyMudExposure(239);SmokeAssert(Fire->FireExtinguished==0,TEXT("boss furnace needs full douse accumulation"));Fire->BossWindup=2;Fire->ApplyMudExposure(1);SmokeAssert(Fire->FireExtinguished==10 && Fire->BossWindup==0 && Fire->MechanicResistance()==-.2f,TEXT("mud douses and interrupts the boss with an exposed window"));
            auto* Caller=Spawn(EInvaderKind::Farmhand,4,1,700);auto* Fast=Spawn(EInvaderKind::Runner,1,1,750);Caller->EmitRally();const float Speed=Fast->RallyMove;Caller->EmitRally();SmokeAssert(Fast->RallyRemaining==5 && Fast->RallyMove==Speed && Speed==.35f && B->RallyRemaining==0,TEXT("rallies grant movement/contact haste without stacking or accelerating bosses"));
            auto* HealP=Spawn(EInvaderKind::Priest,3,2,400);auto* Hurt=Spawn(EInvaderKind::Farmhand,1,2,480);Hurt->Health->ApplyDamage(80);Hurt->HealCut=1;HealAllies(HealP);SmokeAssert(HealP->HealingCharge==0,TEXT("anti-heal produces zero actual healing and zero seal charge"));Hurt->HealCut=0;Hurt->LastHealed=-100;const float Missing=Hurt->Health->Maximum-Hurt->Health->Current;HealAllies(HealP);SmokeAssert(HealP->HealingCharge>0 && HealP->HealingCharge<=Missing,TEXT("production healing callback charges only restored life"));
            if(auto* GI=Cast<UPigstyGameInstance>(GetGameInstance())){auto* Original=ProgressSave.Get();auto* Old=NewObject<UPigstyCampaignSave>();Old->Version=2;Old->HighestUnlocked=10;Old->Completed.Add(10);Old->BestHealth.Init(0,10);Old->BestHealth[9]=123;GI->SessionProgress=Old;bSmoke=false;LoadProgress();bSmoke=true;SmokeAssert(ProgressSave->Version==3 && ProgressSave->HighestUnlocked==11 && ProgressSave->BestHealth.Num()==15 && ProgressSave->BestHealth[9]==123,TEXT("version-two progress migrates to fifteen stages and unlocks eleven without losing results"));GI->SessionProgress=Original;ProgressSave=Original;}
            FString BuildError;const FIntPoint CropCell(3,16),MudCell(4,16);const FVector CropPos=PigstyRules::CellToWorld(CropCell,Balance->CellSize);auto* Crop=Grid->TryBuild(EDefenseKind::CornPatch,CropCell,CropPos+FVector(100,0,0),BuildError);auto* Mud=Grid->TryBuild(EDefenseKind::MudSprinkler,MudCell,PigstyRules::CellToWorld(MudCell,Balance->CellSize)+FVector(100,0,0),BuildError);
            if(Crop && Mud){Fire->SetActorLocation(CropPos+FVector(0,600,0));LayOil(Fire);APigstyOil* O=OilPatches.IsEmpty() ? nullptr : OilPatches[0].Get();if(O){O->Ignite();O->Tick(.1f);const float HP=Crop->Health->Current;Crop->UpdateBurn(.1f);SmokeAssert(Crop->Health->Current<HP,TEXT("ignited oil inflicts real building burn damage"));Mud->bMudPrefersOil=true;Mud->UpdateMudJet(.1f);Mud->UpdateMudJet(2.1f);SmokeAssert(O->IsActorBeingDestroyed(),TEXT("mud wash priority removes a live oil hazard"));}else SmokeAssert(false,TEXT("oil fixture creates a legal patch"));}else SmokeAssert(false,TEXT("oil and mud fixture builds on legal ground"));
            FinishSmoke();return true;
        }
        State()->SetPhase(EPigstyPhase::Preparing);FString Error;
        const FVector Center=Routes[0]->Position(Ref);const FIntPoint WallCell=PigstyRules::WorldToCell(Center,Balance->CellSize);
        if(auto* Wall=Grid->TryBuild(EDefenseKind::HayBarricade,WallCell,Center+FVector(200,0,0),Error))Wall->Health->Initialize(1000000);
        struct FSpot {FIntPoint Cell;float Distance;};TArray<FSpot> Spots;
        for(int X=1;X<23;++X)for(int Y=2;Y<18;++Y){FIntPoint C(X,Y);const FVector P=PigstyRules::CellToWorld(C,Balance->CellSize);const float D=FVector::DistSquared2D(P,Center);if(D<600*600 && D>160*160)Spots.Add({C,D});}Spots.Sort([](const FSpot& A,const FSpot& B){return A.Distance<B.Distance;});
        int Made=0;for(const auto& S:Spots){const EDefenseKind K=Made<(SmokeStrategy==1 ? 4 : 6) ? EDefenseKind::CornLauncher : Made<9 ? EDefenseKind::PumpkinMortar : Made==9 ? EDefenseKind::MudSprinkler : EDefenseKind::Beehive;
            const FVector Pos=PigstyRules::CellToWorld(S.Cell,Balance->CellSize);if(auto* D=Grid->TryBuild(K,S.Cell,Pos+FVector(100,0,0),Error)){D->TryUpgrade(Pos,Error);D->Specialize(K==EDefenseKind::Beehive ? Made==11 ? 1 : 2 : K==EDefenseKind::CornLauncher ? 2 : 1,Pos,Error);D->Priority=EPigstyPriority::Boss;if(++Made>=12)break;}}
        SmokeAssert(Made>=10 && State()->Corn>=0,TEXT("real grid and paid upgrades build the bounded firing-line fixture"));UE_LOG(LogTemp,Display,TEXT("ELITE_LOADOUT invested=%d towers=%d"),3600-State()->Corn,Made);
        for(APigstyDefense* D:Defenses)if(D && D->Level==3 && D->Kind==EDefenseKind::Beehive && D->Branch==1){if(D->Evolve(D->GetActorLocation(),Error))break;}
        if(SmokeStrategy==0)for(APigstyDefense* D:Defenses)if(D && D->Level==3 && D->Kind==EDefenseKind::PumpkinMortar){if(D->Evolve(D->GetActorLocation(),Error))break;}
        State()->SetPhase(EPigstyPhase::WaveActive);State()->Wave=1;SmokeDeaths=0;SmokeInspectProgress=SmokeAge;
        auto* B=Spawn(Preview ? EInvaderKind::Priest : EInvaderKind::Farmhand,5,0,Ref-500);B->bBossEngaged=true;if(Preview)B->RecordHealing(1600);
        if(Preview){Spawn(EInvaderKind::Heavy,4,0,Ref-300);Spawn(EInvaderKind::Priest,4,0,Ref-650);Spawn(EInvaderKind::Saboteur,4,0,Ref-700);Pig->SetActorLocation(Center+FVector(250,400,60));Pig->CameraBoom->TargetArmLength=1500;auto* PC=Cast<APigstyController>(Pig->GetController());if(PC)PC->SelectedInvader=B;}
        return true;
    }
    if(Preview){if(SmokeStep==1 && SmokeAge>6){FString Shot;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Shot);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(Shot)/TEXT("EliteBosses.png"),true,false);++SmokeStep;}if(SmokeAge>6.5f)FinishSmoke();return true;}
    APigstyInvader* Boss=nullptr;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && E->IsBoss())Boss=E;
    if(!Boss){const float Seconds=SmokeAge-SmokeInspectProgress;SmokeAssert(Seconds<240,FString::Printf(TEXT("boss %d defeated in %.1f real game seconds by paid tower fixture"),SmokeDeaths,Seconds));SmokeBoneMotion.Add(Seconds);
        for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->IsAlive())E->Health->ApplyDamage(1000000);
        if(++SmokeDeaths>=4){FinishSmoke();return true;}for(APigstyDefense* D:Defenses)if(D && D->Health->IsAlive()){D->Health->Current=D->Health->Maximum;D->BurnRemaining=D->BurnDPS=0;}
        const EInvaderKind Kinds[]={EInvaderKind::Farmhand,EInvaderKind::Heavy,EInvaderKind::Priest,EInvaderKind::Saboteur};auto* Next=Spawn(Kinds[SmokeDeaths],5,0,Ref-500);Next->bBossEngaged=true;if(Next->Kind==EInvaderKind::Priest)Next->RecordHealing(1600);SmokeInspectProgress=SmokeAge;
    }else if(SmokeAge-SmokeInspectProgress>240){SmokeAssert(false,FString::Printf(TEXT("boss %d timed out, HP %.0f/%.0f"),SmokeDeaths,Boss->Health->Current,Boss->Health->Maximum));FinishSmoke();}
    return true;
}

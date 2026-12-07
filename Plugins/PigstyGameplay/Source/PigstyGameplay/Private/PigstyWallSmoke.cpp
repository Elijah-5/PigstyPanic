#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "PigstyStatusPresentation.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/SpringArmComponent.h"
#include "Misc/Paths.h"
#include "Kismet/GameplayStatics.h"

bool APigstyGameMode::RunWallBalanceChecks()
{
    const bool Preview=SmokeScenario==TEXT("wall-preview");
    if(!Preview && SmokeScenario!=TEXT("wall-rules"))return false;
    if(!Pig || SmokeAge<.3f)return true;
    auto Clear=[&](){for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E)E->Destroy();Invaders.Empty();Fallen.Empty();State()->LivingInvaders=0;};
    auto NewWall=[&](){const FVector P=Routes[0]->Position(Routes[0]->Length()-2000);const auto C=PigstyRules::WorldToCell(P,Balance->CellSize);FString Error;auto* D=Grid->TryBuild(EDefenseKind::HayBarricade,C,P+FVector(220,0,0),Error);if(D)D->SetActorTickEnabled(false);return D;};
    auto Place=[&](APigstyDefense* W,EInvaderKind K,int T,float Back,int Column){auto* E=SpawnInvader(K,W->Lane,T);E->Column=Column;E->Progress=W->RouteDistance-Back;E->SetActorLocation(Routes[E->Lane]->ColumnPosition(E->Progress,Column));E->AttackClock=100;E->EscortCallClock=10000;return E;};
    auto Step=[&](float Dt,bool Attack){AdvanceQueues(Dt);if(Attack)for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->IsAlive())E->Tick(Dt);};
    if(Preview){
        if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;State()->Corn=10000;State()->SetPhase(EPigstyPhase::WaveActive);SpawnClock=MAX_flt;SpawnIndex=SpawnSchedule.Num();State()->RemainingToSpawn=0;Clear();auto* W=NewWall();if(!W){SmokeAssert(false,TEXT("preview wall builds"));FinishSmoke();return true;}W->Level=5;W->Branch=1;W->Health->Initialize(W->Stats().Health);W->RefreshStyle();for(int I=0;I<18;++I)Place(W,I%4==0 ? EInvaderKind::Heavy : EInvaderKind::Runner,3,155+(I/3)*60,I%3);Place(W,EInvaderKind::Heavy,5,175,1);Pig->SetActorLocation(W->GetActorLocation()+FVector(-250,220,50));Pig->CameraBoom->TargetArmLength=1250;CastChecked<APigstyController>(Pig->GetController())->SelectedDefense=W;SmokeInspectProgress=SmokeAge;}
        auto* W=Defenses.IsEmpty() ? nullptr : Defenses[0].Get();if(!W){SmokeAssert(false,TEXT("preview wall survives"));FinishSmoke();return true;}
        if(SmokeStep==1 && SmokeAge-SmokeInspectProgress>1){FString P;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),P);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(P)/TEXT("Wall5_Rampart.png"),true,false);++SmokeStep;SmokeInspectProgress=SmokeAge;}
        else if(SmokeStep==2 && SmokeAge-SmokeInspectProgress>1){W->Branch=2;W->Health->Initialize(W->Stats().Health);W->RefreshStyle();for(APigstyInvader* E:Invaders)E->ApplyBriarVulnerability(.2f,20);++SmokeStep;SmokeInspectProgress=SmokeAge;}
        else if(SmokeStep==3 && SmokeAge-SmokeInspectProgress>1){FString P;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),P);FScreenshotRequest::RequestScreenshot(FPaths::GetPath(P)/TEXT("Wall5_Briar.png"),true,false);++SmokeStep;SmokeInspectProgress=SmokeAge;}
        else if(SmokeStep==4 && SmokeAge-SmokeInspectProgress>1){SmokeAssert(W->Stats().Health==3360,TEXT("native fifth-tier thorn wall and compact vulnerability badges render"));FinishSmoke();}return true;
    }
    if(SmokeStep++)return true;bTestUnlocks=true;SpawnClock=MAX_flt;State()->Corn=100000;State()->SetPhase(EPigstyPhase::WaveActive);Clear();Sty->Health->Initialize(10000000);
    const auto& S=Balance->Defense(EDefenseKind::HayBarricade);FString Error;
    SmokeAssert(Balance->Validate(Error) && S.Stats(1,0).Health==300 && S.Stats(2,0).Health==660,TEXT("serialized balance has the new early wall health"));
    SmokeAssert(S.Stats(3,1).Health==1440 && S.Stats(3,2).Health==960 && S.Stats(4,1).Health==2880 && S.Stats(4,2).Health==1920 && S.Stats(5,1).Health==5040 && S.Stats(5,2).Health==3360,TEXT("both branches reach tier five and thorn durability stays fixed while fortified health gains twenty percent"));
    SmokeAssert(S.EvolutionPrice(1)==160 && S.EvolutionPrice(2)==160 && S.AscensionPrice(1)==320 && S.AscensionPrice(2)==320,TEXT("stage prices are branch-specific and match the plan"));
    bool Rewards=true;for(int N:{6,10})Rewards&=Balance->UnlocksAfterLevel(N).ContainsByPredicate([&](const FPigstyUnlock& U){return U.Kind==EDefenseKind::HayBarricade && U.Tier==(N==6 ? 4 : 5);});SmokeAssert(Rewards,TEXT("level six and ten explicitly announce the new wall upgrades"));
    bool Timing=true;int Pauses=0;
    for(int L=0;L<10;++L)for(int W=0;W<Balance->Levels[L].Waves.Num();++W){
        const auto& Wave=Balance->Levels[L].Waves[W];const int Limit=L<6 ? 6 : W<(Balance->Levels[L].Waves.Num()+1)/2 ? 8 : MAX_int32;const float Pause=L<6 ? 2 : 1.5f;
        if(Wave.Spawns.ContainsByPredicate([](const FPigstySpawn& E){return E.Tier==5;}))continue;
        for(int G=0;G<Wave.Formations.Num();++G){TArray<const FPigstySpawn*> Group;for(const auto& E:Wave.Spawns)if(E.Squad==G)Group.Add(&E);Group.StableSort([](const FPigstySpawn& A,const FPigstySpawn& B){return A.AtTime<B.AtTime;});
            if(Group.Num()>Limit){++Pauses;Timing&=FMath::IsNearlyEqual(Group[Limit]->AtTime-Group[Limit-1]->AtTime,Group[0]->Delay+Pause,.005f);}}
    }
    SmokeAssert(Timing && Pauses>0,TEXT("serialized early/mid large formations include the new six/eight-person breathing gaps"));
    auto* Wall=NewWall();SmokeAssert(Wall!=nullptr,TEXT("wall fixture uses a legal road grid cell"));if(!Wall){FinishSmoke();return true;}
    for(int Count:{6,18,36}){
        Clear();Wall->Level=1;Wall->Health->Initialize(1000000);
        for(int I=0;I<Count;++I)Place(Wall,EInvaderKind::Farmhand,1,150+(I/3)*45,I%3);
        for(int F=0;F<120;++F)Step(1.f/60,false);
        int Hits=0;for(APigstyInvader* E:Invaders)Hits+=E->CanStrike(Wall);
        SmokeAssert(Hits==6 && Wall->ActiveMeleeCount==6,FString::Printf(TEXT("%d crowded humans: exactly six active melee attackers"),Count));
    }
    auto* Boss=Place(Wall,EInvaderKind::Heavy,5,155,1);auto* Ranged=Place(Wall,EInvaderKind::Slinger,3,360,1);AdvanceQueues(.016f);
    SmokeAssert(Boss->CanStrike(Wall) && Ranged->CanStrike(Wall) && Wall->ActiveMeleeCount==6,TEXT("boss and ranged attacks remain available in addition to all six melee slots"));
    TSet<int> Before;for(APigstyInvader* E:Invaders)if(E->bMeleeAuthorized)Before.Add(E->SpawnOrder);AdvanceQueues(.016f);TSet<int> After;for(APigstyInvader* E:Invaders)if(E->bMeleeAuthorized)After.Add(E->SpawnOrder);SmokeAssert(Before.Num()==After.Num() && Before.Includes(After),TEXT("contact reservations do not rotate between frames"));
    APigstyInvader* Victim=nullptr;for(APigstyInvader* E:Invaders)if(E->bMeleeAuthorized){Victim=E;break;}Victim->Health->ApplyDamage(1000000);for(int F=0;F<60;++F)Step(1.f/60,false);SmokeAssert(Wall->ActiveMeleeCount==6,TEXT("a killed frontliner is replaced without an indefinite crowd wait"));
    auto* Guard=Place(Wall,EInvaderKind::Heavy,4,155,2);Guard->GuardWindup=.01f;Guard->AttackClock=100;AdvanceQueues(.016f);const float Prior=Wall->Health->Current;Guard->Tick(.02f);SmokeAssert(!Guard->CanStrike(Wall) && Wall->Health->Current==Prior,TEXT("an unreserved elite shield bash cannot bypass the six-person limit"));
    Wall->Level=4;Wall->Branch=1;Wall->Health->Initialize(Wall->Stats().Health);Wall->RepelCooldown=0;APigstyInvader* Attacker=nullptr;for(APigstyInvader* E:Invaders)if(E->CanStrike(Wall) && !E->IsBoss() && !E->IsRanged()){Attacker=E;break;}
    Wall->ReceiveMeleeHit(Attacker,10);int Pushed=0;for(APigstyInvader* E:Invaders)Pushed+=E->KnockbackRemaining>0;
    SmokeAssert(Pushed==6 && Boss->KnockbackRemaining==0 && Ranged->KnockbackRemaining==0 && Wall->RepelCooldown==8,TEXT("rampart pushes at most six melee enemies; boss and ranged remain immune"));
    const float Start=Attacker->Progress;AdvanceQueues(.3f);SmokeAssert(FMath::IsNearlyEqual(Start-Attacker->Progress,100,1) && Attacker->KnockbackRemaining<=.0001f,TEXT("ordinary knockback travels one meter backward along the road"));
    Guard->ApplyWallKnockback(160);const float EliteStart=Guard->Progress;AdvanceQueues(.3f);SmokeAssert(FMath::IsNearlyEqual(EliteStart-Guard->Progress,80,1),TEXT("rank-four elite receives half knockback distance"));
    Clear();auto* Unit=Place(Wall,EInvaderKind::Farmhand,1,155,1);Unit->Health->Initialize(10000);Unit->ApplySting(1,0,20,.4f);Unit->ApplyBriarVulnerability(.2f,4);Unit->ApplyBriarVulnerability(.1f,6);Unit->ApplyBriarVulnerability(.2f,4);
    const float HP=Unit->Health->Current;Unit->ReceiveDamage(100);SmokeAssert(FMath::IsNearlyEqual(HP-Unit->Health->Current,160,.01f),TEXT("forty percent venom plus twenty percent briar adds to sixty percent vulnerability"));
    auto Badges=PigstyStatusUI::Collect(Unit);int Vuln=0;for(const auto& B:Badges)if(B.Icon==PigstyStatusUI::EIcon::Vulnerable){++Vuln;SmokeAssert(B.Number==60,TEXT("one vulnerability badge displays the combined sixty percent"));}SmokeAssert(Vuln==1,TEXT("different vulnerability sources do not duplicate HUD badges"));
    Unit->AdvanceStatuses(4.1f);SmokeAssert(FMath::IsNearlyEqual(Unit->DamageTakenBonus(),.5f),TEXT("expired stronger thorns fall back to the weaker living effect instead of extending the strongest value"));Unit->AdvanceStatuses(2);SmokeAssert(FMath::IsNearlyEqual(Unit->DamageTakenBonus(),.4f),TEXT("briar expires independently of venom"));
    Unit->ApplyWallFatigue(1);Unit->ApplyWallFatigue(1);SmokeAssert(Unit->FatigueStacks.Num()==1 && FMath::IsNearlyEqual(Unit->FatigueRate(),.9f),TEXT("fourth-tier fatigue caps at one stack, reducing basic attack speed ten percent"));
    Unit->AdvanceStatuses(1);Unit->ApplyWallFatigue(3);Unit->ApplyWallFatigue(3);SmokeAssert(Unit->FatigueStacks.Num()==3 && FMath::IsNearlyEqual(Unit->FatigueRate(),.7f),TEXT("fifth-tier fatigue builds up to three stacks independently of thorn vulnerability"));
    Unit->AdvanceStatuses(7.01f);SmokeAssert(Unit->FatigueStacks.Num()==2,TEXT("each fatigue stack lasts eight seconds independently"));Unit->AdvanceStatuses(1.01f);SmokeAssert(Unit->FatigueStacks.IsEmpty(),TEXT("all fatigue stacks expire normally"));
    for(int I=0;I<3;++I)Unit->ApplyWallFatigue(3);Unit->AdvanceStatuses(7.5f);Unit->ApplyWallFatigue(1);Unit->AdvanceStatuses(.6f);SmokeAssert(Unit->FatigueStacks.IsEmpty(),TEXT("a fourth-tier wall cannot keep three fifth-tier fatigue stacks alive"));
    Wall->Level=4;Wall->Branch=2;Wall->Health->Initialize(Wall->Stats().Health);AdvanceQueues(.016f);const float ReturnBefore=Unit->Health->Current;const float Amp=1+Unit->DamageTakenBonus();Wall->ReceiveMeleeHit(Unit,10);
    SmokeAssert(FMath::IsNearlyEqual(ReturnBefore-Unit->Health->Current,10*.35f*Amp,.01f) && S.Stats(3,2).Thorns==.25f && S.Stats(5,2).Thorns==.45f,TEXT("thorn retaliation is proportional to actual damage: 25/35/45 percent, before normal enemy damage modifiers"));SmokeAssert(Unit->FatigueStacks.Num()==1 && FMath::IsNearlyEqual(Unit->BriarVulnerability,.1f),TEXT("thorn melee contact applies fatigue and independent vulnerability as separate effects"));
    Clear();Wall->Level=4;Wall->Branch=2;Wall->Health->Initialize(Wall->Stats().Health);Wall->Health->ApplyDamage(100);const float H4=Wall->Health->Current;Wall->UpdateRepair(1);SmokeAssert(FMath::IsNearlyEqual(Wall->Health->Current-H4,2,.01f),TEXT("tier four self-repairs at half speed immediately after damage"));Wall->UpdateRepair(4);const float Out=Wall->Health->Current;Wall->UpdateRepair(1);SmokeAssert(FMath::IsNearlyEqual(Wall->Health->Current-Out,4,.01f),TEXT("five undamaged game seconds restores full self-repair"));
    Wall->Health->ApplyDamage(10);const float BurnHP=Wall->Health->Current;Wall->ApplyBurn(2,1);Wall->UpdateBurn(.5f);SmokeAssert(Wall->RecentDamageRemaining==5 && Wall->Health->Current<BurnHP,TEXT("burning and other damage paths reset the combat repair timer"));Wall->BurnRemaining=0;
    Wall->Level=5;Wall->Health->Initialize(Wall->Stats().Health);Wall->Health->ApplyDamage(100);const float H5=Wall->Health->Current;Wall->UpdateRepair(1);SmokeAssert(FMath::IsNearlyEqual(Wall->Health->Current-H5,6,.01f),TEXT("tier five self-repair remains full speed while under fire"));
    Wall->Level=3;Wall->Branch=1;Wall->Investment=130;Wall->Health->Initialize(Wall->Stats().Health);Wall->Health->ApplyDamage(Wall->Health->Maximum*.5f);Wall->RepairCooldown=0;const int Wallet=State()->Corn;SmokeAssert(Wall->RepairCost()==49 && Wall->Repair(Wall->GetActorLocation(),Error) && State()->Corn==Wallet-49 && Wall->RepairCooldown==12,TEXT("paid repairs keep the existing seventy-five percent investment rate and twelve-second cooldown"));SmokeAssert(!Wall->Repair(Wall->GetActorLocation(),Error),TEXT("repair cooldown prevents repeated repair spam"));
    bTestUnlocks=false;ProgressSave->HighestUnlocked=6;SmokeAssert(!Wall->Evolve(Wall->GetActorLocation(),Error) && Error.Contains(TEXT("L6")),TEXT("fourth-tier action enforces clear-level-six lock"));ProgressSave->HighestUnlocked=7;SmokeAssert(Wall->Evolve(Wall->GetActorLocation(),Error) && Wall->Level==4 && Wall->Health->Current==2880 && Wall->RepairCooldown==0,TEXT("fourth-tier upgrade fully heals and resets repair cooldown"));ProgressSave->HighestUnlocked=10;SmokeAssert(!Wall->Evolve(Wall->GetActorLocation(),Error) && Error.Contains(TEXT("L10")),TEXT("fifth-tier action enforces clear-level-ten lock"));ProgressSave->HighestUnlocked=11;SmokeAssert(Wall->Evolve(Wall->GetActorLocation(),Error) && Wall->Health->Current==5040,TEXT("fortified branch can actually purchase tier five"));Wall->Level=4;Wall->Branch=2;SmokeAssert(Wall->Evolve(Wall->GetActorLocation(),Error) && Wall->Health->Current==3360,TEXT("thorn branch can actually purchase tier five"));
    // Exercise actual legacy deserialization and migration with an isolated validation save.
    auto* Session=CastChecked<UPigstyGameInstance>(GetGameInstance());auto* SavedProgress=ProgressSave.Get();auto SavedSession=Session->SessionProgress;const FString Scenario=SmokeScenario;
    auto* Legacy=NewObject<UPigstyCampaignSave>();Legacy->Version=3;Legacy->Completed={6,10};Legacy->HighestUnlocked=11;Legacy->ScarecrowUnlockNotified=true;
    TArray<uint8> Bytes;UGameplayStatics::SaveGameToMemory(Legacy,Bytes);Session->SessionProgress=CastChecked<UPigstyCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));SmokeScenario=TEXT("save-slots");LoadProgress();
    SmokeAssert(ProgressSave->Version==5 && ProgressSave->WallOnlyUnlocks.Contains(6) && ProgressSave->WallOnlyUnlocks.Contains(10),TEXT("existing version-three progress receives the new wall-only unlock notices"));AcknowledgeUnlock();AcknowledgeUnlock();LoadProgress();SmokeAssert(ProgressSave->PendingUnlocks.IsEmpty() && ProgressSave->Completed.Contains(10),TEXT("new-stage notices are acknowledged once without clearing progress"));SmokeScenario=Scenario;Session->SessionProgress=SavedSession;ProgressSave=SavedProgress;bTestUnlocks=true;
    Wall->Health->ApplyDamage(10000000);Clear();
    for(int BranchChoice:{1,2}){
        Wall=NewWall();if(!Wall){SmokeAssert(false,TEXT("siege fixture rebuilds its wall"));break;}Wall->Level=5;Wall->Branch=BranchChoice;Wall->Health->Initialize(Wall->Stats().Health);Wall->RepelCooldown=0;
        for(int I=0;I<6;++I){auto* E=Place(Wall,EInvaderKind::Runner,4,150+(I/3)*40,I%3);E->AttackClock=0;}
        auto* Leader=Place(Wall,EInvaderKind::Captain,4,250,1);Leader->AttackClock=0;auto* B=Place(Wall,EInvaderKind::Heavy,5,155,1);B->AttackClock=0;B->bBossEngaged=true;B->BossCharge=1;
        float Seconds=0;for(;Seconds<20 && Wall->Health->IsAlive();Seconds+=1.f/30){UpdateAuras();Step(1.f/30,true);if(Wall->Health->IsAlive())Wall->UpdateRepair(1.f/30);}
        UE_LOG(LogTemp,Display,TEXT("WALL_SIEGE branch=%d seconds=%.2f remaining_hp=%.1f max_hp=%.1f"),BranchChoice,Seconds,Wall->Health->Current,Wall->Health->Maximum);
        SmokeAssert(Seconds>=8,FString::Printf(TEXT("tier-five branch %d survives at least eight seconds against six rank-four runners, captain aura and guard boss without supporting guns or healing"),BranchChoice));
        if(Wall->Health->IsAlive())Wall->Health->ApplyDamage(10000000);Clear();
    }
    // Equal incoming DPS isolates actual durability from retaliation killing the attackers.
    float RawHold[2]={0,0};
    for(int Choice:{1,2}){Wall=NewWall();if(!Wall){SmokeAssert(false,TEXT("raw durability fixture builds"));break;}Wall->Level=5;Wall->Branch=Choice;Wall->Health->Initialize(Wall->Stats().Health);
        for(;RawHold[Choice-1]<60 && Wall->Health->IsAlive();RawHold[Choice-1]+=1.f/30){Wall->Health->ApplyDamage(100.f/30);if(Wall->Health->IsAlive())Wall->UpdateRepair(1.f/30);}
        UE_LOG(LogTemp,Display,TEXT("WALL_RAW branch=%d seconds=%.2f incoming_dps=100"),Choice,RawHold[Choice-1]);if(Wall->Health->IsAlive())Wall->Health->ApplyDamage(10000000);}
    SmokeAssert(RawHold[0]>RawHold[1] && FMath::IsNearlyEqual(RawHold[1]/RawHold[0],2.f/3,.01f),TEXT("under identical sustained incoming DPS thorn wall holds two thirds as long as fortified wall"));
    for(int Choice:{1,2}){
        Clear();Wall=NewWall();if(!Wall){SmokeAssert(false,TEXT("continuous siege fixture builds"));break;}Wall->Level=5;Wall->Branch=Choice;Wall->Health->Initialize(Wall->Stats().Health);Wall->RepelCooldown=0;
        for(int I=0;I<18;++I){auto* E=Place(Wall,EInvaderKind::Runner,4,150+(I/3)*55,I%3);E->AttackClock=0;}
        auto* C=Place(Wall,EInvaderKind::Captain,4,260,1);C->AttackClock=0;auto* B=Place(Wall,EInvaderKind::Heavy,5,155,1);B->AttackClock=0;B->bBossEngaged=true;B->BossCharge=1;int Added=0;float Time=0;
        for(;Time<45 && Wall->Health->IsAlive();Time+=1.f/30){
            int Live=0;for(APigstyInvader* E:Invaders)Live+=E->IsAlive() && E->Kind==EInvaderKind::Runner;
            for(int I=Live;I<18;++I){auto* E=Place(Wall,EInvaderKind::Runner,4,600+(I-Live)*35,(Added++)%3);E->AttackClock=0;}
            UpdateAuras();Step(1.f/30,true);if(Wall->Health->IsAlive())Wall->UpdateRepair(1.f/30);
        }
        UE_LOG(LogTemp,Display,TEXT("WALL_CONTINUOUS branch=%d seconds=%.2f replacement_runners=%d remaining_hp=%.1f"),Choice,Time,Added,Wall->Health->Current);
        SmokeAssert(Time>=8,FString::Printf(TEXT("continuous elite reinforcements do not instantly break fifth-tier branch %d"),Choice));if(Wall->Health->IsAlive())Wall->Health->ApplyDamage(10000000);Clear();
    }
    FinishSmoke();return true;
}

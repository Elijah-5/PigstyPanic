#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PigstyBenchTrace {
using FRows=TArray<TSharedPtr<FJsonValue>>;
FRows Towers,Samples,Events,Results,Captures;
int CapturedStates=0;
float FirstSealAt=-1,LastCaptureAt=-1;
float Start=0,NextSample=0,PreviousWindup=0,PreviousRevive=0,LastHP=0,MaxHP=0;
int Case=0,PreviousLayers=0,PreviousResurrections=0,PreviousBuildings=0;
FString PreviousPhase;
const EInvaderKind Kinds[]={EInvaderKind::Farmhand,EInvaderKind::Heavy,EInvaderKind::Priest,EInvaderKind::Saboteur};
FString Phase(APigstyInvader* B){if(B->Kind==EInvaderKind::Priest)return B->WeakRemaining>0 ? TEXT("weak") : B->HolyDurability>0 ? TEXT("sealed") : TEXT("healing_charge");if(B->Kind==EInvaderKind::Heavy)return B->BossChannel>0 ? TEXT("siege") : B->Shield>0 ? TEXT("shared_shield") : TEXT("shield_gap");if(B->Kind==EInvaderKind::Saboteur)return B->FireExtinguished>0 ? TEXT("doused") : TEXT("furnace");return TEXT("rally_leader");}
TSharedRef<FJsonObject> Row(float T){auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("case"),Case);R->SetNumberField(TEXT("kind"),int(Kinds[Case]));R->SetNumberField(TEXT("t"),T);return R;}
void Event(float T,const FString& Name,float Value=0,APigstyInvader* B=nullptr){auto R=Row(T);R->SetStringField(TEXT("event"),Name);R->SetNumberField(TEXT("value"),Value);if(B){R->SetNumberField(TEXT("hp"),B->Health->Current);R->SetNumberField(TEXT("seal"),B->HolyDurability);R->SetNumberField(TEXT("layers"),B->HolyLayers());R->SetNumberField(TEXT("actual_healing_total"),B->TotalHealingDone);R->SetNumberField(TEXT("revive_charge"),B->ReviveCharge);}Events.Add(MakeShared<FJsonValueObject>(R));}
}
bool APigstyGameMode::RunBossBenchmark()
{
    using namespace PigstyBenchTrace;const bool Diagnostic=SmokeScenario==TEXT("priest-cycle"),VisualCapture=SmokeScenario==TEXT("priest-visuals"),PriestOnly=Diagnostic || VisualCapture || SmokeScenario==TEXT("priest-balance");
    if(!Pig || SmokeAge<.3f)return true;const float Ref=FMath::Max(400.f,Routes[0]->Length()-2000);const FVector Center=Routes[0]->Position(Ref);
    auto Save=[&](){auto R=MakeShared<FJsonObject>();R->SetStringField(TEXT("mode"),TEXT("paid local encounter; normal tower and sty HP; full-health escorts; no initial priest seals; no manual repair; split first/boss targeting; budget resets between bosses"));R->SetBoolField(TEXT("diagnostic_no_antiheal"),Diagnostic);R->SetNumberField(TEXT("priest_seal_healing"),PigstyRules::PriestBossSealHealing);R->SetNumberField(TEXT("priest_revival_healing"),PigstyRules::PriestBossRevivalHealing);R->SetNumberField(TEXT("budget"),3800);R->SetNumberField(TEXT("guard_engaged_speed_scale"),.5);R->SetStringField(TEXT("strategy"),SmokeStrategy ? TEXT("B") : TEXT("A"));R->SetArrayField(TEXT("towers"),Towers);R->SetArrayField(TEXT("samples"),Samples);R->SetArrayField(TEXT("events"),Events);R->SetArrayField(TEXT("results"),Results);R->SetArrayField(TEXT("captures"),Captures);FString Out;auto W=TJsonWriterFactory<>::Create(&Out);FJsonSerializer::Serialize(R,W);FString Path;FParse::Value(FCommandLine::Get(),TEXT("PigstyReport="),Path);FFileHelper::SaveStringToFile(Out,*FPaths::ChangeExtension(Path,TEXT("trace.json")));};
    auto StartFight=[&](){
        State()->SetPhase(EPigstyPhase::Preparing);
        for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E && E->IsAlive())E->Health->ApplyDamage(10000000);
        for(APigstyDefense* D:TArray<TObjectPtr<APigstyDefense>>(Defenses))if(D && D->Health->IsAlive())D->Health->ApplyDamage(10000000);
        for(TActorIterator<AActor> It(GetWorld());It;++It)if(Cast<APigstyProjectile>(*It) || Cast<APigstyBee>(*It) || Cast<APigstyWarhead>(*It) || Cast<APigstyFireCan>(*It) || Cast<APigstyHealingBottle>(*It) || Cast<APigstyOil>(*It))It->Destroy();
        OilPatches.Empty();Fallen.Empty();ResurrectedSouls.Empty();State()->Corn=3800;Sty->Health->Initialize(LevelSpec().StyHealth);BossDeathsThisWave=0;ReinforcementClock=4;ReinforcementSerial=0;SpawnClock=MAX_flt;State()->RemainingToSpawn=1;NextLaneOrder.Init(0,Routes.Num());
        FString Error;const FIntPoint WallCell=PigstyRules::WorldToCell(Center,Balance->CellSize);
        if(auto* D=Grid->TryBuild(EDefenseKind::HayBarricade,WallCell,Center+FVector(200,0,0),Error)){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(1,D->GetActorLocation(),Error);}
        struct FSpot{FIntPoint C;float D;};TArray<FSpot> Spots;for(int X=1;X<23;++X)for(int Y=2;Y<18;++Y){FIntPoint C(X,Y);const float D=FVector::DistSquared2D(PigstyRules::CellToWorld(C,Balance->CellSize),Center);if(D<600*600 && D>160*160)Spots.Add({C,D});}Spots.Sort([](const FSpot& A,const FSpot& B){return A.D<B.D;});
        TArray<FSpot> MudSpots=Spots;const FVector MudGoal=Routes[0]->Position(Ref+400);MudSpots.Sort([&](const FSpot& A,const FSpot& B){return FVector::DistSquared2D(PigstyRules::CellToWorld(A.C,Balance->CellSize),MudGoal)<FVector::DistSquared2D(PigstyRules::CellToWorld(B.C,Balance->CellSize),MudGoal);});
        APigstyDefense* Mud=nullptr;for(const auto& S:MudSpots){const FVector P=PigstyRules::CellToWorld(S.C,Balance->CellSize);Mud=Grid->TryBuild(EDefenseKind::MudSprinkler,S.C,P+FVector(100,0,0),Error);if(Mud){Mud->TryUpgrade(P,Error);Mud->Specialize(1,P,Error);break;}}
        int Made=0;for(const auto& S:Spots){const auto K=Made<(SmokeStrategy ? 4 : 6) ? EDefenseKind::CornLauncher : Made<9 ? EDefenseKind::PumpkinMortar : EDefenseKind::Beehive;const FVector P=PigstyRules::CellToWorld(S.C,Balance->CellSize);
            if(auto* D=Grid->TryBuild(K,S.C,P+FVector(100,0,0),Error)){D->TryUpgrade(P,Error);D->Specialize(K==EDefenseKind::Beehive ? Made==10 ? 1 : 2 : K==EDefenseKind::CornLauncher ? (SmokeStrategy ? 1 : 2) : 1,P,Error);D->Priority=K==EDefenseKind::CornLauncher ? (Made<(SmokeStrategy ? 2 : 4) ? EPigstyPriority::First : EPigstyPriority::Boss) : K==EDefenseKind::PumpkinMortar ? (Made<(SmokeStrategy ? 6 : 7) ? EPigstyPriority::First : EPigstyPriority::Boss) : EPigstyPriority::First;if(++Made>=11)break;}}
        for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::Beehive && D->Branch==1){D->Evolve(D->GetActorLocation(),Error);break;}
        if(!SmokeStrategy)for(APigstyDefense* D:Defenses)if(D->Kind==EDefenseKind::PumpkinMortar){D->Evolve(D->GetActorLocation(),Error);break;}
        if(Diagnostic)for(APigstyDefense* D:Defenses)D->Priority=EPigstyPriority::Boss;
        const FVector Rear=Routes[0]->Position(Ref+600);if(auto* D=Grid->TryBuild(EDefenseKind::HayBarricade,PigstyRules::WorldToCell(Rear,Balance->CellSize),Rear+FVector(150,0,0),Error)){D->TryUpgrade(D->GetActorLocation(),Error);D->Specialize(1,D->GetActorLocation(),Error);}
        if(Case==(PriestOnly ? 2 : 0)){for(APigstyDefense* D:Defenses){auto R=MakeShared<FJsonObject>();const auto S=D->Stats();R->SetNumberField(TEXT("kind"),int(D->Kind));R->SetStringField(TEXT("name"),D->Spec().Name.ToString());R->SetNumberField(TEXT("tier"),D->Level);R->SetNumberField(TEXT("branch"),D->Branch);R->SetNumberField(TEXT("invested"),D->Investment);R->SetNumberField(TEXT("cell_x"),D->Cell.X);R->SetNumberField(TEXT("cell_y"),D->Cell.Y);R->SetNumberField(TEXT("health"),S.Health);R->SetNumberField(TEXT("damage"),S.Damage);R->SetNumberField(TEXT("interval"),S.Interval);R->SetNumberField(TEXT("range"),S.Range);R->SetNumberField(TEXT("poison_dps"),S.StingDPS);R->SetNumberField(TEXT("heal_cut"),S.HealCut);R->SetNumberField(TEXT("slow_multiplier"),S.Slow);R->SetNumberField(TEXT("heal_fraction"),S.HealFraction);R->SetNumberField(TEXT("nuclear_damage"),S.NuclearDamage);R->SetNumberField(TEXT("nuclear_chance"),S.NuclearChance);R->SetNumberField(TEXT("splash_radius"),S.Radius);R->SetNumberField(TEXT("mid_damage"),S.MidDamage);R->SetNumberField(TEXT("edge_damage"),S.EdgeDamage);R->SetNumberField(TEXT("self_repair"),S.SelfRepair);R->SetNumberField(TEXT("heal_charge_interval"),D->Kind==EDefenseKind::Beehive && D->Branch==1 && D->Level==4 ? 20 : 0);const TCHAR* Priorities[]={TEXT("First"),TEXT("Heavy"),TEXT("Support"),TEXT("LowestHealth"),TEXT("Nearest"),TEXT("Boss")};R->SetStringField(TEXT("priority"),Priorities[int(D->Priority)]);Towers.Add(MakeShared<FJsonValueObject>(R));}SmokeAssert(Made==11 && Mud && Defenses.Num()==14 && State()->Corn>=0,TEXT("normal-HP fixture buys all towers, upgrades and specialties within 3800 corn"));}
        State()->SetPhase(EPigstyPhase::WaveActive);State()->Wave=1;Start=SmokeAge;NextSample=0;PreviousPhase=TEXT("");PreviousWindup=PreviousRevive=0;PreviousLayers=PreviousResurrections=0;PreviousBuildings=Defenses.Num();
        auto* B=SpawnInvader(Kinds[Case],0,5);B->Progress=Ref-500;B->SetActorLocation(Routes[0]->ColumnPosition(B->Progress,B->Column));B->bBossEngaged=true;LastHP=MaxHP=B->Health->Maximum;
        for(int I=0;I<3;++I){auto* E=SpawnInvader(I==2 ? EInvaderKind::Farmhand : EInvaderKind::Heavy,0,3);E->Progress=B->Progress+120+I*55;E->SetActorLocation(Routes[0]->ColumnPosition(E->Progress,E->Column));E->bBossSummon=true;E->RuntimeSpec.CornDrop=0;}
        Event(0,TEXT("spawn"),MaxHP,B);
        if(VisualCapture){Pig->SetActorLocation(Center+FVector(100,-180,60));Pig->CameraBoom->TargetArmLength=1450;auto* PC=Cast<APigstyController>(Pig->GetController());if(PC)PC->SelectedInvader=B;}

    };
    if(SmokeStep==0){++SmokeStep;bTestUnlocks=true;Towers.Empty();Samples.Empty();Events.Empty();Results.Empty();Captures.Empty();CapturedStates=0;FirstSealAt=LastCaptureAt=-1;Case=PriestOnly ? 2 : 0;if(Diagnostic){Balance=DuplicateObject<UPigstyBalance>(Balance,this);for(auto& D:Balance->Defenses)if(D.Kind==EDefenseKind::Beehive)D.TierTwo.HealCut=D.BranchA.HealCut=D.BranchB.HealCut=D.TierFourA.HealCut=D.TierFour.HealCut=0;}FParse::Value(FCommandLine::Get(),TEXT("PigstyStrategy="),SmokeStrategy);StartFight();return true;}
    const float T=SmokeAge-Start;APigstyInvader* B=nullptr;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && E->IsBoss())B=E;
    if(B){
        const FString P=Phase(B);if(P!=PreviousPhase){Event(T,TEXT("phase:")+P,B->HolyDurability,B);if(FirstSealAt<0 && P==TEXT("sealed"))FirstSealAt=T;PreviousPhase=P;}
        if(B->HolyLayers()!=PreviousLayers){Event(T,TEXT("seal_layers"),B->HolyLayers(),B);PreviousLayers=B->HolyLayers();}
        if(B->ReviveWindup>0 && PreviousRevive<=0)Event(T,TEXT("revive_started"),B->ReviveSoul,B);
        if(B->ReviveWindup<=0 && PreviousRevive>0 && ResurrectedSouls.Num()==PreviousResurrections)Event(T,TEXT("revive_interrupted"),0,B);
        if(ResurrectedSouls.Num()!=PreviousResurrections){Event(T,TEXT("revive_completed"),ResurrectedSouls.Num(),B);PreviousResurrections=ResurrectedSouls.Num();}
        if(B->BossWindup>0 && PreviousWindup<=0)Event(T,TEXT("skill_windup"),B->BossWindupMax,B);
        if(B->BossWindup<=0 && PreviousWindup>0)Event(T,B->BossPause>.6f || B->WeakRemaining>0 || B->FireExtinguished>0 ? TEXT("skill_interrupted") : TEXT("skill_released"),0,B);
        if(Defenses.Num()<PreviousBuildings){Event(T,TEXT("tower_lost"),PreviousBuildings-Defenses.Num());PreviousBuildings=Defenses.Num();}
        PreviousWindup=B->BossWindup;PreviousRevive=B->ReviveWindup;LastHP=B->Health->Current;
        if(T>=NextSample){NextSample+=1;auto R=Row(T);R->SetNumberField(TEXT("hp"),LastHP);R->SetNumberField(TEXT("hp_max"),MaxHP);R->SetNumberField(TEXT("shield"),B->Shield);R->SetNumberField(TEXT("seal"),B->HolyDurability);R->SetNumberField(TEXT("layers"),B->HolyLayers());R->SetNumberField(TEXT("actual_healing_total"),B->TotalHealingDone);R->SetNumberField(TEXT("heal_charge"),B->HealingCharge);R->SetNumberField(TEXT("revive_charge"),B->ReviveCharge);R->SetNumberField(TEXT("weak_seconds"),B->WeakRemaining);R->SetNumberField(TEXT("resistance"),B->MechanicResistance());R->SetNumberField(TEXT("skill_remaining"),B->BossCharge);R->SetNumberField(TEXT("route_progress"),B->Progress);R->SetNumberField(TEXT("move_speed"),B->MoveVelocity.Size2D());R->SetNumberField(TEXT("slow_multiplier"),B->SlowMultiplier);float WallHP=0;for(APigstyDefense* D:Defenses)if(D && D->IsBarricade() && D->Health->IsAlive())WallHP+=D->Health->Current;R->SetNumberField(TEXT("wall_hp"),WallHP);R->SetNumberField(TEXT("building_count"),Defenses.Num());R->SetNumberField(TEXT("douse"),B->MudExposure);R->SetNumberField(TEXT("sty_hp"),Sty->Health->Current);R->SetNumberField(TEXT("living_escorts"),Invaders.Num()-1);R->SetStringField(TEXT("phase"),P);Samples.Add(MakeShared<FJsonValueObject>(R));}
    }
    if(VisualCapture && B){
        auto Capture=[&](int Bit,const TCHAR* Name){
            FString Requested;FParse::Value(FCommandLine::Get(),TEXT("PigstyScreenshot="),Requested);
            const FString Path=FPaths::GetPath(Requested)/(FString(Name)+TEXT(".png"));
            FScreenshotRequest::RequestScreenshot(Path,true,false);CapturedStates|=Bit;LastCaptureAt=T;
            auto R=Row(T);R->SetStringField(TEXT("file"),Path);R->SetStringField(TEXT("phase"),Phase(B));
            R->SetNumberField(TEXT("hp"),B->Health->Current);R->SetNumberField(TEXT("layers"),B->HolyLayers());R->SetNumberField(TEXT("seal"),B->HolyDurability);
            R->SetNumberField(TEXT("revive_windup"),B->ReviveWindup);R->SetNumberField(TEXT("revive_soul"),B->ReviveSoul);R->SetNumberField(TEXT("weak_seconds"),B->WeakRemaining);
            if(const auto* F=Fallen.FindByPredicate([&](const FPigstyFallen& V){return V.Soul==B->ReviveSoul;})){R->SetNumberField(TEXT("target_kind"),int(F->Kind));R->SetNumberField(TEXT("target_tier"),F->Tier);}
            Captures.Add(MakeShared<FJsonValueObject>(R));
        };
        if(!(CapturedStates&1) && B->HolyDurability>0 && FirstSealAt>=0 && T-FirstSealAt>.35f)Capture(1,TEXT("Priest_Charged"));
        if(!(CapturedStates&2) && B->ReviveWindup>.5f && B->ReviveWindup<1.35f)Capture(2,TEXT("Priest_Revive_Target"));
        if(!(CapturedStates&4) && B->WeakRemaining>6 && B->WeakRemaining<7.6f)Capture(4,TEXT("Priest_Weak"));
        if(CapturedStates==7 && T-LastCaptureAt>.65f){
            SmokeAssert(true,TEXT("captured naturally charged seals, an active revival target and full-break weakness with normal towers and antiheal"));
            Save();FinishSmoke();return true;
        }
    }
    const bool Dead=!B,Lost=Sty->Health->Current<=0,Timeout=T>240;
    if(Dead || Lost || Timeout){auto R=Row(T);R->SetStringField(TEXT("result"),Dead ? TEXT("defeated") : Lost ? TEXT("sty_lost") : TEXT("timeout"));R->SetNumberField(TEXT("hp_remaining"),Dead ? 0 : LastHP);R->SetNumberField(TEXT("hp_max"),MaxHP);R->SetNumberField(TEXT("sty_hp"),Sty->Health->Current);R->SetNumberField(TEXT("revivals"),ResurrectedSouls.Num());Results.Add(MakeShared<FJsonValueObject>(R));auto EndSample=Row(T);EndSample->SetNumberField(TEXT("hp"),Dead ? 0 : LastHP);EndSample->SetNumberField(TEXT("hp_max"),MaxHP);EndSample->SetStringField(TEXT("phase"),Dead ? TEXT("defeated") : Lost ? TEXT("sty_lost") : TEXT("timeout"));Samples.Add(MakeShared<FJsonValueObject>(EndSample));Event(T,Dead ? TEXT("defeated") : Lost ? TEXT("sty_lost") : TEXT("timeout"),Dead ? 0 : LastHP);SmokeAssert(Dead,FString::Printf(TEXT("normal-HP case %d: %s at %.1fs, boss HP %.0f, sty %.0f"),Case,Dead ? TEXT("defeated") : Lost ? TEXT("sty lost") : TEXT("timeout"),T,Dead ? 0 : LastHP,Sty->Health->Current));
        if(PriestOnly && !Diagnostic){
            int Charges=0,Revivals=0,Weaknesses=0;float WeakStart=-1,WeakEnd=-1;
            for(const auto& V:Events){const auto E=V->AsObject();const FString Name=E->GetStringField(TEXT("event"));
                if(Name==TEXT("phase:sealed"))++Charges;
                if(Name==TEXT("revive_completed"))++Revivals;
                if(Name==TEXT("phase:weak")){++Weaknesses;if(WeakStart<0)WeakStart=E->GetNumberField(TEXT("t"));}
                if((Name==TEXT("phase:healing_charge") || Name==TEXT("phase:sealed")) && WeakStart>=0 && WeakEnd<0)WeakEnd=E->GetNumberField(TEXT("t"));
            }
            SmokeAssert(Charges>0,TEXT("normal towers and active antiheal: priest naturally earns seals"));
            SmokeAssert(Revivals>0,TEXT("normal towers and active antiheal: priest completes an actual revival"));
            SmokeAssert(Weaknesses>0,TEXT("normal towers and active antiheal: all five seals break and weakness starts"));
            SmokeAssert(WeakEnd>=0 && FMath::Abs((WeakEnd-WeakStart)-8)<.1f,TEXT("priest survives the full eight-second weakness and returns to charging"));
        }
        if(++Case>=(PriestOnly ? 3 : 4)){Save();FinishSmoke();return true;}StartFight();
    }
    return true;
}

#include "PigstyTelemetry.h"
#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/SecureHash.h"
#include "JsonObjectConverter.h"
#include "Async/Async.h"

namespace {
const TCHAR* MetricNames[]={TEXT("life"),TEXT("shield"),TEXT("mechanic"),TEXT("amplification_estimate"),TEXT("healing_prevented"),TEXT("healing_effective"),TEXT("healing_requested"),TEXT("tanked"),TEXT("blocked"),TEXT("guard_cost"),TEXT("control_seconds"),TEXT("corn_produced"),TEXT("kills"),TEXT("hits"),TEXT("criticals"),TEXT("attributed_life"),TEXT("requested_damage"),TEXT("overkill"),TEXT("periodic_damage"),TEXT("overheal"),TEXT("nectar_heal"),TEXT("regen_heal"),TEXT("vulnerability_amp"),TEXT("haste_amp"),TEXT("shots"),TEXT("burn_prevented"),TEXT("nectar_saves")};
TSharedRef<FJsonObject> TotalsJSON(const FPigstyCombatTotals& T){auto O=MakeShared<FJsonObject>();for(int I=0;I<int(EPigstyMetric::Count);++I)O->SetNumberField(MetricNames[I],T.Values[I]);auto Types=MakeShared<FJsonObject>();for(int I=0;I<9;++I)Types->SetNumberField(FString::FromInt(I),T.ByStyle[I]);O->SetObjectField(TEXT("damage_by_style"),Types);return O;}
FString JSON(const TSharedRef<FJsonObject>& O){FString S;auto W=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&S);FJsonSerializer::Serialize(O,W);return S;}
double Category(const FPigstyCombatTotals& T,int I){switch(I){case 0:return T.Get(EPigstyMetric::AttributedLife);case 1:return T.Get(EPigstyMetric::Shield);case 2:return T.Get(EPigstyMetric::Mechanic);case 3:return T.Get(EPigstyMetric::Amp)+T.Get(EPigstyMetric::AntiHeal);case 4:return T.Get(EPigstyMetric::Heal);case 5:return T.Get(EPigstyMetric::BurnPrevented)+FMath::Max(0.,T.Get(EPigstyMetric::Tanked)-T.Get(EPigstyMetric::GuardCost))+FMath::Max(0.,T.Get(EPigstyMetric::Blocked)-T.Get(EPigstyMetric::GuardCost));case 6:return T.Get(EPigstyMetric::Control);case 7:return T.Get(EPigstyMetric::Corn);default:return 0;}}
FString CanonicalTelemetry(const TSharedPtr<FJsonValue>& V){
    if(V->Type==EJson::Object){const auto O=V->AsObject();TArray<FString> Keys;O->Values.GetKeys(Keys);Keys.Sort();FString R=TEXT("O")+FString::FromInt(Keys.Num());for(const auto& K:Keys)R+=TEXT("K")+FString::FromInt(K.Len())+TEXT(":")+K+CanonicalTelemetry(O->Values[K]);return R;}
    if(V->Type==EJson::Array){FString R=TEXT("A")+FString::FromInt(V->AsArray().Num());for(const auto& X:V->AsArray())R+=CanonicalTelemetry(X);return R;}
    auto O=MakeShared<FJsonObject>();O->SetField(TEXT("v"),V);return JSON(O);
}

}
FPigstyCombatRecorder* PigstyTelemetry::Get(const UObject* O){if(!O || !O->GetWorld())return nullptr;auto* G=Cast<APigstyGameMode>(O->GetWorld()->GetAuthGameMode());return G && G->Recorder && G->Recorder->Enabled ? G->Recorder.Get() : nullptr;}
FPigstyCombatContext PigstyTelemetry::Context(APigstyDefense* D,EPigstyHitStyle S){auto* R=Get(D);return R ? R->Context(D,S) : FPigstyCombatContext();}
FPigstyCombatRecorder::FPigstyCombatRecorder(APigstyGameMode* G):Game(G)
{
    Enabled=!FParse::Param(FCommandLine::Get(),TEXT("PigstyTelemetryOff")) && (!G->bSmoke || G->SmokeScenario.StartsWith(TEXT("telemetry")) || FParse::Param(FCommandLine::Get(),TEXT("PigstyRecordAudit")));
    Detailed=true; // All normal play sessions retain local diagnostic events.
    Detailed=Detailed || G->ActiveSaveSlot()==2 || FParse::Param(FCommandLine::Get(),TEXT("PigstyDetailedStats"));
    if(GConfig){GConfig->GetBool(TEXT("PigstyStatistics"),TEXT("DamageNumbers"),ShowNumbers,GGameUserSettingsIni);}
    Numbers.Reserve(128);
}
FPigstyCombatRecorder::~FPigstyCombatRecorder(){if(FileTask)FileTask->Wait();}
void FPigstyCombatRecorder::Start()
{
    if(!Enabled || Started)return;Started=true;RunStart=Game->GetWorld()->GetTimeSeconds();LastCorn=Game->State()->Corn;LastSty=Game->Sty->Health->Current;
    static FString ModuleHash;
    if(ModuleHash.IsEmpty()){FString Binary=FPaths::ProjectPluginsDir()/TEXT("PigstyGameplay/Binaries/Mac/UnrealEditor-PigstyGameplay.dylib");if(!FPaths::FileExists(Binary))Binary=FPlatformProcess::ExecutablePath();TArray<uint8> Bytes;if(FFileHelper::LoadFileToArray(Bytes,*Binary)){uint8 Digest[20];FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num(),Digest);ModuleHash=BytesToHex(Digest,20);}}
    BuildFingerprint=ModuleHash;FString Inventory;for(const auto& D:Game->Balance->Defenses)for(int T=1;T<=D.MaximumTier();++T)for(int Branch=T>=3 ? 1 : 0;Branch<=(T>=3 ? 2 : 0);++Branch){const auto Values=D.Stats(T,Branch);auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FDefenseStats::StaticStruct(),&Values,O,0,0);Inventory+=JSON(O);Inventory+=FString::FromInt(D.StagePrice(T,Branch));}auto FullBalance=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(UPigstyBalance::StaticClass(),Game->Balance.Get(),FullBalance,0,0);Inventory=CanonicalTelemetry(MakeShared<FJsonValueObject>(FullBalance));FTCHARToUTF8 Encoded(*Inventory);uint8 InventoryDigest[20];FSHA1::HashBuffer(Encoded.Get(),Encoded.Length(),InventoryDigest);BalanceFingerprint=BytesToHex(InventoryDigest,20);
    MapSnapshot=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyMapLayout::StaticStruct(),&Game->MapSpec(),MapSnapshot.ToSharedRef(),0,0);
    MapSnapshot->SetNumberField(TEXT("cellSize"),Game->Balance->CellSize);MapSnapshot->SetNumberField(TEXT("coreContactSpan"),120);
    const FString MapText=CanonicalTelemetry(MakeShared<FJsonValueObject>(MapSnapshot));FTCHARToUTF8 MapBytes(*MapText);uint8 MapDigest[20];FSHA1::HashBuffer(MapBytes.Get(),MapBytes.Length(),MapDigest);MapFingerprint=BytesToHex(MapDigest,20);
    Directory=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Playtests"),FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))+TEXT("-")+FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8));
    IFileManager::Get().MakeDirectory(*Directory,true);Event(TEXT("run_start"));
}
uint32 FPigstyCombatRecorder::Register(APigstyDefense* D)
{
    if(!Enabled || !D)return 0;
    uint32 ID=IDs.FindRef(D);if(!ID){ID=NextID++;IDs.Add(D,ID);FPigstyCombatRow R;R.ID=ID;Rows.Add(ID,R);}
    auto& R=Rows.FindChecked(ID);R.Kind=int(D->Kind);R.Tier=D->Level;R.Branch=D->Branch;R.Investment=D->Investment;R.Cell=D->Cell;R.Alive=D->Health->IsAlive() && !D->IsActorBeingDestroyed();return ID;
}
FPigstyCombatContext FPigstyCombatRecorder::Context(APigstyDefense* D,EPigstyHitStyle S)
{
    FPigstyCombatContext C;C.Source=Register(D);C.Style=S;if(D){C.Tier=D->Level;C.Branch=D->Branch;C.Investment=D->Investment;C.BuffSource=D->RageSource;C.DamageFactor=D->DamageFactor();C.RateFactor=D->RateFactor();}return C;
}
void FPigstyCombatRecorder::Add(uint32 ID,EPigstyMetric M,double V)
{
    if(!Enabled || !Started || V<=0 || !FMath::IsFinite(V))return;auto* R=Rows.Find(ID);if(!R)return;R->Total.Add(M,V);R->Waves.FindOrAdd(Wave).Add(M,V);StageTotals.FindOrAdd(FString::Printf(TEXT("%u/%d/%d"),ID,ActiveDamageContext && ID==ActiveDamageContext->Source ? ActiveDamageContext->Tier : R->Tier,ActiveDamageContext && ID==ActiveDamageContext->Source ? ActiveDamageContext->Branch : R->Branch)).Add(M,V);
}
void FPigstyCombatRecorder::Event(FName Type,uint32 Source,double Amount,AActor* Target)
{
    if(!Enabled || !Started)return;
    if(Type==TEXT("nectar_saved"))Add(Source,EPigstyMetric::NectarSaves,1);
    if(Type==TEXT("repair")){LastRepair+=Amount;RepairSpent+=Amount;}if(Type==TEXT("spend"))CornSpent+=Amount;if(Type==TEXT("income"))CornIncome+=Amount;
    auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("type"),Type.ToString());O->SetNumberField(TEXT("time"),Game->GetWorld()->GetTimeSeconds()-RunStart);O->SetNumberField(TEXT("battle_time"),BattleSeconds);O->SetNumberField(TEXT("wave"),Wave);O->SetNumberField(TEXT("source"),Source);O->SetNumberField(TEXT("amount"),Amount);
    if(Target){O->SetNumberField(TEXT("target"),Target->GetUniqueID());O->SetNumberField(TEXT("x"),Target->GetActorLocation().X);O->SetNumberField(TEXT("y"),Target->GetActorLocation().Y);if(auto* E=Cast<APigstyInvader>(Target)){O->SetNumberField(TEXT("enemy_kind"),int(E->Kind));O->SetNumberField(TEXT("enemy_tier"),E->Tier);O->SetNumberField(TEXT("lane"),E->Lane);}}
    if(Detailed && DetailBytes<100ull*1024*1024){FString Line=JSON(O)+TEXT("\n");PendingEvents+=Line;DetailBytes+=FTCHARToUTF8(*Line).Length();}
}
void FPigstyCombatRecorder::Detail(FName Type,uint32 Source,const TSharedRef<FJsonObject>& O)
{
    if(!Enabled || !Started)return;
    O->SetStringField(TEXT("type"),Type.ToString());O->SetNumberField(TEXT("source"),Source);O->SetNumberField(TEXT("battle_time"),BattleSeconds);O->SetNumberField(TEXT("time"),Game->GetWorld()->GetTimeSeconds()-RunStart);O->SetNumberField(TEXT("wave"),Wave);
    if(Detailed && DetailBytes<100ull*1024*1024){const FString Line=JSON(O)+TEXT("\n");PendingEvents+=Line;DetailBytes+=FTCHARToUTF8(*Line).Length();}
}
void FPigstyCombatRecorder::Stage(APigstyDefense* D,FName Action)
{
    if(!Enabled || !Started)return;const uint32 ID=Register(D);auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("action"),Action.ToString());O->SetNumberField(TEXT("source"),ID);O->SetBoolField(TEXT("preparing"),Game->State()->Phase==EPigstyPhase::Preparing);O->SetNumberField(TEXT("opening_wave"),Game->State()->Wave+(Game->State()->Phase==EPigstyPhase::Preparing ? 1 : 0));O->SetNumberField(TEXT("kind"),int(D->Kind));O->SetNumberField(TEXT("tier"),D->Level);O->SetNumberField(TEXT("branch"),D->Branch);O->SetNumberField(TEXT("invested"),D->Investment);O->SetNumberField(TEXT("time"),Game->GetWorld()->GetTimeSeconds()-RunStart);O->SetNumberField(TEXT("battle_time"),BattleSeconds);O->SetNumberField(TEXT("wave"),Game->State()->Wave);O->SetNumberField(TEXT("x"),D->Cell.X);O->SetNumberField(TEXT("y"),D->Cell.Y);Stages.Add(MakeShared<FJsonValueObject>(O));Event(Action,ID,D->Investment,D);
}
void FPigstyCombatRecorder::Damage(APigstyInvader* E,const FPigstyCombatContext& C,float Requested,float Life,float Shield,int Mechanic,float Overkill)
{
    if(C.Source && Life+Shield>0)for(APigstyDefense* D:Game->Defenses)if(D && Register(D)==C.Source){D->RecentOutput.Add(FVector2D(Game->BattleTime,Life+Shield));break;}

    if(!Started || !Enabled)return;TGuardValue<const FPigstyCombatContext*> Snapshot(ActiveDamageContext,&C);++DamageEvents;if(!Rows.Contains(C.Source))++UnknownDamageEvents;
    Add(C.Source,EPigstyMetric::RequestedDamage,Requested);Add(C.Source,EPigstyMetric::Overkill,Overkill);if(C.Periodic)Add(C.Source,EPigstyMetric::PeriodicDamage,Life);if(auto* Row=Rows.Find(C.Source)){StageTotals.FindOrAdd(FString::Printf(TEXT("%u/%d/%d"),C.Source,C.Tier,C.Branch)).ByStyle[int(C.Style)]+=Life;Row->Total.ByStyle[int(C.Style)]+=Life;Row->Waves.FindOrAdd(Wave).ByStyle[int(C.Style)]+=Life;}
    Add(C.Source,EPigstyMetric::Life,Life);Add(C.Source,EPigstyMetric::Shield,Shield);Add(C.Source,EPigstyMetric::Mechanic,Mechanic);Add(C.Source,EPigstyMetric::Hits,1);if(C.Critical)Add(C.Source,EPigstyMetric::Criticals,1);if(!E->IsAlive())Add(C.Source,EPigstyMetric::Kills,1);
    // Attribution estimates partition this hit; they never increase team damage.
    double Credit=Life;
    const float TotalAmp=E->DamageTakenBonus();
    const TPair<uint32,float> Effects[]={{E->VulnerableSource,E->Vulnerability},{E->BriarSource,E->BriarRemaining>0 ? E->BriarVulnerability : 0}};
    for(const auto& A:Effects)if(A.Key && A.Key!=C.Source && A.Value>0){const double V=Life*A.Value/(1+TotalAmp);Add(A.Key,EPigstyMetric::Amp,V);Add(A.Key,EPigstyMetric::VulnerabilityAmp,V);Credit-=V;}
    if(C.BuffSource && C.BuffSource!=C.Source){const double V=FMath::Max(0.,Credit)*(1-1/FMath::Max(1.f,C.DamageFactor*C.RateFactor));Add(C.BuffSource,EPigstyMetric::Amp,V);Add(C.BuffSource,EPigstyMetric::HasteAmp,V);Credit-=V;}
    Add(C.Source,EPigstyMetric::AttributedLife,FMath::Max(0.,Credit));
    if(Detailed && DetailBytes<100ull*1024*1024){auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("type"),TEXT("damage"));O->SetNumberField(TEXT("attack"),double(C.Attack));O->SetNumberField(TEXT("source"),C.Source);O->SetStringField(TEXT("target"),FString::Printf(TEXT("%d-%d"),E->SoulID,E->SpawnOrder));O->SetNumberField(TEXT("target_instance"),E->GetUniqueID());O->SetNumberField(TEXT("enemy_kind"),int(E->Kind));O->SetNumberField(TEXT("enemy_tier"),E->Tier);O->SetNumberField(TEXT("lane"),E->Lane);O->SetNumberField(TEXT("wave"),Wave);O->SetNumberField(TEXT("time"),Game->GetWorld()->GetTimeSeconds()-RunStart);O->SetNumberField(TEXT("battle_time"),BattleSeconds);O->SetNumberField(TEXT("source_tier"),C.Tier);O->SetNumberField(TEXT("source_branch"),C.Branch);O->SetNumberField(TEXT("source_invested"),C.Investment);O->SetNumberField(TEXT("requested"),Requested);O->SetNumberField(TEXT("life"),Life);O->SetNumberField(TEXT("shield"),Shield);O->SetNumberField(TEXT("mechanic"),Mechanic);O->SetNumberField(TEXT("overkill"),Overkill);O->SetNumberField(TEXT("style"),int(C.Style));O->SetBoolField(TEXT("critical"),C.Critical);O->SetBoolField(TEXT("periodic"),C.Periodic);FString S=JSON(O)+TEXT("\n");PendingEvents+=S;DetailBytes+=FTCHARToUTF8(*S).Length();}
    Number(E,Life,Shield,C.Style,C.Critical,C.Periodic);
}
void FPigstyCombatRecorder::Number(AActor* Target,float Life,float Shield,EPigstyHitStyle Style,bool Critical,bool Periodic)
{
    if(!ShowNumbers || !FApp::CanEverRender() || Life+Shield<=0)return;
    const double Now=Game->GetWorld()->GetTimeSeconds();Numbers.RemoveAll([Now](const FPigstyDamageNumber& N){return Now-N.Born>.65;});
    // Aggregate display only. Damage(), metrics and raw events still contain every tick.
    if(Periodic && !Critical)for(auto& N:Numbers)if(N.Periodic && N.Target==Target->GetUniqueID() && N.Style==Style && Now-N.Born<.4){N.Life+=Life;N.Shield+=Shield;++N.MergedTicks;return;}
    int Count=0,Oldest=INDEX_NONE,OldestPlain=INDEX_NONE;for(int I=0;I<Numbers.Num();++I)if(Numbers[I].Target==Target->GetUniqueID()){++Count;if(Oldest==INDEX_NONE || Numbers[I].Born<Numbers[Oldest].Born)Oldest=I;if(!Numbers[I].Critical && (OldestPlain==INDEX_NONE || Numbers[I].Born<Numbers[OldestPlain].Born))OldestPlain=I;}
    if(Count>=8){if(OldestPlain!=INDEX_NONE)Numbers.RemoveAt(OldestPlain);else if(Critical && Oldest!=INDEX_NONE)Numbers.RemoveAt(Oldest);else return;}
    if(Numbers.Num()>=128){int Drop=0;for(int I=0;I<Numbers.Num();++I)if(!Numbers[I].Critical){Drop=I;break;}Numbers.RemoveAt(Drop);}
    FPigstyDamageNumber N;N.Target=Target->GetUniqueID();N.Position=Target->GetActorLocation()+FVector(0,0,115);N.Born=Now;N.Life=Life;N.Shield=Shield;N.Style=Style;N.Critical=Critical;N.Periodic=Periodic;N.Serial=NumberSerial++;Numbers.Add(N);
}
void FPigstyCombatRecorder::Healing(UPigstyHealth* H,float Requested,float Actual,uint32 Source,FName Reason)
{
    if(!Cast<APigstyDefense>(H->GetOwner()))return;
    if(Reason==TEXT("Repair") || Reason==TEXT("Upgrade") || !Source){Event(Reason==TEXT("Repair") ? FName(TEXT("repair_heal")) : Reason,Source,Actual,H->GetOwner());return;}
    Add(Source,EPigstyMetric::HealRequested,Requested);Add(Source,EPigstyMetric::Heal,Actual);Add(Source,EPigstyMetric::Overheal,FMath::Max(0.f,Requested-Actual));if(Reason==TEXT("Nectar"))Add(Source,EPigstyMetric::NectarHeal,Actual);if(Reason==TEXT("Regen"))Add(Source,EPigstyMetric::RegenHeal,Actual);auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("reason"),Reason.ToString());O->SetNumberField(TEXT("requested"),Requested);O->SetNumberField(TEXT("actual"),Actual);O->SetNumberField(TEXT("amount"),Actual);O->SetNumberField(TEXT("x"),H->GetOwner()->GetActorLocation().X);O->SetNumberField(TEXT("y"),H->GetOwner()->GetActorLocation().Y);O->SetNumberField(TEXT("overheal"),FMath::Max(0.f,Requested-Actual));O->SetNumberField(TEXT("target"),H->GetOwner()->GetUniqueID());Detail(TEXT("heal"),Source,O);
}
void FPigstyCombatRecorder::DefenseDamage(UPigstyHealth* H,float Actual)
{
    if(auto* D=Cast<APigstyDefense>(H->GetOwner())){Number(D,Actual,0,EPigstyHitStyle::Incoming,false,H->bPeriodicDamage);const uint32 ID=Register(D);Add(ID,EPigstyMetric::Tanked,Actual);if(!H->IsAlive()){Rows.FindChecked(ID).Alive=false;Event(TEXT("destroyed"),ID,D->Investment,D);}}
}
void FPigstyCombatRecorder::Control(APigstyInvader* E,float Delta)
{
    if(!Started || !E || !E->IsAlive() || Delta<=0)return;
    if(E->FireExtinguished>4)Add(E->DouseSource,EPigstyMetric::Control,Delta);
    if(!E->bInContact && !E->bWallContact && E->KnockbackRemaining<=0 && E->SlowMultiplier<1){
        if(E->RootRemaining>0){Add(E->RootSource,EPigstyMetric::Control,Delta);return;}
        double Sum=0;for(const auto& S:E->Slows)if(S.Remaining>0)Sum+=-FMath::Loge(FMath::Max(.001f,S.Multiplier));
        if(Sum>0)for(const auto& S:E->Slows)if(S.Remaining>0)Add(S.TelemetrySource,EPigstyMetric::Control,Delta*(1-E->SlowMultiplier)*-FMath::Loge(FMath::Max(.001f,S.Multiplier))/Sum);
    }
    if(E->bWallContact && E->FatigueRate()<1 && !E->FatigueStacks.IsEmpty())for(const auto& S:E->FatigueStacks)Add(S.Source,EPigstyMetric::Control,Delta*(1-E->FatigueRate())/E->FatigueStacks.Num());
}
FPigstyCombatTotals FPigstyCombatRecorder::Team(bool W) const {FPigstyCombatTotals T;for(const auto& P:Rows){const auto* R=W ? P.Value.Waves.Find(Wave) : &P.Value.Total;if(R)for(int I=0;I<int(EPigstyMetric::Count);++I)T.Values[I]+=R->Values[I];if(R)for(int I=0;I<9;++I)T.ByStyle[I]+=R->ByStyle[I];}return T;}
double FPigstyCombatRecorder::Score(const FPigstyCombatTotals& R,const FPigstyCombatTotals& T,int Mode) const
{
    if(Mode==1)return R.Get(EPigstyMetric::Life)+R.Get(EPigstyMetric::Shield);
    const double Weights[]={40,5,5,15,15,10,5,5};double Sum=0,Available=0;
    for(int I=Mode==2 ? 3 : 0;I<8;++I){const double Den=Category(T,I);if(Den>.00001){Available+=Weights[I];Sum+=Weights[I]*Category(R,I)/Den;}}
    return Available>0 ? Sum/Available*100 : 0;
}
TPair<double,double> FPigstyCombatRecorder::ScoreParts(const FPigstyCombatTotals& R,const FPigstyCombatTotals& T,int Mode) const
{
    if(Mode==1)return {Score(R,T,Mode),0};if(Mode==2)return {0,Score(R,T,Mode)};
    const double Weights[]={40,5,5,15,15,10,5,5};double Output=0,Support=0,Available=0;
    for(int I=0;I<8;++I){const double Den=Category(T,I);if(Den>.00001){Available+=Weights[I];(I<3 ? Output : Support)+=Weights[I]*Category(R,I)/Den;}}
    return Available>0 ? TPair<double,double>(Output/Available*100,Support/Available*100) : TPair<double,double>(0,0);
}
TArray<FPigstyCombatRow> FPigstyCombatRecorder::Ranking(bool W,int Mode,bool Group) const
{
    TArray<FPigstyCombatRow> Out;for(const auto& P:Rows){auto R=P.Value;if(W){const auto* V=R.Waves.Find(Wave);R.Total=V ? *V : FPigstyCombatTotals();}if(Group){auto* Existing=Out.FindByPredicate([&](const FPigstyCombatRow& X){return X.Kind==R.Kind;});if(Existing){for(int I=0;I<int(EPigstyMetric::Count);++I)Existing->Total.Values[I]+=R.Total.Values[I];for(int I=0;I<9;++I)Existing->Total.ByStyle[I]+=R.Total.ByStyle[I];Existing->Investment+=R.Investment;continue;}}Out.Add(R);}
    const auto T=Team(W);Out.StableSort([&](const FPigstyCombatRow& A,const FPigstyCombatRow& B){const double X=Score(A.Total,T,Mode),Y=Score(B.Total,T,Mode);return X==Y ? A.ID<B.ID : X>Y;});return Out;
}
double FPigstyCombatRecorder::Elapsed(bool W)const{return W ? WaveSeconds : BattleSeconds;}
void FPigstyCombatRecorder::Tick(float Delta)
{
    if(!Enabled || !Started || Game->GetWorld()->IsPaused())return;
    if(Game->State()->Wave!=Wave){if(Wave>0)WaveEnded();Wave=Game->State()->Wave;WaveSeconds=0;}
    if(Game->State()->Phase==EPigstyPhase::WaveActive){BattleSeconds+=Delta;WaveSeconds+=Delta;}
    SampleClock-=Delta;FlushClock-=Delta;if(SampleClock<=0){SampleClock=1;Sample();}if(FlushClock<=0){FlushClock=2;Flush();}
}
void FPigstyCombatRecorder::Sample()
{
    double Assets=0,Low=0,Lost=0;for(auto& P:Rows){auto& R=P.Value;if(!R.Alive && !R.Sold)Lost+=R.Investment;}
    for(APigstyDefense* D:Game->Defenses)if(D){Register(D);Assets+=D->Investment;if(D->Health->IsAlive() && D->Health->Current/D->Health->Maximum<.25f)Low+=D->Investment;}
    double Near=0;for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive() && Game->Routes.IsValidIndex(E->Lane) && Game->Routes[E->Lane]->Length()-E->Progress<700)Near+=E->IsBoss() ? 4 : 1;
    const double Sty=Game->Sty ? Game->Sty->Health->Current : 0;
    const double StyLoss=FMath::Max(0.,LastSty-Sty);LastSty=Sty;
    const double Pressure=Game->State()->Phase!=EPigstyPhase::WaveActive ? 0 : 100*(.30*FMath::Clamp(StyLoss/20.,0.,1.)+.25*FMath::Clamp((Lost-LastLoss)/FMath::Max(30.,Assets*.15),0.,1.)+.20*FMath::Clamp(Low/FMath::Max(1.,Assets),0.,1.)+.15*FMath::Clamp(Near/6.,0.,1.)+.10*FMath::Clamp(LastRepair/FMath::Max(10.,Assets*.05),0.,1.));LastLoss=Lost;LastRepair=0;
    auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("time"),Game->GetWorld()->GetTimeSeconds()-RunStart);O->SetNumberField(TEXT("battle_time"),BattleSeconds);O->SetNumberField(TEXT("wave"),Wave);O->SetStringField(TEXT("phase"),UEnum::GetValueAsString(Game->State()->Phase));O->SetNumberField(TEXT("sty_health"),Sty);O->SetNumberField(TEXT("sty_loss"),StyLoss);O->SetNumberField(TEXT("corn"),Game->State()->Corn);O->SetNumberField(TEXT("asset_value"),Assets);O->SetNumberField(TEXT("loss_value"),Lost);O->SetNumberField(TEXT("low_health_value"),Low);O->SetNumberField(TEXT("near_sty_threat"),Near);O->SetNumberField(TEXT("pressure"),Pressure);const auto TeamNow=Team(false);const double Incoming=TeamNow.Get(EPigstyMetric::Tanked),Healing=TeamNow.Get(EPigstyMetric::Heal);
    O->SetNumberField(TEXT("sty_fraction"),Game->Sty ? Sty/Game->Sty->Health->Maximum : 0);O->SetNumberField(TEXT("incoming_since_sample"),FMath::Max(0.,Incoming-LastIncoming));O->SetNumberField(TEXT("healing_since_sample"),FMath::Max(0.,Healing-LastHealing));LastIncoming=Incoming;LastHealing=Healing;
    if(auto* PC=Game->Pig ? Cast<APigstyController>(Game->Pig->GetController()) : nullptr)if(auto* D=PC->SelectedDefense.Get()){
        const int Next=D->Level+1;const int Price=D->Level==1 ? D->Spec().StagePrice(2,0) : D->Level==2 ? FMath::Min(D->Spec().StagePrice(3,1),D->Spec().StagePrice(3,2)) : D->EvolutionPrice();
        const bool Unlocked=D->Level==2 ? Game->SpecialtyUnlocked(D->Kind) : Next<=D->Spec().MaximumTier() && Game->UnlockedLevel()>=D->Spec().StageUnlock(Next,D->Branch);
        const bool Far=FVector::DistSquared2D(Game->Pig->GetActorLocation(),D->GetActorLocation())>FMath::Square(Game->Balance->BuildRange);
        O->SetNumberField(TEXT("selected_tower"),Register(D));O->SetNumberField(TEXT("selected_upgrade_cost"),Price);O->SetStringField(TEXT("selected_upgrade_blocker"),Price<=0 ? TEXT("maximum") : !Unlocked ? TEXT("unlock") : Far ? TEXT("range") : Game->State()->Corn<Price ? TEXT("corn") : TEXT("none"));
    }
    int Dangerous=0,Bosses=0;double BossHP=0;TArray<TSharedPtr<FJsonValue>> Mechanisms;for(APigstyInvader* E:Game->Invaders)if(E && E->IsAlive()){if(E->Tier>=4)++Dangerous;if(E->IsBoss()){++Bosses;BossHP+=E->Health->Current;auto B=MakeShared<FJsonObject>();B->SetNumberField(TEXT("id"),E->GetUniqueID());B->SetNumberField(TEXT("kind"),int(E->Kind));B->SetNumberField(TEXT("health"),E->Health->Current);B->SetNumberField(TEXT("holy"),E->HolyDurability);B->SetNumberField(TEXT("revival_charge"),E->ReviveCharge);B->SetNumberField(TEXT("weak"),E->WeakRemaining);Mechanisms.Add(MakeShared<FJsonValueObject>(B));}}
    O->SetNumberField(TEXT("dangerous_alive"),Dangerous);O->SetNumberField(TEXT("bosses_alive"),Bosses);O->SetNumberField(TEXT("boss_health_remaining"),BossHP);O->SetArrayField(TEXT("boss_states"),Mechanisms);O->SetObjectField(TEXT("totals"),TotalsJSON(TeamNow));Timeline.Add(MakeShared<FJsonValueObject>(O));
    if(Timeline.Num()>14400)Timeline.RemoveAt(0,Timeline.Num()-14400);
}
void FPigstyCombatRecorder::WaveEnded()
{
    if(!Started || Wave<=0)return;auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("wave"),Wave);O->SetNumberField(TEXT("duration"),WaveSeconds);O->SetObjectField(TEXT("totals"),TotalsJSON(Team(true)));O->SetNumberField(TEXT("sty_health"),Game->Sty->Health->Current);O->SetNumberField(TEXT("corn"),Game->State()->Corn);WaveRows.RemoveAll([&](const TSharedPtr<FJsonValue>& V){return V->AsObject()->GetIntegerField(TEXT("wave"))==Wave;});WaveRows.Add(MakeShared<FJsonValueObject>(O));
}
TSharedRef<FJsonObject> FPigstyCombatRecorder::Summary()const
{
    auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("schema"),TEXT("pigsty.playtest.v1"));O->SetStringField(TEXT("balance_version"),Game->Balance->CandidateVersion.IsEmpty() ? TEXT("production") : Game->Balance->CandidateVersion);O->SetStringField(TEXT("build_sha1"),BuildFingerprint);O->SetStringField(TEXT("balance_loaded_stats_sha1"),BalanceFingerprint);O->SetStringField(TEXT("engine"),FEngineVersion::Current().ToString());O->SetNumberField(TEXT("corn_income"),CornIncome);O->SetNumberField(TEXT("corn_spent"),CornSpent);O->SetNumberField(TEXT("repair_spent"),RepairSpent);O->SetStringField(TEXT("scoring"),TEXT("contribution-share-v1"));O->SetBoolField(TEXT("diagnostic"),Game->bSmoke);O->SetStringField(TEXT("scenario"),Game->SmokeScenario);O->SetBoolField(TEXT("test_slot"),Game->ActiveSaveSlot()==2);O->SetStringField(TEXT("scope"),TEXT("Local observed combat; contribution score is not intrinsic tower strength. Amplification and haste attribution are estimates."));O->SetNumberField(TEXT("level"),Game->State()->CurrentLevel);O->SetNumberField(TEXT("map"),Game->LevelSpec().MapIndex);O->SetNumberField(TEXT("save_slot"),Game->ActiveSaveSlot()+1);O->SetNumberField(TEXT("battle_seconds"),BattleSeconds);O->SetNumberField(TEXT("damage_events"),double(DamageEvents));O->SetNumberField(TEXT("unknown_damage_events"),double(UnknownDamageEvents));O->SetBoolField(TEXT("detailed"),Detailed);O->SetBoolField(TEXT("detail_truncated"),DetailBytes>=100ull*1024*1024);O->SetObjectField(TEXT("totals"),TotalsJSON(Team(false)));O->SetArrayField(TEXT("timeline"),Timeline);O->SetArrayField(TEXT("stages"),Stages);O->SetArrayField(TEXT("waves"),WaveRows);
    TArray<TSharedPtr<FJsonValue>> R;for(const auto& X:Rows){const auto& V=X.Value;auto J=MakeShared<FJsonObject>();J->SetNumberField(TEXT("id"),V.ID);J->SetNumberField(TEXT("kind"),V.Kind);J->SetNumberField(TEXT("tier"),V.Tier);J->SetNumberField(TEXT("branch"),V.Branch);J->SetNumberField(TEXT("invested"),V.Investment);J->SetBoolField(TEXT("alive"),V.Alive);J->SetBoolField(TEXT("sold"),V.Sold);J->SetObjectField(TEXT("totals"),TotalsJSON(V.Total));R.Add(MakeShared<FJsonValueObject>(J));}O->SetArrayField(TEXT("towers"),R);TArray<TSharedPtr<FJsonValue>> ST;for(const auto& P:StageTotals){auto V=MakeShared<FJsonObject>();V->SetStringField(TEXT("key"),P.Key);V->SetObjectField(TEXT("totals"),TotalsJSON(P.Value));ST.Add(MakeShared<FJsonValueObject>(V));}O->SetArrayField(TEXT("stage_totals"),ST);O->SetStringField(TEXT("telemetry_revision"),TEXT("boss20-1"));O->SetNumberField(TEXT("dome_durability_spent"),Game->DomeSpentTotal);O->SetNumberField(TEXT("dome_damage_prevented"),Game->DomeProtectedTotal);O->SetNumberField(TEXT("dome_breaker_bonus"),Game->DomeBonusTotal);
    auto Opening=MakeShared<FJsonObject>();TArray<TSharedPtr<FJsonValue>> FirstBuilds;bool FirstSpecialty=false;
    for(const auto& V:Stages){auto S=V->AsObject();if(S->GetStringField(TEXT("action"))==TEXT("build") && FirstBuilds.Num()<3)FirstBuilds.Add(V);if(!FirstSpecialty && S->GetIntegerField(TEXT("tier"))>=3){Opening->SetObjectField(TEXT("first_specialty"),S);FirstSpecialty=true;}}
    for(const auto& V:Timeline){const auto T=V->AsObject();if(T->GetNumberField(TEXT("pressure"))>=15 || T->GetNumberField(TEXT("incoming_since_sample"))>0 || T->GetNumberField(TEXT("sty_loss"))>0){Opening->SetNumberField(TEXT("first_pressure_time"),T->GetNumberField(TEXT("battle_time")));Opening->SetNumberField(TEXT("first_pressure_wave"),T->GetNumberField(TEXT("wave")));break;}}
    Opening->SetArrayField(TEXT("first_three_builds"),FirstBuilds);O->SetObjectField(TEXT("opening"),Opening);
    O->SetStringField(TEXT("map_hash"),MapFingerprint);O->SetStringField(TEXT("map_revision"),Game->MapSpec().Revision);if(MapSnapshot)O->SetObjectField(TEXT("map_snapshot"),MapSnapshot);
    const auto Phase=Game->State()->Phase;O->SetStringField(TEXT("end_reason"),Phase==EPigstyPhase::Won ? TEXT("won") : Phase==EPigstyPhase::Lost ? TEXT("lost") : Finalized ? TEXT("quit") : TEXT("in_progress"));
    auto Goal=MakeShared<FJsonObject>();Goal->SetNumberField(TEXT("kind"),Game->FieldObjectiveKind());Goal->SetNumberField(TEXT("choice"),Game->FieldChoice);Goal->SetNumberField(TEXT("kills"),Game->FieldKills);Goal->SetNumberField(TEXT("reward"),Game->FieldReward);O->SetObjectField(TEXT("field_objective"),Goal);return O;
}
void FPigstyCombatRecorder::Flush(bool Final)
{
    if(!Started || Directory.IsEmpty() || WriteFailed)return;if(Final){Finalized=true;WaveEnded();Sample();}
    if(FileTask){if(!Final && !FileTask->IsReady())return;if(!FileTask->Get()){WriteFailed=true;UE_LOG(LogTemp,Warning,TEXT("PIGSTY_STATS local export failed; live data retained"));return;}FileTask.Reset();}
    const FString Path=Directory,Events=MoveTemp(PendingEvents),Snapshot=JSON(Summary());PendingEvents.Empty();
    FileTask=MakeUnique<TFuture<bool>>(Async(EAsyncExecution::ThreadPool,[Path,Events,Snapshot](){bool OK=true;if(!Events.IsEmpty())OK=FFileHelper::SaveStringToFile(Events,*(Path/TEXT("events.jsonl")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);const FString Temp=Path/TEXT("run.tmp.json");OK&=FFileHelper::SaveStringToFile(Snapshot,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);if(OK)OK=IFileManager::Get().Move(*(Path/TEXT("run.json")),*Temp,true,true);return OK;}));
    if(Final){if(!FileTask->Get())WriteFailed=true;FileTask.Reset();}
}

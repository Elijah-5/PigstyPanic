#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "PigstyTypes.h"

class APigstyGameMode;
class APigstyDefense;
class APigstyInvader;
class UPigstyHealth;
class FJsonObject;
class FJsonValue;

enum class EPigstyHitStyle : uint8 { Normal, Beam, Blast, Nuclear, Poison, Queen, Thorns, Reflect, Incoming };
struct FPigstyCombatContext
{
    uint32 Source=0,BuffSource=0;
    int Tier=0,Branch=0,Investment=0;
    float DamageFactor=1,RateFactor=1;
    uint64 Attack=0;
    EPigstyHitStyle Style=EPigstyHitStyle::Normal;
    bool Critical=false,Periodic=false;
    bool DomeResolved=false;
    float DomeLifeFraction=1,DomeSpent=0;
};
enum class EPigstyMetric : uint8 { Life, Shield, Mechanic, Amp, AntiHeal, Heal, HealRequested, Tanked, Blocked, GuardCost, Control, Corn, Kills, Hits, Criticals, AttributedLife, RequestedDamage, Overkill, PeriodicDamage, Overheal, NectarHeal, RegenHeal, VulnerabilityAmp, HasteAmp, Shots, BurnPrevented, NectarSaves, Count };
struct FPigstyCombatTotals
{
    double Values[int(EPigstyMetric::Count)]={};
    double ByStyle[9]={};
    double Get(EPigstyMetric M) const {return Values[int(M)];}
    void Add(EPigstyMetric M,double V){if(FMath::IsFinite(V))Values[int(M)]+=V;}
};
struct FPigstyCombatRow
{
    uint32 ID=0;int Kind=0,Tier=1,Branch=0,Investment=0;
    FIntPoint Cell=FIntPoint::ZeroValue;
    bool Alive=true,Sold=false;
    FPigstyCombatTotals Total;
    TMap<int,FPigstyCombatTotals> Waves;
};
struct FPigstyDamageNumber
{
    FVector Position;uint32 Target=0;double Born=0;
    float Life=0,Shield=0;EPigstyHitStyle Style=EPigstyHitStyle::Normal;
    bool Critical=false,Periodic=false;uint32 Serial=0;int32 MergedTicks=1;
};

// Owned by one game mode. Stable numeric source IDs outlive sold/destroyed actors.
class PIGSTYGAMEPLAY_API FPigstyCombatRecorder
{
public:
    explicit FPigstyCombatRecorder(APigstyGameMode* InGame);
    ~FPigstyCombatRecorder();
    void Start();void Tick(float Delta);void Flush(bool Final=false);
    uint32 Register(APigstyDefense* Tower);
    FPigstyCombatContext Context(APigstyDefense* Tower,EPigstyHitStyle Style=EPigstyHitStyle::Normal);
    void Add(uint32 Source,EPigstyMetric Metric,double Value);
    void Damage(APigstyInvader* Target,const FPigstyCombatContext& Context,float Requested,float Life,float Shield,int Mechanic,float Overkill);
    void Healing(UPigstyHealth* Target,float Requested,float Actual,uint32 Source,FName Reason);
    void DefenseDamage(UPigstyHealth* Target,float Actual);
    void Control(APigstyInvader* Target,float Delta);
    void Event(FName Type,uint32 Source=0,double Amount=0,AActor* Target=nullptr);
    void Stage(APigstyDefense* Tower,FName Action);
    void Detail(FName Type,uint32 Source,const TSharedRef<FJsonObject>& Fields);
    void Rejected(FName Action,const FString& Reason,FIntPoint Cell,APigstyDefense* Target=nullptr);
    void WaveEnded();
    TArray<FPigstyCombatRow> Ranking(bool ThisWave,int Mode,bool GroupKinds=false) const;
    double Score(const FPigstyCombatTotals& Row,const FPigstyCombatTotals& Team,int Mode) const;
    TPair<double,double> ScoreParts(const FPigstyCombatTotals& Row,const FPigstyCombatTotals& Team,int Mode) const;
    FPigstyCombatTotals Team(bool ThisWave) const;
    double Elapsed(bool ThisWave) const;
    TSharedRef<FJsonObject> Summary() const;
    APigstyGameMode* Game=nullptr;
    TMap<uint32,FPigstyCombatRow> Rows;
    TArray<FPigstyDamageNumber> Numbers;
    bool Enabled=true,Started=false,ShowNumbers=true,Detailed=false,WriteFailed=false;
    FString Directory,BuildFingerprint,BalanceFingerprint,MapFingerprint;
    TSharedPtr<FJsonObject> MapSnapshot;
    double CornIncome=0,CornSpent=0,RepairSpent=0;
    const TArray<TSharedPtr<FJsonValue>>& Samples() const {return Timeline;}
    double BattleSeconds=0,WaveSeconds=0;
    int Wave=0;
    uint64 DamageEvents=0,UnknownDamageEvents=0,DetailBytes=0;
private:
    uint32 NextID=1,NumberSerial=0;
    TUniquePtr<TFuture<bool>> FileTask;
    void Number(AActor* Target,float Life,float Shield,EPigstyHitStyle Style,bool Critical=false,bool Periodic=false);
    TMap<TWeakObjectPtr<APigstyDefense>,uint32> IDs;
    TArray<TSharedPtr<FJsonValue>> Timeline,Stages,WaveRows;
    TMap<FString,FPigstyCombatTotals> StageTotals;
    const FPigstyCombatContext* ActiveDamageContext=nullptr;
    double LastIncoming=0,LastHealing=0;
    FString PendingEvents;
    float SampleClock=0,FlushClock=0;
    bool Finalized=false;
    TMap<FString,double> LastRejected;
    double LastSty=0,LastLoss=0,LastRepair=0,RunStart=0;
    int LastCorn=0;
    void Sample();
};

namespace PigstyTelemetry
{
    PIGSTYGAMEPLAY_API FPigstyCombatRecorder* Get(const UObject* Object);
    PIGSTYGAMEPLAY_API FPigstyCombatContext Context(APigstyDefense* Tower,EPigstyHitStyle Style=EPigstyHitStyle::Normal);
}

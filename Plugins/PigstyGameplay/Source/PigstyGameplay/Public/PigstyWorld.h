#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "PigstyTypes.h"
#include "PigstyTelemetry.h"
#include "PigstyWorld.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class USplineComponent;
class UAudioComponent;
class UBoxComponent;
class UMaterialInstanceDynamic;
class APigstyPlayer;
class APigstyGameMode;
class APigstyDefense;
class APigstyInvader;
class APigstyAbyssPortal;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPigstyHealthChanged, float, Current, float, Maximum);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPigstyDepleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPigstyCornChanged, int32, Corn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPigstyPhaseChanged, EPigstyPhase, Phase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPigstyWaveCleared, int32, Wave);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPigstyPatchHarvested, APigstyDefense*, Patch, int32, Amount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPigstyHarvestSettled, int32, Harvest, int32, Reward);

enum class EPigstyFieldTaskState:uint8 { Hidden,Waiting,Active,Completed,Ended };
struct FPigstyFieldTaskView
{
    EPigstyFieldTaskState State=EPigstyFieldTaskState::Hidden;
    int32 Kind=0,Progress=0,Goal=0,Reward=0,NextReward=0,Site=INDEX_NONE;
    float Remaining=-1;
    FString Title,Action,Timing,Rules,NoticeKey;
};

struct FPigstyHiveRegen {float Rate=0,Remaining=0;uint32 Source=0;};

UCLASS(ClassGroup=(Pigsty), meta=(BlueprintSpawnableComponent))
class PIGSTYGAMEPLAY_API UPigstyHealth : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly) float Current = 1;
    UPROPERTY(BlueprintReadOnly) float Maximum = 1;
    float GuardedUntil=0;
    UPROPERTY(BlueprintAssignable) FPigstyHealthChanged OnChanged;
    UPROPERTY(BlueprintAssignable) FPigstyDepleted OnDepleted;
    bool bPeriodicDamage=false;
    UFUNCTION(BlueprintCallable) void Initialize(float Value);
    UFUNCTION(BlueprintCallable) void ApplyDamage(float Amount);
    UFUNCTION(BlueprintCallable) float Heal(float Amount);
    float HealFrom(float Amount,uint32 Source,FName Reason=TEXT("Passive"));
    UFUNCTION(BlueprintCallable) void UpgradeMaximum(float Value);
    bool IsAlive() const { return Current>0; }
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly) EPigstyPhase Phase = EPigstyPhase::Menu;
    UPROPERTY(BlueprintReadOnly) int32 Corn = 200;
    UPROPERTY(BlueprintReadOnly) int32 Wave = 0;
    UPROPERTY(BlueprintReadOnly) int32 CurrentLevel=1;
    UPROPERTY(BlueprintReadOnly) int32 RemainingToSpawn = 0;
    UPROPERTY(BlueprintReadOnly) int32 LivingInvaders = 0;
    UPROPERTY(BlueprintReadOnly) int32 Defeated = 0;
    UPROPERTY(BlueprintAssignable) FPigstyCornChanged OnCornChanged;
    UPROPERTY(BlueprintAssignable) FPigstyPhaseChanged OnPhaseChanged;
    UPROPERTY(BlueprintAssignable) FPigstyWaveCleared OnWaveCleared;
    UPROPERTY(BlueprintAssignable) FPigstyPatchHarvested OnPatchHarvested;
    UPROPERTY(BlueprintAssignable) FPigstyHarvestSettled OnHarvestSettled;
    UPROPERTY(BlueprintReadOnly) int32 LastHarvest = 0;
    UPROPERTY(BlueprintReadOnly) int32 LastWaveReward = 0;
    UFUNCTION(BlueprintCallable) bool TrySpendCorn(int32 Amount);
    void AddCorn(int32 Amount);
    void SetPhase(EPigstyPhase Value);
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyRoute : public AActor
{
    GENERATED_BODY()
public:
    APigstyRoute();
    UPROPERTY(VisibleAnywhere) TObjectPtr<USplineComponent> Spline;
    UPROPERTY(BlueprintReadOnly) int32 Lane = 0;
    TArray<FIntPoint> Cells;
    TSet<FIntPoint> RoadCells;
    TArray<FVector> PrimaryCorners,SecondaryCorners;
    int32 WidthCells=1;
    int32 ColumnCount() const {return WidthCells*3;}
    int32 BandForCell(FIntPoint Cell,float CellSize) const;
    FVector BandPosition(float Distance,int32 Band) const;
    void Configure(int32 InLane, float CellSize,const TArray<FIntPoint>& Corners={},int32 Width=1);
    float NearestProgress(FVector P) const;
    float NearestBandProgress(FVector P,int32 Band) const;
    float Length() const;
    FVector Position(float Distance) const;
    FVector ColumnPosition(float Distance,int32 Column) const;
    bool IsBend(float Distance) const;
    float DistanceForCell(FIntPoint Cell) const;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyGrid : public AActor
{
    GENERATED_BODY()
public:
    APigstyGrid();
    void Configure(APigstyGameMode* InGame);
    UFUNCTION(BlueprintPure) EFarmCellKind CellKind(FIntPoint Cell) const;
    UFUNCTION(BlueprintPure) APigstyDefense* DefenseAt(FIntPoint Cell) const;
    FString ValidatePlacement(EDefenseKind Kind, FIntPoint Cell, FVector Builder) const;
    UFUNCTION(BlueprintCallable) APigstyDefense* TryBuild(EDefenseKind Kind, FIntPoint Cell, FVector Builder, FString& Error);
    void Release(FIntPoint Cell, APigstyDefense* Defense);
    void ShowPreview(bool Show, FIntPoint Cell, bool Valid, float Range);
    TMap<FIntPoint, int32> RoadLanes;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Preview;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GridLines;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ReservedMarks;
    TMap<FIntPoint, TWeakObjectPtr<APigstyDefense>> Occupants;
    float Size = 200;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstySty : public AActor
{
    GENERATED_BODY()
public:
    APigstySty();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UPigstyHealth> Health;
    void Configure(APigstyGameMode* Game);
};

struct FPigstyHolyControl { TWeakObjectPtr<APigstyInvader> Source; float Remaining=0; bool Paralysis=false; };

UCLASS()
class PIGSTYGAMEPLAY_API APigstyDefense : public AActor
{
    GENERATED_BODY()
    friend struct FPigstyBalanceAudit;
public:
    APigstyDefense();
    virtual void Tick(float Delta) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UPigstyHealth> Health;
    UPROPERTY(BlueprintReadOnly) EDefenseKind Kind = EDefenseKind::CornPatch;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UBoxComponent> SelectionBounds;
    UPROPERTY(BlueprintReadOnly) FIntPoint Cell;
    UPROPERTY(BlueprintReadOnly) int32 Level = 1;
    UPROPERTY(BlueprintReadOnly) int32 Branch=0;
    UPROPERTY(BlueprintReadOnly) int32 Investment=0;
    UPROPERTY(BlueprintReadOnly) EPigstyPriority Priority=EPigstyPriority::First;
    UPROPERTY(BlueprintReadOnly) int32 Lane = INDEX_NONE;
    UPROPERTY(BlueprintReadOnly) float RouteDistance = 0;
    void Configure(APigstyGameMode* InGame, EDefenseKind InKind, FIntPoint InCell);
    UFUNCTION(BlueprintCallable) bool TryUpgrade(FVector Builder, FString& Error);
    UFUNCTION(BlueprintCallable) bool Repair(FVector Builder,FString& Error);
    int32 RepairCost() const;
    void UpdateRepair(float Delta);
    bool HolyImmune() const {return Kind==EDefenseKind::Beehive && Level>=3 && Branch==1;}
    bool IsAttackTower() const {return Kind==EDefenseKind::CornLauncher || Kind==EDefenseKind::PumpkinMortar || (Kind==EDefenseKind::Beehive && !HolyImmune());}
    TArray<FPigstyHolyControl> HolyControls;
    TArray<FVector2D> RecentOutput;
    float HolyImmunity=0;
    void UpdateHolyControl(float Delta);
    bool HasHolyControl(bool HardOnly=false) const;
    bool CleanseHoly(APigstyDefense* Source);
    void ApplyHolyControl(APigstyInvader* Source,bool Hard);
    float RecentDPS() const;
    float HealAmountFor(const APigstyDefense* Target,bool Nectar=false) const;

    void ApplyBurn(float DPS,float Duration);
    void UpdateBurn(float Delta);
    void UpdateHiveRegen(float Delta);
    void BeginHiveRegen(float Amount,APigstyDefense* Source);
    float HiveRegenRemaining=0,HiveRegenRate=0,HiveRegenFXClock=0;
    TArray<FPigstyHiveRegen> HiveRegenEffects;
    TWeakObjectPtr<APigstyDefense> HiveRegenSource;
    uint32 HiveRegenSourceID=0;
    void UpdateScarecrow(float Delta);
    float TauntClock=.5f,InterceptCooldown=0,GuardFeedbackRemaining=0;
    int32 GuardFeedback=0;
    bool SpendGuardDurability(float Cost);
    int32 ResolveGuardProjectile(float Damage,bool CanReflect);
    void RewardReflection();
    float FriendlyHealingFactor() const {return Kind!=EDefenseKind::Scarecrow ? 1.f : Level==4 && Branch==1 ? .5f : .25f;}
    int32 GuardRollCount=0,GuardBlockCount=0;
    TWeakObjectPtr<AActor> LastGuardedTarget;
    float MudActionUntil=0;
    int32 MudAction=0;
    TWeakObjectPtr<APigstyInvader> MudJetTarget;
    UPROPERTY(BlueprintReadOnly) float BurnRemaining=0;
    UPROPERTY(BlueprintReadOnly) float BurnDPS=0;
    float BurnFXClock=0;
    bool bMudPrefersOil=false;
    float MudJetClock=0;
    void UpdateMudJet(float Delta);
    void GrantMudCoat();
    float MudCoatRemaining=0,MudCoatCooldown=0;
    uint32 MudCoatSource=0,BurnPreventedSource=0;
    float BurnPreventedDPS=0;
    TArray<FVector2D> RecentDamage;
    float PredictedSurvival() const;
    UPROPERTY(BlueprintReadOnly) float RepairCooldown=0;
    int32 StylePartCount() const {return TierParts.Num();}
    void RefreshStyle();
    void ApplyEvolutionStyle();
    void UpdateEvolutionVisuals(float Delta);
    float EvolutionFXClock=0,EvolutionHitFXClock=0;
    void RefreshHealingChargeVisuals(float Delta=0);
    FVector HealingBottleOrigin(int32 Index) const;
    bool Evolve(FVector Builder,FString& Error);
    bool RollNuclearShell(); // Compatibility for the original tier-four smoke scenario.
    EPigstyWarheadKind RollWarhead();
    static EPigstyWarheadKind ClassifyWarhead(float Roll,const FDefenseStats& Stats);
    bool IsBeam() const {return Kind==EDefenseKind::CornLauncher && Level>=4 && Branch==1;}
    bool CanManualTarget() const {return Kind==EDefenseKind::Beehive || IsBeam();}
    int32 BeamLayer() const;
    float BeamOutput(int32 Layer) const;
    void UpdateBeam(float Delta);
    void RefreshBeamChain();
    void StopBeam();
    void DrawBeam();
    void SelectPriority(EPigstyPriority Value);
    void SetFocus(APigstyInvader* Target);
    void UpdateCornBurst(float Delta);
    void FireCornKernel(APigstyInvader* Target,float Damage,int32 Barrel);
    TWeakObjectPtr<APigstyInvader> BeamTarget;
    TArray<TWeakObjectPtr<APigstyInvader>> BeamChain;
    double BeamAge=0,BeamPacketClock=0;
    int32 BeamPackets=0,LastBeamLayer=0;
    float BeamSoundClock=0;
    int32 BurstRemaining=0,BurstIndex=0;
    float BurstClock=0,BurstDamage=0;
    TWeakObjectPtr<APigstyInvader> BurstTarget;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BeamMeshes;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> BeamMaterials;
    UPROPERTY() TObjectPtr<UAudioComponent> BeamAudio;
    int32 EvolutionPrice() const {return Level==3 ? Spec().EvolutionPrice(Branch) : Level==4 ? Spec().AscensionPrice(Branch) : 0;}
    int32 EvolutionUnlock() const {return Spec().StageUnlock(Level+1,Branch);}
    float RepelCooldown=0;
    float RecentDamageRemaining=0;
    void ReceiveMeleeHit(APigstyInvader* Attacker,float Damage,bool BasicAttack=true);
    void RepelAttackers();
    void ApplyRage(float Duration=6,float RateBonus=.8f,uint32 Source=0);
    float DamageFactor() const {return RageRemaining>0 ? 1+RageDamageBonus : 1.f;}
    float RateFactor() const {return (RageRemaining>0 ? 1+RageRateBonus : 1.f)*(HasHolyControl() ? .5f : 1.f);}
    UPROPERTY(BlueprintReadOnly) float RageRemaining=0;
    float RageRateBonus=.8f;
    float RageDamageBonus=.35f;
    void ApplyRateSupport(float Duration,float RateBonus,uint32 Source);
    uint32 RageSource=0;
    UPROPERTY(BlueprintReadOnly) float RoyalChargeRemaining=0;
    UPROPERTY(BlueprintReadOnly) int32 HealingCharges=0;
    UPROPERTY(BlueprintReadOnly) int32 NectarCharges=0;
    float NectarClock=0,NectarLockUntil=0,ReflectionRefundPool=0,ReflectionHealCooldown=0;
    void UpdateCandidateSupport(float Delta);
    void ResetSupportAfterUpgrade(bool Evolution=false);
    UPROPERTY() TWeakObjectPtr<APigstyInvader> FocusTarget;
    UPROPERTY() TWeakObjectPtr<class APigstyBee> ActiveQueen;
    UPROPERTY(BlueprintReadOnly) int32 SiegeCount=0;
    UPROPERTY(BlueprintReadOnly) int32 ActiveMeleeCount=0;
    bool Specialize(int32 Choice,FVector Builder,FString& Error);
    bool Sell(FString& Error);
    FDefenseStats Stats() const {return Spec().Stats(Level,Branch);}
    int32 Production() const;
    float ProductionProgress=0;
    float NextProduction() const {return (1-ProductionProgress)*Stats().ProductionInterval;}
    UPROPERTY() TWeakObjectPtr<class APigstyCorn> HarvestPile;
    void UpdateProduction(float Delta);
    void UpdateHealing(float Delta);
    void RefreshGrowth();
    float Range() const;
    bool IsBarricade() const { return Kind==EDefenseKind::HayBarricade; }
    const FDefenseSpec& Spec() const;
    void HarvestPulse() { HarvestKick=1; }
    UFUNCTION() void Died();
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<USceneComponent> Turret;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> MovingMesh;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> UpgradeParts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TierParts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> HealingVials;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ChargedVialMaterial;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LotusRack;
    int32 VisibleNectarCharges=INDEX_NONE;
    int32 VisibleHealingCharges=INDEX_NONE,HealingVialPulseSlot=INDEX_NONE;
    float HealingVialPulseRemaining=0;
    float RepairFXClock=0, SupportClock=6, VortexClock=9, QueenClock=8, RoyalHealClock=20, StoredHealClock=0,RoyalFXClock=0;
    float NectarScanClock=0,AllySupportClock=8;
    FRandomStream SupportRandom{7319};
    FRandomStream NuclearRandom{8191};
    void UpdateRoyalSupport(float Delta);
    int32 ShotSequence=0;
    float FireClock = .2f;
    float FireKick=0, HarvestKick=0;
    FVector MovingRest=FVector::ZeroVector;
    FVector EmperorSmallCrownRest=FVector::ZeroVector;
    void BuildVisual();
};

struct FPigstySlowState {TWeakObjectPtr<AActor> Source;float Multiplier=1,Remaining=0;uint32 Key=0,TelemetrySource=0;};
struct FPigstyFatigueState {int32 Cap=1;float Remaining=8;uint32 Source=0;};
struct FPigstyBriarState {float Bonus=0,Remaining=0;uint32 Source=0;};
struct FPigstyVenomState {float DPS=0,Cut=0,Vulnerable=0,Remaining=0;uint32 Source=0;FPigstyCombatContext Snapshot;};
struct FPigstyFallen
{
    EInvaderKind Kind=EInvaderKind::Farmhand;
    int32 Tier=1,Lane=0,Soul=0;
    float Progress=0,Expires=0;
    bool HolyUsed=false,Reserved=false;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyInvader : public AActor
{
    GENERATED_BODY()
public:
    APigstyInvader();
    virtual void Tick(float Delta) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UPigstyHealth> Health;
    UPROPERTY(BlueprintReadOnly) EInvaderKind Kind = EInvaderKind::Farmhand;
    UPROPERTY(BlueprintReadOnly) int32 Tier=1;
    UPROPERTY(BlueprintReadOnly) int32 Column=0;
    UPROPERTY() FInvaderSpec RuntimeSpec;
    float MaxShield=0,HealAmount=36;
    UPROPERTY(BlueprintReadOnly) int32 Lane = 0;
    UPROPERTY(BlueprintReadOnly) float Progress = 0;
    UPROPERTY(BlueprintReadOnly) float DamageMultiplier = 1;
    FVector MoveVelocity = FVector::ZeroVector;
    static constexpr float WalkAvoidanceScale=.78f;
    float CurrentAvoidanceScale=WalkAvoidanceScale;
    float AvoidanceHold=0;
    int8 AvoidanceSide=0;
    float SpeedMultiplier=1, SlowMultiplier=1, SlowRemaining=0, LastHealed=-100;
    int32 SpawnOrder=0, AnimationSwitches=0;
    bool bWalking=false;
    UPROPERTY(BlueprintReadOnly) float Shield=0;
    UPROPERTY(BlueprintReadOnly) float ShieldCooldown=0;
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<APigstyInvader> Protector;
    int32 ProtectedCount=0;
    float LastShieldAbsorbed=0,ShieldFlash=0,EffectClock=0,LastHealAmount=0,LastShieldFX=-100;
    float StingRemaining=0,StingDPS=0,HealCut=0,Vulnerability=0,RootRemaining=0,VortexImmuneRemaining=0;
    uint32 VenomSource=0,VulnerableSource=0,HealCutSource=0,BriarSource=0,RootSource=0,DouseSource=0;
    TArray<FPigstySlowState> Slows;
    TArray<FPigstyVenomState> Venoms;
    UPROPERTY() TWeakObjectPtr<AActor> ContactTarget;
    FVector ContactGoal;float ContactProgress=0;int32 ContactSlot=INDEX_NONE;bool bInContact=false,bWallContact=false;
    float CollisionRadius() const {return Spec().BodyRadius*CurrentAvoidanceScale;}
    void AdvanceStatuses(float Delta);
    float VulnerabilityRemaining=0;
    void RefreshVenom();
    bool CanStrike(AActor* Target) const;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> MeleeWall;
    bool bMeleeAuthorized=false;
    float BriarRemaining=0,BriarVulnerability=0,KnockbackRemaining=0,KnockbackDistance=0;
    TArray<FPigstyBriarState> Briars;
    TArray<FPigstyFatigueState> FatigueStacks;
    void ApplyWallFatigue(int32 Cap,uint32 Source=0);
    float FatigueRate() const {return 1.f-.1f*FatigueStacks.Num();}
    void RefreshBriar();
    bool IsRanged() const {return Kind==EInvaderKind::Slinger || Kind==EInvaderKind::Saboteur;}
    void ApplyBriarVulnerability(float Reduction,float Duration,uint32 Source=0);
    float DamageTakenBonus() const {return FMath::Max(0.f,Vulnerability)+(BriarRemaining>0 ? FMath::Max(0.f,BriarVulnerability) : 0.f);}
    void ApplyWallKnockback(float Distance);
    float ReceiveDamage(float Amount,EPigstyDamage Type=EPigstyDamage::Direct,bool IgnoreArmor=false,bool Periodic=false,uint64 AttackID=0,const FPigstyCombatContext& Context=FPigstyCombatContext());
    void InitializeElite();
    void UpdateBoss20(float Delta);
    void FinishBoss20();
    void OpenDome();
    void GrantEscortWard(APigstyInvader* Unit);
    float SkillScale() const;
    bool DomeActive=false,Charging=false,IsBanner=false,WardUsed=false;
    float DomeRemaining=0,DomeBindingUntil=0,SkillClock=6,SkillWindup=0,SkillAuxClock=0,SweepClock=8,SweepWindup=0;
    float WardRemaining=0,RoyalRageRemaining=0,RoyalRageDamage=1;
    int WardHits=0,DomeGeneration=0,SkillSerial=0,LightSerial=0,FireVolleyIndex=0,SkillStage=0;
    TWeakObjectPtr<APigstyDefense> ChargeWall;
    TArray<TWeakObjectPtr<APigstyDefense>> SkillTargets;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> DomeVisual;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> DomeMaterial;

    void UpdateElite(float Delta);
    void MechanicHit(EPigstyDamage Type,uint64 AttackID=0);
    void BreakMechanic();
    void ApplyMudExposure(float Amount);
    float DouseThreshold() const {return IsBoss() ? 240.f : Tier==4 ? 125.f : Tier==3 ? 100.f : 50.f;}
    float MudVisualUntil=0;
    float MechanicResistance() const;
    bool HoldsPosition() const;
    bool YieldsCrowdSpace() const {return IsBoss() || Kind==EInvaderKind::Saboteur || Kind==EInvaderKind::Slinger;}
    TWeakObjectPtr<APigstyDefense> TauntedBy;
    float TauntRemaining=0;
    APigstyDefense* TauntTarget() const;
    bool IsBoss() const {return Tier==5;}
    FString MechanicStatus() const;
    void InterruptBoss();
    void FinishBossSkill();
    int32 HolyLayers() const;
    int32 HolyLayerMax=0,HolyCapacity=0,HolyDurability=0;
    float TotalHealingDone=0,HealingCharge=0,ReviveCharge=0,WeakRemaining=0,ReviveWindup=0;
    bool bHolyTriggered=false,bRevived=false;
    int32 SoulID=0,ReviveSoul=INDEX_NONE;
    TArray<int32> ReviveSouls;
    float RevivalGrace=0;
    UPROPERTY() TWeakObjectPtr<APigstyInvader> EscortBoss;
    bool bBossEscort=false;
    EInvaderKind EscortBossKind=EInvaderKind::Farmhand;
    FString SpawnSource;
    float SpawnSourceUntil=0,EscortCallClock=6,EscortCallWindup=0;
    int32 LastRevivedCount=0;
    int32 HolyBlessings=0;
    float BlessingLockUntil=0,BlessingFlash=0,PortalGrace=0;
    void GrantHolyBlessings();
    float RallyRemaining=0,RallyMove=0,RallyRate=1,RallyClock=2,GuardClock=4,GuardWindup=0,OilClock=0,SecondIgnition=0;
    int32 GuardHits=0;
    TWeakObjectPtr<APigstyInvader> RallySource;
    void RecordHealing(float Amount);
    float HealingInterval() const;
    float HealingThreshold() const;
    float RevivalThreshold() const {return PigstyRules::PriestBossRevivalHealing;}
    void EmitRally(bool Royal=false);
    float HolySilence=0,HolyRecoveryLock=0,PoisonMechanicClock=0,ThornMechanicClock=0;
    float MudExposure=0,FireExtinguished=0,WetGrace=0,EliteFXClock=0,FortressRemaining=0;
    float BossCharge=0,BossCycle=24,BossWindup=0,BossWindupMax=0,BossChannel=0,BossPulse=0,BossCastDamage=0,BossPause=0;
    float ChargeBonusThisCycle=0;
    bool bBossEngaged=false,bBossSummon=false;
    TArray<TWeakObjectPtr<APigstyInvader>> BannerAllies;
    TWeakObjectPtr<APigstyInvader> BannerOwner;
    void ApplySting(float DPS,float Reduction,float Duration=4,float Vulnerable=0,uint32 Source=0);
    void ApplyBeeHit(float DPS,float Reduction,float Duration,float Vulnerable,int32 ImmediateTicks,float ExtraDamage=0,const FPigstyCombatContext& Context=FPigstyCombatContext());
    bool IsProtected() const;
    void LaunchStone(APigstyDefense* Blocker);
    void UpdateFireThrow(float Delta);
    APigstyDefense* FindFireTarget() const;
    FVector ThrowOrigin() const;
    UPROPERTY(BlueprintReadOnly) float FireWindupRemaining=0;
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<APigstyDefense> FireTarget;
    TArray<TWeakObjectPtr<APigstyDefense>> FireExtraTargets;
    float FireClock=2,FirePoseRemaining=0;
    float FireAdvanceGoal=0;
    int32 FireThrows=0,FireAttackSerial=0;
    void AdvanceMovement(float Delta,float Limit);
    void ApplySlow(float Multiplier,float Duration,AActor* Source=nullptr);
    void Configure(APigstyGameMode* InGame, EInvaderKind InKind, int32 InLane,int32 InTier=1);
    const FInvaderSpec& Spec() const;
    bool IsAlive() const;
    UFUNCTION() void Died();
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> ImportedMesh;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ImportedStaticMesh;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Legs;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Arms;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Aura;
    TSoftObjectPtr<UAnimationAsset> PlayingAnimation;
    float AttackClock = 0;
    float FootClock = 0;
    float HealClock=1.2f, HealPose=0, WalkIntentAge=0, SmoothedSpeed=0, SavedWalkTime=0;
    bool bRemoved = false;
    void BuildVisual();
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyFireCan : public AActor
{
    GENERATED_BODY()
public:
    bool BossOil=false;
    APigstyFireCan();
    virtual void Tick(float Delta) override;
    void Configure(APigstyGameMode* InGame,APigstyDefense* Target,float Hit,float DPS,float Duration,APigstyInvader* InThrower=nullptr);
    bool bReflected=false,bInterceptChecked=false;
    int32 GuardOutcome=0;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> Victim;
    UPROPERTY() TWeakObjectPtr<APigstyInvader> Thrower;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> ReflectingGuardian;
    FPigstyCombatContext ReflectedContext;
    FVector Start,End;
    float Age=0,Damage=0,Burn=0,Duration=0,TrailClock=0;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyOil : public AActor
{
    GENERATED_BODY()
public:
    float Radius=150,BurnDamage=8,IgnitionDelay=-1;
    APigstyOil();
    virtual void Tick(float Delta) override;
    void Configure(APigstyGameMode* Mode,APigstyInvader* Owner);
    void Ignite();
    float Age=0,Burning=0;
    TWeakObjectPtr<APigstyInvader> Caster;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Disc;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyAbyssPortal : public AActor
{
    GENERATED_BODY()
public:
    APigstyAbyssPortal();
    void Configure(APigstyGameMode* Mode,APigstyInvader* Owner,int32 InLane,float InProgress,int32 Count);
    virtual void Tick(float Delta) override;
    TWeakObjectPtr<APigstyInvader> Caster;
    int32 Lane=0,Remaining=0;
    float Progress=0,Age=0,CloseAge=-1;
    FString SourceName;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Surface;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Material;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyProjectile : public AActor
{
    GENERATED_BODY()
public:
    FPigstyCombatContext CombatContext;
    APigstyProjectile();
    virtual void Tick(float Delta) override;
    void Configure(APigstyGameMode* InGame, APigstyInvader* Target, bool Mortar, float Damage, float Radius,bool IgnoreArmor=false,int32 Tier=1,int32 Branch=0,float Mid=.5f,float Edge=.25f,const FDefenseStats* Atomic=nullptr,EPigstyWarheadKind Warhead=EPigstyWarheadKind::Fission,EPigstyPriority Priority=EPigstyPriority::First);
public:
    FVector LandingPosition() const {return End;}
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TWeakObjectPtr<APigstyInvader> HomingTarget;
    FVector Start, End;
    float Age = 0, Damage = 20, Radius = 0,MidDamage=.5f,EdgeDamage=.25f;
    bool bMortar = false, bImpacted = false,bIgnoreArmor=false;
    int32 EffectTier=1,EffectBranch=0;float TrailClock=0;
    bool bAtomic=false;
    float AtomicDamage=0,AtomicRadius=0,AtomicDelay=0;
    EPigstyWarheadKind WarheadKind=EPigstyWarheadKind::Conventional;
    int32 ClusterCount=0;float ClusterDamage=0;EPigstyPriority ClusterPriority=EPigstyPriority::First;
    void Impact();
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyWarhead : public AActor
{
    GENERATED_BODY()
public:
    FPigstyCombatContext CombatContext;
    APigstyWarhead();
    void Configure(APigstyGameMode* Mode,float Damage,float Radius,float Delay,bool Fusion=false);
    virtual void Tick(float Delta) override;
    int32 AppliedBands() const {return NextBand;}
    bool IsFusion() const {return bFusion;}
    float FlashIntensity() const {return Flash;}
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Warning;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GlowMaterial;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WarningMaterial;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cloud;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudMaterial;
    bool bFusion=false;
    float Age=0,HitDamage=600,BlastRadius=700,Fuse=2.5f,BeepClock=0,Flash=1;
    int32 NextBand=0;
    TSet<TWeakObjectPtr<APigstyInvader>> Struck;
    TMap<TWeakObjectPtr<APigstyInvader>,float> DetonationDistances;
    void ApplyBand(int32 Index);
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyBee : public AActor
{
    GENERATED_BODY()
public:
    FPigstyCombatContext CombatContext;
    APigstyBee();
    void Configure(APigstyGameMode* Mode,APigstyDefense* Hive,APigstyInvader* Target);
    void ConfigureChain(APigstyGameMode* Mode,APigstyDefense* Hive,const TArray<APigstyInvader*>& Targets,float DPS,float Cut,float Vulnerable,float Duration,bool Royal);
    void ConfigureSupport(APigstyGameMode* Mode,APigstyDefense* Hive,APigstyDefense* Target,float Heal,bool Rage);
    virtual void Tick(float Delta) override;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> Home;
    UPROPERTY() TWeakObjectPtr<APigstyInvader> Victim;
    UPROPERTY() TObjectPtr<USceneComponent> Left;
    UPROPERTY() TObjectPtr<USceneComponent> Right;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BodyVisual;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> StingerVisual;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> SupportTarget;
    FVector Start;float SupportHeal=0;bool bSupport=false,bRage=false,bDelivered=false;
    float Age=0;
    TArray<TWeakObjectPtr<APigstyInvader>> Chain;
    int ChainIndex=0,HitsLanded=0,DashEcho=0,ImpactTicks=1;
    float SegmentAge=0,ChainDPS=0,ChainCut=0,ChainVulnerable=0,ChainDuration=4;
    FVector SegmentStart,SegmentGoal,StrikeDirection=FVector::ForwardVector;
    FVector StingerBase=FVector(-18,0,14);
    bool bChain=false,bReturning=false,bRoyalFlight=false,bHolding=false,bSegmentStarted=false;
    void BuildQueenVisuals();
    void BeginQueenDash();
    void AdvanceQueen(float Delta);
    void AdvanceFinisher(float Delta);
    TWeakObjectPtr<APigstyInvader> FinisherVictim;
    bool bFinisherPending=false,bFinishing=false;
    float FinisherAge=0,ChainImpact=0,ChainFinisherRadius=180;
    FVector QueenStrikePosition();
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyHealingBottle : public AActor
{
    GENERATED_BODY()
public:
    APigstyHealingBottle();
    void Configure(APigstyGameMode* Mode,APigstyDefense* Source,APigstyDefense* Target,float Fraction);
    virtual void Tick(float Delta) override;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> Caster;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> Recipient;
    FVector Start;float Age=0,Duration=1,Fraction=.36f,Flat=0,TrailClock=0;
    void Refund();
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyStone : public AActor
{
    GENERATED_BODY()
public:
    APigstyStone();
    void Configure(APigstyGameMode* Mode,AActor* Target,float Damage,APigstyInvader* Source=nullptr);
    virtual void Tick(float Delta) override;
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TWeakObjectPtr<AActor> Victim;
    UPROPERTY() TWeakObjectPtr<APigstyInvader> Thrower;
    UPROPERTY() TWeakObjectPtr<APigstyDefense> ReflectingGuardian;
    FPigstyCombatContext ReflectedContext;
    bool bReflected=false,bInterceptChecked=false;
    int32 GuardOutcome=0;
    FVector Start,End;
    float Age=0,Hit=0;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyCorn : public AActor
{
    GENERATED_BODY()
public:
    APigstyCorn();
    virtual void Tick(float Delta) override;
    void Configure(APigstyGameMode* InGame, int32 InValue);
    UFUNCTION(BlueprintCallable) void Collect();
    UPROPERTY(BlueprintReadOnly) int32 Value = 8;
    bool IsCollected() const {return bCollected;}
private:
    UPROPERTY() TObjectPtr<APigstyGameMode> Game;
    UPROPERTY() TObjectPtr<USceneComponent> Visual;
    bool bCollected = false;
    float Age = 0;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyBurst : public AActor
{
    GENERATED_BODY()
public:
    APigstyBurst();
    virtual void Tick(float Delta) override;
    void Configure(FLinearColor Color, float Size);
private:
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bits;
    TArray<FVector> Velocities;
    float Age = 0;
};

struct FPigstyWaveCue
{
    int32 Lane=INDEX_NONE;float Seconds=0;bool BossBlocked=false;
    TArray<FPigstySpawn> Entries;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    TUniquePtr<FPigstyCombatRecorder> Recorder;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool RunTelemetryChecks();
    APigstyGameMode();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UPigstyBalance> Balance;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<APigstyGrid> Grid;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<APigstySty> Sty;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<APigstyPlayer> Pig;
    UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<APigstyRoute>> Routes;
    UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<APigstyDefense>> Defenses;
    UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<APigstyInvader>> Invaders;
    UPROPERTY(BlueprintReadOnly) TArray<TObjectPtr<APigstyCorn>> Pickups;
    UPROPERTY(BlueprintReadOnly) TObjectPtr<UPigstyCampaignSave> ProgressSave;
    APigstyGameState* State() const;
    const FPigstyLevel& LevelSpec() const;
    const FPigstyMapLayout& MapSpec() const {return Balance->Maps[LevelSpec().MapIndex];}
    FString NextBatchHint() const;
    FPigstyWaveCue NextWaveCue() const;
    void SpawnDueInvaders(float Delta);
    const TArray<FPigstyWave>& LevelWaves() const {return LevelSpec().Waves;}
    int32 UnlockedLevel() const;
    bool DefenseUnlocked(EDefenseKind Kind) const;
    bool SpecialtyUnlocked(EDefenseKind Kind) const;
    void LaunchLevel(int32 Number,bool AutoStart=true);
    void ReturnToMenu();
    void LoadProgress();
    bool SaveProgress();
    int32 ActiveSaveSlot() const;
    FString SaveSlotName() const;
    bool SelectSaveSlot(int32 Index);
    bool RunSaveSlotChecks();
    bool RunRoadGridChecks();
    bool RunCoreDefenseChecks();
    void DamageSty(APigstyInvader* Source,float Amount,FName Style);
    bool RunCrowdMotionChecks();
    bool RunEscortCrowdChecks();
    bool RunUIClarityChecks();
    bool RunWallBalanceChecks();
    bool RunOrdnanceChecks();
    void RunBalanceAudit(float Delta);
    bool RunCornerChecks();
    bool RunFullscreenChecks();
    void RecordVictory();
    int32 PendingUnlockLevel() const;
    void AcknowledgeUnlock();
    int32 PendingStageNoticeKey() const;
    int32 StageNoticeMilestone(int32 Key) const;
    bool bTestUnlocks=false;
    bool IsPlayable() const;
    UFUNCTION(BlueprintCallable) void StartMatch();
    UFUNCTION(BlueprintCallable) void StartNextWave();
    UFUNCTION(BlueprintCallable) void RestartMatch();
    UFUNCTION() void LoseMatch();
    APigstyInvader* SpawnInvader(EInvaderKind Kind, int32 Lane,int32 Tier=1);
    void MarkSeen(EInvaderKind Kind,int32 Tier);
    int32 SeenTier(EInvaderKind Kind) const;
    UPROPERTY() TObjectPtr<class APigstyEffects> Effects;
    void FX(FName Kind,FVector Position,FLinearColor Color,float Size=1,AActor* Follow=nullptr,FVector End=FVector::ZeroVector,AActor* EndFollow=nullptr);
    void HealingFX(AActor* Target,float Amount,bool Regeneration=false,AActor* Caster=nullptr,float Strength=1);
    bool ApplyHiveHealing(APigstyDefense* Target,float Amount,APigstyDefense* Source,AActor* VisualSource=nullptr,FName Reason=NAME_None);
    bool ResolveHiveBottle(APigstyDefense* Source,APigstyDefense* Target,float Fraction,float Flat=0);
    bool TryNectarHealing(APigstyDefense* Target,float IncomingDamage=0);
    void ConfigureFieldObjectives();
    void UpdateFieldObjectives(float Delta);
    void FieldObjectiveKill(APigstyInvader* Unit);
    void SetHarvestInteraction(bool Held);
    bool RunGrowthChecks();
    bool RunOpeningReliefChecks();
    bool RunBoss20Checks();
    bool RunBoss20Encounter();
    bool RunGrowthOpening();
    int32 FieldObjectiveKind() const;
    FPigstyFieldTaskView FieldTaskView() const;
    void LocateFieldTask(int32 Site);
    float FieldLocateUntil=0;
    int32 FieldLocatedSite=INDEX_NONE;
    bool RunTaskStrategyChecks();
    TArray<FVector> FieldPoints;
    UPROPERTY() TArray<TObjectPtr<AActor>> FieldMarkers;
    int32 FieldChoice=INDEX_NONE,FieldKills=0,FieldReward=0,FieldWindowWave=0;
    float FieldWaveTime=0,FieldChannel=0;
    bool bFieldHolding=false,bFieldWindow=false;
    bool FieldEnemyNearby(FVector Point) const;
    struct FAreaHit {APigstyInvader* Target=nullptr;float Damage=0;};
    void ResolveAreaHits(const TArray<FAreaHit>& Hits,const FPigstyCombatContext& Context,uint64 ImpactID,bool Breaker=false);
    struct FDomeImpact {float Sum=0,Maximum=0,Last=0;};
    TMap<FString,FDomeImpact> DomeImpacts;
    double DomeSpentTotal=0,DomeProtectedTotal=0,DomeBonusTotal=0;
    float NextCriticalSkillAt=0;
    bool ReserveCriticalSkill(APigstyInvader* Boss);
    void SkillEvent(FName Name,APigstyInvader* Boss,AActor* Target=nullptr,float Amount=0);
    void SpawnSkillEscorts(APigstyInvader* Boss,const TArray<EInvaderKind>& Kinds,const TArray<int>& Tiers,bool Split=false);
    void AddBossOil(APigstyInvader* Boss,FVector Position);
    void ApplyCandidateSplash(FVector Position,float Radius,float Damage,bool Heavy,const FPigstyCombatContext& Context);
    bool RunCandidateChecks();
    bool RunMapStatsChecks();
    int32 TryInterceptProjectile(FVector Position,AActor* Victim,APigstyInvader* Source,float Damage,APigstyDefense*& Guard);
    bool RunSupportUpgradeChecks();
    bool RunGuardianProjectileChecks();
    bool RunFrontendChecks();
    bool RunRigChecks();
    bool RunUnlockChecks();
    bool RunWeaponChecks();
    bool RunRevisionChecks();
    bool RunQueenChecks();
    bool RunQueenShowcase();
    bool RunHealingStorageChecks();
    bool RunHandcraftedChecks();
    bool RunEvolutionVisualChecks();
    bool RunNuclearChecks();
    bool RunPressureChecks();
    bool RunSaboteurChecks();
    bool RunEliteChecks();
    bool RunBossBenchmark();
    void UpdateBossReinforcements(float Delta);
    APigstyInvader* SpawnReinforcement(APigstyInvader* Boss,EInvaderKind Kind,int32 Tier,int32 LaneOverride=INDEX_NONE,float ProgressOverride=-1);
    void QueueBossEscorts(APigstyInvader* Boss);
    int32 SummonCapacity() const;
    int32 SummonOccupancy(const APigstyInvader* Exclude=nullptr) const;
    void BindBossEscort(APigstyInvader* Unit,EInvaderKind BossKind);
    void PlaceArrival(APigstyInvader* Unit,float Progress,int32 PreferredColumn,int32 Rows=1);
    FString EscortGateHint(int32 Lane) const;
    struct FEscortTicket {TWeakObjectPtr<APigstyInvader> Boss;TWeakObjectPtr<APigstyAbyssPortal> Portal;EInvaderKind Kind;int32 Tier=3,Lane=0;float Due=0;};
    TArray<FEscortTicket> EscortQueue;
    UPROPERTY() TArray<TObjectPtr<APigstyAbyssPortal>> AbyssPortals;
    void CancelPortalCall(APigstyInvader* Boss);
    bool ApplyBlessedDamage(APigstyInvader* Target,float Damage);
    bool RunThreatSupportChecks();
    float ReinforcementClock=4;
    int32 ReinforcementSerial=0;
    uint64 NextDamageID=1;
    int32 NextSoul=1,BossDeathsThisWave=0;
    float BattleTime=0;
    TArray<FPigstyFallen> Fallen;
    TSet<int32> ResurrectedSouls,WardedSouls;
    UPROPERTY() TArray<TObjectPtr<APigstyOil>> OilPatches;
    void RecordFallen(APigstyInvader* Unit);
    bool BeginRevival(APigstyInvader* Priest);
    bool CompleteRevival(APigstyInvader* Priest);
    void ReleaseRevival(APigstyInvader* Priest);
    void LayOil(APigstyInvader* Boss);
    void IgniteOil(APigstyInvader* Boss);
    void IgniteOilAt(FVector Position);
    void RemoveInvader(APigstyInvader* Enemy);
    APigstyDefense* FirstBlocker(int32 Lane, float Distance,int32 Column=INDEX_NONE) const;
    APigstyInvader* FindTarget(FVector Position, float Range,EPigstyPriority Priority=EPigstyPriority::First) const;
    void Burst(FVector Position, FLinearColor Color, float Size=1);
    void PlaySound(FName Name, float Volume=.7f);
    void ResolveWave();
    UFUNCTION(BlueprintPure) FPigstyHarvestForecast HarvestForecast(const APigstyDefense* Patch=nullptr) const;
    void UpdateAuras();
    void UpdateProtection();
    void ApplySplash(FVector Position, float Radius, float Damage,float Mid=.5f,float Edge=.25f,const FPigstyCombatContext& Context=FPigstyCombatContext());
    void AdvanceQueues(float Delta);
    int32 HealAllies(APigstyInvader* Priest,bool Group=false);
    void SetMusic(bool Combat);
    void PauseAudio(bool Paused);
    /** Test harness uses normal gameplay interfaces and writes a machine-readable report. */
    void RunSmokeChecks();
    bool RunCampaignChecks();
private:
    TArray<EInvaderKind> SpawnSchedule;
    TArray<FPigstySpawn> SpawnEntries;
    int32 SpawnIndex = 0, NextSpawnOrder=0;
    TArray<int32> NextLaneOrder;
    TArray<float> LaneShift;TArray<bool> Spawned;float WaveElapsed=0;
    float BossRelayReadyAt=-1;
    float SpawnClock = 0, AuraClock = 0;

    UPROPERTY() TObjectPtr<UAudioComponent> Music;
    UPROPERTY() TObjectPtr<UAudioComponent> Ambience;
    bool bCombatMusic = false;
    bool bSmoke = false;
    FString SmokeScenario;
    float SmokeAge = 0;
    int32 SmokeStep = 0;
    TArray<FString> SmokeFailures;
    TArray<FString> SmokePasses;
    FVector SmokeStartPosition;
    double SmokeLastWallTime = 0;
    TArray<double> SmokeFrameTimes;
    TArray<FVector> SmokeBonePositions;
    TArray<float> SmokeBoneMotion;
    bool bSmokeRecoil=false;
    float SmokeInspectProgress=0,SmokeInspectCooldown=0;
    int32 SmokeDeaths=0;
    float SmokeMaxGapError=0;
    int32 SmokeStrategy=0;
    int32 SmokeGuardThrows=0,SmokeGuardProcessed=0,SmokeGuardBlocks=0;
    bool SmokeGuardFlightCaptured=false;
    float SmokeGuardTargetHP=0,SmokeGuardHP=0;
    TArray<FString> SmokeGuardShots;
    void BuildFarm();
    void SmokeAssert(bool Condition, const FString& Message);
    void FinishSmoke();
};

namespace PigstyVisual
{
    UStaticMeshComponent* Warhead(AActor* Owner,USceneComponent* Parent,UPigstyBalance* Balance,FVector P,float Scale=1);
    PIGSTYGAMEPLAY_API UStaticMeshComponent* Part(AActor* Owner, USceneComponent* Parent,
        const TCHAR* Shape, FVector Position, FVector Scale, FLinearColor Color, FRotator Rotation=FRotator::ZeroRotator);
    PIGSTYGAMEPLAY_API void Tint(UStaticMeshComponent* Part, FLinearColor Color);
    PIGSTYGAMEPLAY_API TArray<TObjectPtr<UStaticMeshComponent>> TierDecor(AActor* Owner,USceneComponent* Base,USceneComponent* Turret,EDefenseKind Kind,int32 Level,int32 Branch,const FDefenseSpec* Style=nullptr);
}

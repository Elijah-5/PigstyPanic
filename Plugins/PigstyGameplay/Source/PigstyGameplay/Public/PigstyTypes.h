#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/SaveGame.h"
#include "Engine/GameInstance.h"
#include "PigstyTypes.generated.h"

class UStaticMesh;
class USkeletalMesh;
class UAnimationAsset;

UENUM(BlueprintType)
enum class EPigstyPhase : uint8 { Menu, Preparing, WaveActive, Won, Lost };

UENUM(BlueprintType)
enum class EDefenseKind : uint8 { CornPatch, CornLauncher, HayBarricade, PumpkinMortar, MudSprinkler, Beehive, Scarecrow, Count UMETA(Hidden) };
inline constexpr int32 PigstyDefenseCount=static_cast<int32>(EDefenseKind::Count);

struct FPigstyUnlock
{
    EDefenseKind Kind;
    bool bSpecialty=false;
    int32 Tier=1;
    int32 Branch=0;
};

UENUM(BlueprintType)
enum class EInvaderKind : uint8 { Farmhand, Runner, Heavy, Captain, Priest, Slinger, Saboteur, Count UMETA(Hidden) };
inline constexpr int32 PigstyInvaderCount=static_cast<int32>(EInvaderKind::Count);
inline constexpr int32 PigstyCampaignLevels=20;

UENUM(BlueprintType)
enum class EFarmCellKind : uint8 { Blocked, Ground, Road, Shoulder };

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyHarvestForecast
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly) int32 ThisWave = 0;
    UPROPERTY(BlueprintReadOnly) int32 NextWave = 0;
    UPROPERTY(BlueprintReadOnly) int32 FirstHarvestWave = 0;
};

UENUM(BlueprintType)
enum class EPigstyDamage : uint8 { Direct, Splash, Sting, Thorns };
UENUM(BlueprintType)
enum class EPigstyWarheadKind : uint8 { Conventional, Fission, Fusion };
UENUM(BlueprintType)
enum class EPigstyPriority : uint8 { First, Heavy, Support, LowestHealth, Nearest, Boss };

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FDefenseStats
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Damage=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Interval=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Range=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Health=220;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Radius=220;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Production=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float ProductionInterval=10;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Slow=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float StingDPS=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float HealCut=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Targets=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool IgnoreArmor=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Thorns=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float CollectionRange=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SelfRepair=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float HealFraction=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float HealFlat=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MidDamage=.5f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float EdgeDamage=.25f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Vulnerability=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float EffectDuration=4;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float VortexInterval=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float VortexDuration=3;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NuclearChance=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NuclearDamage=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NuclearRadius=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NuclearDelay=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float TauntDuration=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float BlockChance=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float ReflectChance=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float ProtectionRange=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float GuardInterval=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float RepelDistance=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float RepelInterval=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float BriarVulnerability=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float BriarDuration=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 FatigueMaxStacks=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<float> BeamDPS;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float BeamChargeInterval=2;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 BurstCount=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float BurstGap=.04f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 ClusterCount=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float ClusterDamage=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SuperChance=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SuperDamage=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SuperRadius=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SuperDelay=3;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool FlatSplash=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool SmoothFalloff=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float CoreRadius=35;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float QueenImpactDamage=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float QueenTargetDPS=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float QueenHopRange=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float QueenEnchantInterval=8;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float QueenFinisherRadius=180;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float HealingRange=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float HealingPeriod=20;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 HealingCapacity=3;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NectarPeriod=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 NectarCapacity=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NectarFraction=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NectarFlat=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float NectarThreshold=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 SupportTargets=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SupportRange=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SupportInterval=8;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SupportDuration=6;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float SupportRateBonus=.25f;
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FDefenseSpec
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EDefenseKind Kind = EDefenseKind::CornPatch;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Name;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Cost = 40;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UpgradeCost = 30;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SpecialtyCost=100;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 SpecialtyACost=-1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 SpecialtyBCost=-1;
    UPROPERTY() bool bTierOneOverride=false;
    UPROPERTY() FDefenseStats TierOne;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UnlockLevel=1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SpecialtyUnlockLevel=3;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText BranchAName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText BranchBName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FDefenseStats TierTwo;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FDefenseStats BranchA;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FDefenseStats BranchB;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FDefenseStats TierFour;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FDefenseStats TierFourA;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 EvolutionCost=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 EvolutionACost=0;
    int32 EvolutionPrice(int32 Branch) const {return Branch==1 ? EvolutionACost : Branch==2 ? EvolutionCost : 0;}
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FDefenseStats TierFive;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 AscensionCost=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FDefenseStats TierFiveA;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 AscensionACost=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 EvolutionUnlockLevel=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 AscensionUnlockLevel=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 EvolutionBUnlockLevel=0;
    int32 StagePrice(int32 Tier,int32 Branch=0) const {return Tier==1 ? Cost : Tier==2 ? UpgradeCost : Tier==3 ? (Branch==1 && SpecialtyACost>=0 ? SpecialtyACost : Branch==2 && SpecialtyBCost>=0 ? SpecialtyBCost : SpecialtyCost) : Tier==4 ? EvolutionPrice(Branch) : Tier==5 ? AscensionPrice(Branch) : 0;}
    int32 StageUnlock(int32 Tier,int32 Branch=0) const {return Tier<3 ? UnlockLevel : Tier==3 ? SpecialtyUnlockLevel : Tier==4 ? (Branch==2 && EvolutionBUnlockLevel>0 ? EvolutionBUnlockLevel : EvolutionUnlockLevel) : AscensionUnlockLevel;}
    int32 AscensionPrice(int32 Branch) const {return Branch==1 ? AscensionACost : Branch==2 ? AscensionCost : 0;}
    int32 MaximumTier() const {return AscensionCost>0 || AscensionACost>0 ? 5 : EvolutionCost>0 || EvolutionACost>0 ? 4 : 3;}
    FDefenseStats Stats(int32 Level,int32 Branch) const;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Range = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireInterval = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float UpgradedFireInterval = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxHealth = 220;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float UpgradedHealth = 400;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SplashRadius = 200;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float UpgradedSplashRadius = 320;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SlowMultiplier = .65f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float UpgradedSlowMultiplier = .5f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Production = 5;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float ProductionInterval=10;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UpgradedProduction = 40;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Color = FLinearColor::Green;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> BaseMesh;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> BranchAAccessory;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> BranchBAccessory;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> TierFourAccessory;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> TierFourAAccessory;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector EvolutionAOffset=FVector::ZeroVector;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector EvolutionAScale=FVector(1);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FRotator EvolutionARotation=FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector AccessoryOffset=FVector(0,0,160);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector AccessoryScale=FVector(1);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FRotator AccessoryRotation=FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector TurretPivot = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector MeshScale = FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector MeshOffset = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator MeshRotation = FRotator::ZeroRotator;
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FInvaderSpec
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EInvaderKind Kind = EInvaderKind::Farmhand;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Name;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxHealth = 80;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Speed = 120;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float AttackDamage = 8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float AttackInterval = 1.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BodyRadius = 54;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Armor=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float AttackRange=155;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SplashMultiplier = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CornDrop = 8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireRange=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireInterval=8;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireWindup=1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireDamage=18;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurnDPS=6;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurnDuration=4;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Color = FLinearColor::Blue;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<USkeletalMesh> Mesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> StaticMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector MeshScale = FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector MeshOffset = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator MeshRotation = FRotator(0,-90,0);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Idle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Walk;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Attack;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Block;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> BlockAlt;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Run;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Skill;
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstySpawn
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) EInvaderKind Kind=EInvaderKind::Farmhand;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Lane=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float Delay=.8f;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float AtTime=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Squad=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 AfterBossDefeats=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Tier=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) bool BossEscort=false;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) EInvaderKind EscortBossKind=EInvaderKind::Farmhand;
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyFormation
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText Label;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Lane=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Count=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float StartTime=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float ArrivalTime=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float ReferenceProgress=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float MarchSpeed=108;
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyWave
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Farmhands = 12;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Runners = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Heavies = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Captains = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Priests = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Slingers=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Saboteurs=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FPigstySpawn> Spawns;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Title;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FText Tactic;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool SplitRaid = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpawnInterval = 2;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MainLane=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool Recovery=false;
    // Fixed, once-per-clear bridge income; does not depend on owning corn fields.
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ClearRewardBonus=0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FPigstyFormation> Formations;
    int32 Total() const { return Farmhands + Runners + Heavies + Captains + Priests + Slingers + Saboteurs; }
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyRouteLayout
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FIntPoint> Corners;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 WidthCells=1;
};
USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyStrategyZone
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FString Label;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FIntPoint Cell=FIntPoint::ZeroValue;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 LaneA=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 LaneB=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MinimumY=4;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MaximumY=18;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FIntPoint> Sites;
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyMapLayout
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText Name;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FLinearColor GroundColor=FLinearColor(.30f,.46f,.19f);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FPigstyRouteLayout> Routes;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FIntPoint Minimum=FIntPoint(0,0);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FIntPoint Maximum=FIntPoint(23,19);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Theme=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 FieldObjective=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FPigstyStrategyZone> StrategyZones;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FVector2D> FieldSites;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FString Revision=TEXT("legacy");
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FIntPoint> ReservedCells={{11,0},{12,0},{13,0},{11,1},{12,1},{13,1},{11,2},{12,2},{13,2}};
};

USTRUCT(BlueprintType)
struct PIGSTYGAMEPLAY_API FPigstyLevel
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText Title;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText Tactic;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FText UnlockMessage;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 StartingCorn=200;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MapIndex=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 ThirdRouteWave=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) float StyHealth=400;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FPigstyWave> Waves;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyCampaignSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Version=6;
    UPROPERTY(SaveGame) TArray<int32> PendingFirepowerNotices;
    UPROPERTY(SaveGame) TArray<int32> WallOnlyUnlocks;
    UPROPERTY(SaveGame) bool ScarecrowUnlockNotified=false;
    UPROPERTY(SaveGame) bool ApiaryAscensionNotified=false;
    UPROPERTY(SaveGame) TArray<int32> HighestSeenTier;
    UPROPERTY(SaveGame) int32 HighestUnlocked=1;
    UPROPERTY(SaveGame) TArray<int32> Completed;
    UPROPERTY(SaveGame) TArray<float> BestHealth;
    UPROPERTY(SaveGame) TArray<int32> PendingUnlocks;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyGameInstance : public UGameInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(Transient) TObjectPtr<UPigstyCampaignSave> SessionProgress;
    UPROPERTY(Transient) int32 ActiveSaveSlot=0;
};

/** All gameplay and optional Meshy art bindings live here, independent of actor code. */
UCLASS(BlueprintType)
class PIGSTYGAMEPLAY_API UPigstyBalance : public UDataAsset
{
    GENERATED_BODY()
public:
    UPigstyBalance();
    UPROPERTY(BlueprintReadOnly) FString CandidateVersion;
    static UPigstyBalance* WithCandidate(UPigstyBalance* Base,UObject* Owner);
    bool ApplyCandidate(const FString& Path,FString& Error);
    void BuildCampaign();
    void BuildLateCampaign();
    void ApplyStrategyLayouts();
    void ApplyOpeningRelief();
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<FPigstyMapLayout> Maps;
    TArray<FPigstyUnlock> UnlocksAfterLevel(int32 Level) const;
    FString UnlockSummary(int32 Level) const;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 StartingCorn = 200;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 WaveReward = 40;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float StyHealth = 400;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CellSize = 200;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BuildRange = 600;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CaptainRadius = 850;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CaptainDamageMultiplier = 1.35f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CaptainSpeedMultiplier = 1.1f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float PriestRadius = 650;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float PriestHeal = 36;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float PriestInterval = 2.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float GuardShield=240;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float GuardRadius=400;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float GuardCooldown=12;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FPigstyLevel> Levels;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FDefenseSpec> Defenses;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FInvaderSpec> Invaders;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FPigstyWave> Waves;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<USkeletalMesh> PigMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> PigStaticMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> BeeMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> BeeWingLeft;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> BeeWingRight;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> QueenAccessory;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector QueenAccessoryScale=FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector QueenAccessoryOffset=FVector(0,0,22);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator QueenAccessoryRotation=FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> HealingBottleMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector HealingBottleScale=FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector HealingBottleOffset=FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BeeScale=FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BeeOffset=FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BeeLeftPivot=FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BeeRightPivot=FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator BeeRotation=FRotator(0,-90,0);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> CornPickupMesh;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> NuclearWarheadMesh;
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector NuclearWarheadScale=FVector(1);
    UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector NuclearWarheadOffset=FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector CornPickupScale = FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector CornPickupOffset = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator CornPickupRotation = FRotator::ZeroRotator;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> PigIdle;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> PigWalk;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> PigRun;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UStaticMesh> StyMesh;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector PigMeshScale = FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector PigMeshOffset = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator PigMeshRotation = FRotator(0,-90,0);
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector StyMeshScale = FVector::OneVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector StyMeshOffset = FVector::ZeroVector;
    const FDefenseSpec& Defense(EDefenseKind Kind) const;
    const FInvaderSpec& Invader(EInvaderKind Kind) const;
    bool Validate(FString& Error) const;
};

namespace PigstyRules
{
    constexpr float QueenFinisherRadius=180.f;
    constexpr float HiveHealingRange=1200.f;
    constexpr float HiveSplashRange=350.f;
    constexpr float HiveRegenDuration=18.f;
    PIGSTYGAMEPLAY_API TArray<FVector> FieldObjectivePoints(const FPigstyMapLayout& Map,float CellSize);
    constexpr float ScarecrowCoverRange=350.f;
    constexpr float PriestBossHealth=38400.f;
    constexpr float PriestBossSealHealing=120.f;
    constexpr float PriestBossRevivalHealing=60.f;
    constexpr int32 PriestBossSealCapacity=120;
    constexpr float PriestReviveCast=1.4f;
    constexpr float PriestHealCast=.65f;
    constexpr float RevivedHealthFraction=.75f;
    constexpr float RevivedGraceDuration=3.f;
    constexpr float BlessingRadius=800.f;
    constexpr float BlessingHealFraction=.45f;
    constexpr float BlessingHealCap=900.f;
    PIGSTYGAMEPLAY_API bool HasEliteMechanic(EInvaderKind Kind);
    PIGSTYGAMEPLAY_API int32 MaxInvaderTier(EInvaderKind Kind);
    PIGSTYGAMEPLAY_API float ResistanceMultiplier(float Resistance);
    PIGSTYGAMEPLAY_API FString EliteDescription(EInvaderKind Kind,int32 Tier);
    constexpr float RoyalPoisonScale=.49f; // Two successive 30% poison reductions.
    constexpr float RoyalImpactScale=.33f; // Previous 0.6 burst, reduced by a further 45%.
    PIGSTYGAMEPLAY_API float RoyalImpactDamage(float PoisonDPS,int32 Hit);
    PIGSTYGAMEPLAY_API FString RoyalImpactText(float PoisonDPS);
    PIGSTYGAMEPLAY_API FIntPoint WorldToCell(const FVector& Location, float Size);
    PIGSTYGAMEPLAY_API FVector CellToWorld(FIntPoint Cell, float Size);
    PIGSTYGAMEPLAY_API TSet<FIntPoint> RoadFootprint(const FPigstyRouteLayout& Layout);
    PIGSTYGAMEPLAY_API bool InBounds(FIntPoint Cell);
    PIGSTYGAMEPLAY_API bool IsAffordable(double Balance, int32 Cost);
    PIGSTYGAMEPLAY_API FString CornText(double Value);
    PIGSTYGAMEPLAY_API FInvaderSpec Ranked(const FInvaderSpec& Base,int32 Tier);
    PIGSTYGAMEPLAY_API float ShieldFactor(int32 Tier);
    PIGSTYGAMEPLAY_API float HealFactor(int32 Tier);
    PIGSTYGAMEPLAY_API TArray<EInvaderKind> MakeWaveSchedule(const FPigstyWave& Wave);
}

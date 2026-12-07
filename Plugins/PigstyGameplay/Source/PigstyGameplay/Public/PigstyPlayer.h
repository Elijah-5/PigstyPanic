#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "InputActionValue.h"
#include "PigstyTypes.h"
#include "PigstyPlayer.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USceneComponent;
class UTextBlock;
class UBorder;
class UVerticalBox;
class UHorizontalBox;
class UButton;
class APigstyGameMode;
class APigstyDefense;
class APigstyInvader;
class APigstyGameState;
class UImage;
class UProgressBar;
class UTexture2D;
class ACameraActor;

UCLASS()
class PIGSTYGAMEPLAY_API APigstyPlayer : public ACharacter
{
    GENERATED_BODY()
public:
    APigstyPlayer();
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> CameraBoom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
private:
    UPROPERTY() TObjectPtr<USceneComponent> Proxy;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> Legs;
    TSoftObjectPtr<UAnimationAsset> PlayingAnimation;
    float WalkClock = 0;
    float FootClock = 0;
};

UCLASS()
class PIGSTYGAMEPLAY_API APigstyController : public APlayerController
{
    GENERATED_BODY()
public:
    APigstyController();
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float Delta) override;
    UPROPERTY(BlueprintReadOnly) bool bBuilding = false;
    UPROPERTY(BlueprintReadOnly) EDefenseKind SelectedKind = EDefenseKind::CornLauncher;
    UPROPERTY(BlueprintReadOnly) FIntPoint HoverCell = FIntPoint(-1,-1);
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<APigstyDefense> SelectedDefense;
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<APigstyInvader> HoverInvader;
    UPROPERTY(BlueprintReadOnly) TWeakObjectPtr<APigstyInvader> SelectedInvader;
    UPROPERTY(BlueprintReadOnly) bool bInspecting=false;
    void Inspect(AActor* Target);
    void CloseInspect();
    void OpenDetails(AActor* Target=nullptr);
    bool bDetailsOpen=false;
    bool bStatsDetails=false;
    void ToggleStats();
    bool bDetailsHasTarget=false;
    TWeakObjectPtr<AActor> ReadingTarget;
    AActor* InspectTarget() const;
    UPROPERTY(BlueprintReadOnly) FString Notice;
    UPROPERTY(BlueprintReadOnly) float NoticeUntil = 0;
    UPROPERTY() TObjectPtr<class UPigstyWidget> Interface;
    APigstyGameMode* Game() const;
    APigstyDefense* HoverDefense() const;
    APigstyDefense* UpgradeTarget() const;
    void SelectBuild(EDefenseKind Kind);
    void ConfirmBuild();
    void CancelBuild();
    void Upgrade();
    void InteractPressed();
    void InteractReleased();
    void Specialize(int32 Choice);
    void SellSelected();
    void RepairSelected();
    void CyclePriority();
    void PickHiveTarget();
    bool bPickingTarget=false;
    int32 HoverFieldObjective=INDEX_NONE,SelectedFieldObjective=INDEX_NONE;
    void NextWave();
    void TogglePause();
    void Notify(const FString& Text, bool Error=false);
    FString InputDiagnostics() const;
private:
    UPROPERTY() TObjectPtr<UInputAction> ForwardAction;
    UPROPERTY() TObjectPtr<UInputAction> RightAction;
    UPROPERTY() TObjectPtr<UInputMappingContext> MovementContext;
    void Forward(const FInputActionValue& Value);
    void Right(const FInputActionValue& Value);
    void PatchKey();
    void LauncherKey();
    void HayKey();
    void MortarKey();
    void MudKey();
    void HiveKey();
    void ScarecrowKey();
    virtual void UpdateCameraManager(float Delta) override;
    bool bInspectWasPaused=false;
    float CameraBlendRemaining=0;
    void InspectKey();
    void ZoomAxis(float Value);
    float OverviewZoom=2100,InspectionZoom=430;
    bool bZoomRequested=false;
    UPROPERTY() TObjectPtr<ACameraActor> DetailCamera;
    void InstallMovementContext();
    int32 MoveEvents = 0;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyButton : public UButton
{
    GENERATED_BODY()
public:
    UPigstyButton(const FObjectInitializer& Initializer);
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyLevelButton : public UPigstyButton
{
    GENERATED_BODY()
public:
    int32 Number=1;
    UPROPERTY() TObjectPtr<UTextBlock> Caption;
    UFUNCTION() void Choose();
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstySymbol : public UUserWidget
{
    GENERATED_BODY()
public:
    FName Symbol;
    FLinearColor Tint = FLinearColor(.08f,.2f,.14f);
    virtual int32 NativePaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
};

struct FPigstyHealthVisual
{
    float Last=1, Trail=1, Delay=0, Flash=0;
};
struct FPigstyHarvestFloat
{
    FVector Position; int32 Amount=0; float Age=0;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyIndicators : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<UTexture2D> CornIcon;
    UPROPERTY() TObjectPtr<UTexture2D> ShieldIcon;
    UPROPERTY() TObjectPtr<UTexture2D> StarIcon;
    UPROPERTY() TObjectPtr<UTexture2D> SpecialtyIcons;
    UPROPERTY() TObjectPtr<UTexture2D> StatusCoreIcons;
    UPROPERTY() TObjectPtr<UTexture2D> StatusSupportIcons;
    UPROPERTY() TObjectPtr<UTexture2D> StatusGrowthIcons;
    UPROPERTY() TObjectPtr<UTexture2D> CooperationIcons;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> EnemyPortraits;
    void AddHarvest(FVector Position,int32 Amount);
    bool ShowsHealth(AActor* Actor) const;
    virtual void NativeTick(const FGeometry&,float) override;
    virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
    TMap<TWeakObjectPtr<AActor>,FPigstyHealthVisual> HealthVisuals;
    TArray<FPigstyHarvestFloat> HarvestFloats;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyContributionBar : public UUserWidget
{
    GENERATED_BODY()
public:
    float Output=0,Support=0,Maximum=1;
    virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyStatsGraph : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual int32 NativePaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyChoiceButton : public UPigstyButton
{
    GENERATED_BODY()
public:
    UPROPERTY() TObjectPtr<class UPigstyWidget> Owner;
    FName Action;int32 Value=0;
    UFUNCTION() void Choose();
};

UCLASS()
class PIGSTYGAMEPLAY_API UPigstyWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
    virtual void NativeDestruct() override;
    UFUNCTION() void StartClicked();
    UFUNCTION() void NextClicked();
    UFUNCTION() void RestartClicked();
    UFUNCTION() void ResumeClicked();
    UFUNCTION() void QuitClicked();
    UFUNCTION() void PatchClicked();
    UFUNCTION() void LauncherClicked();
    UFUNCTION() void HayClicked();
    UFUNCTION() void MortarClicked();
    UFUNCTION() void MudClicked();
    UFUNCTION() void HiveClicked();
    UFUNCTION() void ScarecrowClicked();
    UFUNCTION() void BranchAClicked();
    UFUNCTION() void BranchBClicked();
    UFUNCTION() void SellClicked();
    UFUNCTION() void RepairClicked();
    UFUNCTION() void PriorityClicked();
    UFUNCTION() void FocusClicked();
    UFUNCTION() void NextLevelClicked();
    UFUNCTION() void MenuClicked();
    UFUNCTION() void InspectClicked();
    UFUNCTION() void CloseInspectClicked();
    UFUNCTION() void UpgradeClicked();
    UFUNCTION() void PauseClicked();
    UFUNCTION() void ControlsClicked();
    UFUNCTION() void CancelClicked();
    UFUNCTION() void PatchHarvested(APigstyDefense* Patch,int32 Amount);
    UFUNCTION() void HarvestSettled(int32 Harvest,int32 Reward);
    UFUNCTION() void CornChanged(int32 Corn);
    bool IsPointerOverPanel() const;
    bool IsContextVisible() const;
    float BattleHeaderBottom() const;
    bool HasUnlockPrompt() const;
    UFUNCTION() void UnlockDismissed();
    UPROPERTY() TObjectPtr<UPigstyIndicators> Indicators;
    int32 HarvestNotifications=0;
    UPROPERTY() TObjectPtr<class UPigstyFrontend> Frontend;
    UFUNCTION() void DefenseBookClicked();
    UFUNCTION() void CharacterBookClicked();
    bool FrontendBack();
    UFUNCTION() void DetailsClicked();
    UFUNCTION() void WaveDetailsClicked();
    UFUNCTION() void DetailsClosed();
    UFUNCTION() void MoreClicked();
    bool CloseContextPopup();
    UFUNCTION() void TaskClicked();
    UFUNCTION() void TaskClosed();
    bool CloseTaskPanel();
    void OpenTaskPanel(int32 Site=INDEX_NONE);
    bool TaskOpen=false;

    UFUNCTION() void StatisticsClicked();
    UFUNCTION() void StatisticsExpanded();
    UFUNCTION() void StatisticsClosed();
    UFUNCTION() void StatisticsScope();
    UFUNCTION() void StatisticsMode();
    UFUNCTION() void StatisticsGrouping();
    UFUNCTION() void StatisticsNumbers();
    UFUNCTION() void StatisticsRecording();
    bool CloseStatistics();
    bool StatsVisible=false,StatsThisWave=true,StatsGrouped=false;
    int StatsMode=0;

    void ChooseCompactAction(FName Action,int32 Value);

private:
    friend class APigstyGameMode;
    void BuildTaskLayers(class UCanvasPanel* Root);
    void UpdateTaskLayers(float Delta);
    UPROPERTY() TObjectPtr<UButton> TaskEntry;
    UPROPERTY() TObjectPtr<UBorder> TaskPanel;
    UPROPERTY() TObjectPtr<UBorder> TaskBanner;
    UPROPERTY() TObjectPtr<UTextBlock> TaskCaption;
    UPROPERTY() TObjectPtr<UTextBlock> TaskTitle;
    UPROPERTY() TObjectPtr<UTextBlock> TaskAction;
    UPROPERTY() TObjectPtr<UTextBlock> TaskProgress;
    UPROPERTY() TObjectPtr<UTextBlock> TaskReward;
    UPROPERTY() TObjectPtr<UTextBlock> TaskTiming;
    UPROPERTY() TObjectPtr<UTextBlock> TaskRules;
    UPROPERTY() TObjectPtr<UProgressBar> TaskBar;
    UPROPERTY() TObjectPtr<UImage> TaskIcon;
    UPROPERTY() TObjectPtr<UTextBlock> TaskBannerText;
    UPROPERTY() TArray<TObjectPtr<UButton>> TaskLocations;
    FString TaskSeenNotice,TaskPendingNotice;
    int32 TaskSeenReward=0,TaskSeenState=0;
    float TaskBannerUntil=0,TaskPulseUntil=0;
    void BuildStatsLayers(class UCanvasPanel* Root);
    void UpdateStatsLayers(float Delta);
    void AppendStatsRow(class UPanelWidget* Parent,bool Full);
    bool StatsWasPaused=false;
    float StatsRefresh=0;
    UPROPERTY() TObjectPtr<UBorder> StatsPanel;
    UPROPERTY() TObjectPtr<UBorder> StatsShade;
    UPROPERTY() TObjectPtr<UButton> StatsEntry;
    UPROPERTY() TObjectPtr<UTextBlock> StatsTitle;
    UPROPERTY() TObjectPtr<UTextBlock> StatsSummary;
    UPROPERTY() TObjectPtr<UTextBlock> StatsScopeLabel;
    UPROPERTY() TObjectPtr<UTextBlock> StatsModeLabel;
    UPROPERTY() TObjectPtr<UTextBlock> StatsGroupLabel;
    UPROPERTY() TObjectPtr<UTextBlock> StatsNumberLabel;
    UPROPERTY() TObjectPtr<UTextBlock> StatsRecordLabel;
    UPROPERTY() TObjectPtr<UVerticalBox> StatsRowsBox;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> StatsSideLines;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> StatsFullLines;
    UPROPERTY() TArray<TObjectPtr<UImage>> StatsSideIcons;
    UPROPERTY() TArray<TObjectPtr<UImage>> StatsFullIcons;
    UPROPERTY() TArray<TObjectPtr<UPigstyContributionBar>> StatsSideBars;
    UPROPERTY() TArray<TObjectPtr<UPigstyContributionBar>> StatsFullBars;
    UPROPERTY() TArray<TObjectPtr<UWidget>> StatsSideRows;
    UPROPERTY() TArray<TObjectPtr<UWidget>> StatsFullRows;
    void BuildInfoLayers(class UCanvasPanel* Root);
    void UpdateInfoLayers(float Delta);
    void RefreshSummary(AActor* Actor);
    FString WaveDetails() const;
    UPROPERTY() TObjectPtr<UBorder> DetailsShade;
    UPROPERTY() TObjectPtr<UTextBlock> DetailsTitle;
    UPROPERTY() TObjectPtr<UTextBlock> DetailsText;
    UPROPERTY() TObjectPtr<UButton> DetailsButton;
    UPROPERTY() TObjectPtr<UButton> WaveInfoButton;
    UPROPERTY() TObjectPtr<UButton> MoreButton;
    UPROPERTY() TObjectPtr<UBorder> PriorityPopup;
    UPROPERTY() TObjectPtr<UBorder> MorePopup;
    UPROPERTY() TObjectPtr<UButton> PopupFocus;
    UPROPERTY() TObjectPtr<UHorizontalBox> ContextMetrics;
    UPROPERTY() TObjectPtr<UHorizontalBox> ContextAbilities;
    UPROPERTY() TObjectPtr<UProgressBar> ContextHealth;
    UPROPERTY() TObjectPtr<UWidget> HarvestRowWidget;
    UPROPERTY() TObjectPtr<UWidget> ContextHarvestRow;
    UPROPERTY() TObjectPtr<UWidget> DetailLensButton;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> MetricValues;
    TWeakObjectPtr<AActor> LastSummaryActor;
    FString SummaryLayoutKey,DetailContentKey;
    float SummaryRefresh=0;
    UPROPERTY() TObjectPtr<UTextBlock> CornValue;
    UPROPERTY() TObjectPtr<UTextBlock> StyValue;
    UPROPERTY() TObjectPtr<UTextBlock> HarvestHint;
    UPROPERTY() TObjectPtr<UTextBlock> WaveValue;
    UPROPERTY() TObjectPtr<UTextBlock> LevelTitle;
    UPROPERTY() TObjectPtr<UTextBlock> BeatHint;
    UPROPERTY() TObjectPtr<UTextBlock> EnemyValue;
    UPROPERTY() TObjectPtr<UTextBlock> ContextTitle;
    UPROPERTY() TObjectPtr<UTextBlock> ContextStats;
    UPROPERTY() TObjectPtr<UTextBlock> ContextHarvest;
    UPROPERTY() TObjectPtr<UTextBlock> UpgradeHint;
    UPROPERTY() TObjectPtr<UBorder> UpgradeHintPanel;
    UPROPERTY() TObjectPtr<UBorder> UnlockShade;
    UPROPERTY() TObjectPtr<UBorder> UnlockCard;
    UPROPERTY() TObjectPtr<UVerticalBox> UnlockList;
    UPROPERTY() TObjectPtr<UTextBlock> UnlockSubtitle;
    int32 DisplayedUnlock=0;
    float UnlockAge=0;
    void BuildUnlockModal(class UCanvasPanel* Root);
    void UpdateUnlockModal(float Delta);
    UPROPERTY() TObjectPtr<UTextBlock> UpgradeText;
    UPROPERTY() TObjectPtr<UTextBlock> ToastText;
    UPROPERTY() TObjectPtr<UTextBlock> CenterTitle;
    UPROPERTY() TObjectPtr<UTextBlock> CenterBody;
    UPROPERTY() TObjectPtr<UBorder> CenterPanel;
    UPROPERTY() TObjectPtr<UBorder> HUDPanel;
    UPROPERTY() TObjectPtr<UBorder> WavePanel;
    UPROPERTY() TObjectPtr<UBorder> ContextPanel;
    UPROPERTY() TObjectPtr<UBorder> PausePanel;
    UPROPERTY() TObjectPtr<UBorder> ToastPanel;
    UPROPERTY() TObjectPtr<UBorder> Toolbar;
    UPROPERTY() TObjectPtr<UButton> StartButton;
    UPROPERTY() TObjectPtr<UButton> ResumeButton;
    UPROPERTY() TObjectPtr<UButton> PauseButton;
    UPROPERTY() TObjectPtr<UButton> RetryButton;
    UPROPERTY() TObjectPtr<UButton> WaveButton;
    UPROPERTY() TObjectPtr<UButton> UpgradeButton;
    UPROPERTY() TObjectPtr<UButton> BranchAButton;
    UPROPERTY() TObjectPtr<UButton> BranchBButton;
    UPROPERTY() TObjectPtr<UButton> SellButton;
    UPROPERTY() TObjectPtr<UButton> RepairButton;
    UPROPERTY() TObjectPtr<UButton> PriorityButton;
    UPROPERTY() TObjectPtr<UButton> EvolutionButton;
    UPROPERTY() TObjectPtr<UButton> FocusButton;
    UPROPERTY() TObjectPtr<UButton> NextLevelButton;
    UPROPERTY() TObjectPtr<UButton> MenuButton;
    UPROPERTY() TObjectPtr<UButton> DefenseBookButton;
    UPROPERTY() TObjectPtr<UButton> CharacterBookButton;
    UPROPERTY() TObjectPtr<UTextBlock> BranchAValue;
    UPROPERTY() TObjectPtr<UTextBlock> BranchBValue;
    UPROPERTY() TObjectPtr<UTextBlock> BranchAText;
    UPROPERTY() TObjectPtr<UTextBlock> BranchBText;
    UPROPERTY() TObjectPtr<UTextBlock> SellText;
    UPROPERTY() TObjectPtr<UTextBlock> RepairText;
    UPROPERTY() TObjectPtr<UTextBlock> PriorityText;
    UPROPERTY() TArray<TObjectPtr<class UPigstyLevelButton>> LevelButtons;
    UPROPERTY() TObjectPtr<UWidget> LevelGrid;
    UPROPERTY() TObjectPtr<UButton> InspectButton;
    UPROPERTY() TObjectPtr<UButton> CloseInspectButton;
    UPROPERTY() TObjectPtr<UButton> CancelButton;
    UPROPERTY() TObjectPtr<UButton> ControlsButton;
    UPROPERTY() TObjectPtr<UVerticalBox> ControlsBox;
    UPROPERTY() TObjectPtr<UHorizontalBox> EnemyPreview;
    UPROPERTY() TObjectPtr<UProgressBar> StyBar;
    UPROPERTY() TObjectPtr<UProgressBar> WaveBar;
    UPROPERTY() TObjectPtr<UImage> ContextImage;
    UPROPERTY() TObjectPtr<UWidget> CornPulseWidget;
    UPROPERTY() TArray<TObjectPtr<UButton>> BuildButtons;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> Costs;
    UPROPERTY() TArray<TObjectPtr<UPigstySymbol>> CardBadges;
    UPROPERTY() TArray<TObjectPtr<UWidget>> EnemyItems;
    UPROPERTY() TArray<TObjectPtr<UTextBlock>> EnemyCounts;
    UPROPERTY() TMap<FName,TObjectPtr<UTexture2D>> Icons;
    UPROPERTY() TWeakObjectPtr<APigstyGameState> BoundState;
    float CornPulse=0, PhaseAge=0, SummaryAge=100;
    EPigstyPhase LastPhase=EPigstyPhase::Menu;
    bool bControls=false;
    int32 LastCorn=-1;
    FString Summary;
    UTextBlock* Text(class UPanelWidget*,const FString&,int32 Size=16,FLinearColor Color=FLinearColor(.06f,.16f,.10f));
    UButton* Action(class UPanelWidget*,FName Symbol,const FString&,FLinearColor Color,TObjectPtr<UTextBlock>* Caption=nullptr);
    UWidget* Icon(class UPanelWidget*,FName Name,float Size);
    UTexture2D* Texture(FName Name);
    APigstyController* Controller() const;
};

#include "Blueprint/WidgetLayoutLibrary.h"
#include "PigstyPlayer.h"
#include "PigstyFrontend.h"
#include "PigstyWorld.h"
#include "PigstyInfoPresentation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/ButtonSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
    const FLinearColor Ink(.035f,.12f,.075f), Cream(1,.94f,.79f), Green(.035f,.16f,.085f), Gold(1,.66f,.15f), Muted(.12f,.19f,.13f);
    const FName BuildingIcons[]={TEXT("Patch"),TEXT("Launcher"),TEXT("Hay"),TEXT("Mortar"),TEXT("Mud"),TEXT("Hive"),TEXT("Scarecrow")};
    static_assert(sizeof(BuildingIcons)/sizeof(BuildingIcons[0])==PigstyDefenseCount,"Build icons must cover every defense");
    const FName EnemyIcons[]={TEXT("Farmhand"),TEXT("Runner"),TEXT("Heavy"),TEXT("Captain"),TEXT("Priest"),TEXT("Slinger"),TEXT("Saboteur")};
    FSlateBrush Round(FLinearColor Color,float Radius=8,float Border=0)
    {return FSlateRoundedBoxBrush(Color,Radius,Ink,Border);}
    void Pad(UWidget* W,FMargin P)
    {
        if (auto* S=Cast<UVerticalBoxSlot>(W->Slot)) S->SetPadding(P);
        if (auto* S=Cast<UHorizontalBoxSlot>(W->Slot)) {S->SetPadding(P);S->SetVerticalAlignment(VAlign_Center);}
    }
    USizeBox* Sized(UWidgetTree* Tree,UWidget* Child,float Width,float Height=0)
    {
        auto* S=Tree->ConstructWidget<USizeBox>();S->SetWidthOverride(Width);
        if (Height>0) S->SetHeightOverride(Height); S->AddChild(Child);return S;
    }
    void Visible(UWidget* W,bool On) {if(W) W->SetVisibility(On ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);}
}
APigstyController* UPigstyWidget::Controller() const {return Cast<APigstyController>(GetOwningPlayer());}
bool UPigstyWidget::IsPointerOverPanel() const
{
    if(HasUnlockPrompt() || (DetailsShade && DetailsShade->IsVisible()))return true;
    if(Frontend && Frontend->IsOpen())return true;

    for (const UWidget* Panel : {static_cast<UWidget*>(CenterPanel),static_cast<UWidget*>(HUDPanel),static_cast<UWidget*>(WavePanel),
        static_cast<UWidget*>(TaskEntry),static_cast<UWidget*>(TaskPanel),static_cast<UWidget*>(StatsPanel),static_cast<UWidget*>(StatsShade),static_cast<UWidget*>(StatsEntry),static_cast<UWidget*>(ContextPanel),static_cast<UWidget*>(PausePanel),static_cast<UWidget*>(Toolbar),static_cast<UWidget*>(PriorityPopup),static_cast<UWidget*>(MorePopup)})
        if (Panel && Panel->IsVisible() && Panel->IsHovered()) return true;
    return false;
}
float UPigstyWidget::BattleHeaderBottom() const {return WavePanel && WavePanel->IsVisible() ? float(WavePanel->GetCachedGeometry().GetLocalSize().Y)+28 : 80;}
bool UPigstyWidget::IsContextVisible() const {return ContextPanel && ContextPanel->IsVisible();}
UPigstyButton::UPigstyButton(const FObjectInitializer& Initializer) : Super(Initializer) {InitIsFocusable(false);}
UTexture2D* UPigstyWidget::Texture(FName Name)
{
    if (auto* Found=Icons.Find(Name)) return *Found;
    const bool Atlas=Name==TEXT("Crown") || Name==TEXT("Vortex") || Name==TEXT("HealCharges") || Name==TEXT("Rage") || Name==TEXT("Venom") || Name==TEXT("RoyalStar") || Name==TEXT("SpecialtyStatusAtlas");
    const bool bRaster=Name==TEXT("StatusGrowthAtlasV2") || Name==TEXT("StatusCoreAtlas") || Name==TEXT("StatusSupportAtlas") || Atlas || Name==TEXT("Corn") || Name==TEXT("Harvest") || Name==TEXT("Sty") ||
        Name==TEXT("Patch") || Name==TEXT("Launcher") || Name==TEXT("Hay") || Name==TEXT("Mortar") ||
        Name==TEXT("Saboteur") || Name==TEXT("Scarecrow") || Name==TEXT("Hive") || Name==TEXT("Slinger") || Name==TEXT("Mud") || Name==TEXT("Priest") || Name==TEXT("Farmhand") || Name==TEXT("Runner") || Name==TEXT("Heavy") || Name==TEXT("Captain") || Name==TEXT("ShieldMini") || Name==TEXT("StarMini") || Name==TEXT("LevelMap");
    if(!bRaster) return nullptr;
    const FString N=Atlas ? TEXT("SpecialtyStatusAtlas") : Name.ToString();
    auto* Asset=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/UI/%s.%s"),*N,*N));
    Icons.Add(Name,Asset);return Asset;
}
UWidget* UPigstyWidget::Icon(UPanelWidget* Parent,FName Name,float Size)
{
    UWidget* Result;
    if (auto* Asset=Texture(Name))
    {
        auto* I=WidgetTree->ConstructWidget<UImage>();I->SetBrushFromTexture(Asset,true);if(Name==TEXT("LevelMap")){auto B=I->GetBrush();B.ImageSize=FVector2D(1536,1024);I->SetBrush(B);}const FName Names[]={TEXT("Crown"),TEXT("Vortex"),TEXT("HealCharges"),TEXT("Rage"),TEXT("Venom"),TEXT("RoyalStar")};for(int N=0;N<6;++N)if(Name==Names[N]){auto B=I->GetBrush();B.ImageSize=FVector2D(512);B.SetUVRegion(FBox2D(FVector2D((N%3)/3.f,(N/3)/2.f),FVector2D((N%3+1)/3.f,(N/3+1)/2.f)));I->SetBrush(B);}
        I->SetVisibility(ESlateVisibility::HitTestInvisible);Result=I;
    }
    else
    {
        auto* G=WidgetTree->ConstructWidget<UPigstySymbol>();G->Symbol=Name;G->Tint=Ink;G->SetVisibility(ESlateVisibility::HitTestInvisible);Result=G;
    }
    UWidget* Fit=Result;
    if(Cast<UImage>(Result)){auto* Scale=WidgetTree->ConstructWidget<UScaleBox>();Scale->SetStretch(EStretch::ScaleToFit);Scale->AddChild(Result);Fit=Scale;}
    auto* Box=Sized(WidgetTree,Fit,Size,Size); if(Parent) Parent->AddChild(Box);Pad(Box,FMargin(0,0,6,0));return Box;
}
UTextBlock* UPigstyWidget::Text(UPanelWidget* Parent,const FString& Value,int32 Size,FLinearColor Color)
{
    auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(Value));
    T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Size));T->SetColorAndOpacity(Color);
    Parent->AddChild(T);Pad(T,FMargin(0,3));return T;
}
UButton* UPigstyWidget::Action(UPanelWidget* Parent,FName Symbol,const FString& Label,FLinearColor Color,TObjectPtr<UTextBlock>* Caption)
{
    auto* B=WidgetTree->ConstructWidget<UPigstyButton>();FButtonStyle Style;
    const bool Primary=Symbol==TEXT("Play") || Symbol==TEXT("Upgrade");const FLinearColor Fill=Primary ? Color : FLinearColor(.87f,.91f,.82f),Foreground=Primary ? Cream : Ink;
    Style.SetNormal(Round(Fill,8));Style.SetHovered(Round(Primary ? Color*1.12f : FLinearColor(.77f,.85f,.71f),8));Style.SetPressed(Round(Gold,8));
    Style.SetDisabled(Round(FLinearColor(.67f,.7f,.58f),10));
    Style.SetNormalPadding(FMargin(10,7));Style.SetPressedPadding(FMargin(10,8,10,6));B->SetStyle(Style);
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* G=WidgetTree->ConstructWidget<UPigstySymbol>();G->Symbol=Symbol;G->Tint=Foreground;G->SetVisibility(ESlateVisibility::HitTestInvisible);
    if(Texture(Symbol))Icon(Row,Symbol,24);else Row->AddChild(Sized(WidgetTree,G,22,22));
    if(Symbol==TEXT("Upgrade") || Symbol==TEXT("Repair"))Icon(Row,TEXT("Corn"),14);
    if(!Label.IsEmpty() || Caption) {auto* T=Text(Row,Label,16,Foreground);Pad(T,FMargin(9,0,0,0));if(Caption)*Caption=T;T->SetAutoWrapText(true);if(auto* TS=Cast<UHorizontalBoxSlot>(T->Slot))TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));}
    B->AddChild(Row);if(auto* S=Cast<UButtonSlot>(Row->Slot)){S->SetHorizontalAlignment(HAlign_Center);S->SetVerticalAlignment(VAlign_Center);}
    Parent->AddChild(B);Pad(B,FMargin(0,4));return B;
}
TSharedRef<SWidget> UPigstyWidget::RebuildWidget()
{
    StatsSideLines.Empty();StatsFullLines.Empty();StatsSideIcons.Empty();StatsFullIcons.Empty();StatsSideBars.Empty();StatsFullBars.Empty();StatsSideRows.Empty();StatsFullRows.Empty();
    BuildButtons.Empty();Costs.Empty();CardBadges.Empty();EnemyItems.Empty();EnemyCounts.Empty();
    auto* Root=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Root;
    Indicators=WidgetTree->ConstructWidget<UPigstyIndicators>();Indicators->SetOwningPlayer(GetOwningPlayer());
    Indicators->CornIcon=Texture(TEXT("Corn"));Indicators->ShieldIcon=Texture(TEXT("ShieldMini"));Indicators->StarIcon=Texture(TEXT("StarMini"));Indicators->SpecialtyIcons=Texture(TEXT("SpecialtyStatusAtlas"));Indicators->StatusCoreIcons=Texture(TEXT("StatusCoreAtlas"));Indicators->StatusSupportIcons=Texture(TEXT("StatusSupportAtlas"));Indicators->StatusGrowthIcons=Texture(TEXT("StatusGrowthAtlasV2"));for(FName Name:EnemyIcons)Indicators->EnemyPortraits.Add(Texture(Name));Indicators->SetVisibility(ESlateVisibility::HitTestInvisible);Indicators->ForceVolatile(true);
    Indicators->CooperationIcons=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Pigsty/UI/CooperationAtlasV1.CooperationAtlasV1"));
    auto* IndicatorSlot=Root->AddChildToCanvas(Indicators);IndicatorSlot->SetAnchors(FAnchors(0,0,1,1));IndicatorSlot->SetOffsets(FMargin(0));IndicatorSlot->SetZOrder(0);
    auto Panel=[&](FVector2D Anchor,FVector2D Align,FVector2D Position,float Width)->TPair<UBorder*,UVerticalBox*>
    {
        auto* Border=WidgetTree->ConstructWidget<UBorder>();Border->SetBrush(Round(Cream));Border->SetPadding(FMargin(14,10));
        auto* Box=WidgetTree->ConstructWidget<UVerticalBox>();Border->AddChild(Sized(WidgetTree,Box,Width));
        auto* S=Root->AddChildToCanvas(Border);S->SetAnchors(FAnchors(Anchor.X,Anchor.Y));S->SetAlignment(Align);S->SetPosition(Position);S->SetAutoSize(true);S->SetZOrder(10);
        return {Border,Box};
    };
    auto Bar=[&](UPanelWidget* Parent,float Width,float Height,FLinearColor Color)
    {
        auto* B=WidgetTree->ConstructWidget<UProgressBar>();FProgressBarStyle Style;
        Style.SetBackgroundImage(Round(Ink*.7f,4,0));Style.SetFillImage(Round(Color,4,0));B->SetWidgetStyle(Style);B->SetFillColorAndOpacity(FLinearColor::White);
        Parent->AddChild(Sized(WidgetTree,B,Width,Height));return B;
    };
    auto H=Panel({0,0},{0,0},{20,20},172);HUDPanel=H.Key;
    auto* CornRow=WidgetTree->ConstructWidget<UHorizontalBox>();H.Value->AddChild(CornRow);CornPulseWidget=CornRow;
    Icon(CornRow,TEXT("Corn"),32);CornValue=Text(CornRow,TEXT("200"),27);
    auto* HarvestRow=WidgetTree->ConstructWidget<UHorizontalBox>();H.Value->AddChild(HarvestRow);HarvestRowWidget=HarvestRow;
    Icon(HarvestRow,TEXT("Harvest"),26);HarvestHint=Text(HarvestRow,TEXT(""),16,Ink);HarvestHint->SetAutoWrapText(true);
    if(auto* S=Cast<UHorizontalBoxSlot>(HarvestHint->Slot))S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* StyRow=WidgetTree->ConstructWidget<UHorizontalBox>();H.Value->AddChild(StyRow);
    Icon(StyRow,TEXT("Sty"),26);StyValue=Text(StyRow,TEXT(""),12);StyBar=Bar(StyRow,132,8,FLinearColor(.28f,.65f,.30f));
    auto W=Panel({.5f,0},{.5f,0},{0,20},296);WavePanel=W.Key;
    auto* WaveRow=WidgetTree->ConstructWidget<UHorizontalBox>();W.Value->AddChild(WaveRow);
    Icon(WaveRow,TEXT("Flag"),24);WaveValue=Text(WaveRow,TEXT("Wave 1 / 3"),18);
    Pad(WaveValue,FMargin(0,0,16,0));Icon(WaveRow,TEXT("Enemy"),23);EnemyValue=Text(WaveRow,TEXT("12"),18);
    WaveInfoButton=Action(WaveRow,TEXT("Info"),TEXT(""),Green);WaveInfoButton->SetToolTipText(FText::FromString(TEXT("Wave details")));WaveInfoButton->OnClicked.AddDynamic(this,&UPigstyWidget::WaveDetailsClicked);
    WaveBar=Bar(W.Value,296,4,Gold);
    LevelTitle=Text(W.Value,TEXT(""),14,Muted);LevelTitle->SetAutoWrapText(true);
    BeatHint=Text(W.Value,TEXT(""),11,Muted);BeatHint->SetAutoWrapText(true);
    EnemyPreview=WidgetTree->ConstructWidget<UHorizontalBox>();W.Value->AddChild(EnemyPreview);
    for(int32 I=0;I<PigstyInvaderCount;++I)
    {
        auto* Col=WidgetTree->ConstructWidget<UVerticalBox>();auto* Cell=Sized(WidgetTree,Col,40);EnemyPreview->AddChild(Cell);EnemyItems.Add(Cell);
        Icon(Col,EnemyIcons[I],28);auto* Count=Text(Col,TEXT("0"),13);Count->SetJustification(ETextJustify::Center);EnemyCounts.Add(Count);
    }
    WaveButton=Action(W.Value,TEXT("Play"),TEXT("Start"),Green);WaveButton->OnClicked.AddDynamic(this,&UPigstyWidget::NextClicked);
    auto P=Panel({1,0},{1,0},{-20,20},40);PausePanel=P.Key;
    auto* Pause=Action(P.Value,TEXT("Pause"),TEXT(""),Green);PauseButton=Pause;Pause->SetToolTipText(FText::FromString(TEXT("Pause / controls [Esc]")));Pause->OnClicked.AddDynamic(this,&UPigstyWidget::PauseClicked);
    auto B=Panel({.5f,1},{.5f,1},{0,-20},592);Toolbar=B.Key;
    auto* Cards=WidgetTree->ConstructWidget<UHorizontalBox>();B.Value->AddChild(Cards);CastChecked<UVerticalBoxSlot>(Cards->Slot)->SetHorizontalAlignment(HAlign_Center);
    for(int32 I=0;I<PigstyDefenseCount;++I)
    {
        auto* Button=WidgetTree->ConstructWidget<UPigstyButton>();auto* Overlay=WidgetTree->ConstructWidget<UOverlay>();
        auto* Contents=WidgetTree->ConstructWidget<UVerticalBox>();Overlay->AddChild(Contents);
        auto* Pic=Icon(Contents,BuildingIcons[I],48);if(auto* S=Cast<UVerticalBoxSlot>(Pic->Slot))S->SetHorizontalAlignment(HAlign_Center);
        auto* Price=WidgetTree->ConstructWidget<UHorizontalBox>();Contents->AddChild(Price);
        if(auto* S=Cast<UVerticalBoxSlot>(Price->Slot)) S->SetHorizontalAlignment(HAlign_Center);
        Icon(Price,TEXT("Corn"),20);Costs.Add(Text(Price,TEXT("0"),15));
        auto* Key=WidgetTree->ConstructWidget<UTextBlock>();Key->SetText(FText::AsNumber(I+1));Key->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12));Key->SetColorAndOpacity(Ink);
        auto* KS=Overlay->AddChildToOverlay(Key);KS->SetPadding(FMargin(5,0));KS->SetHorizontalAlignment(HAlign_Left);KS->SetVerticalAlignment(VAlign_Top);
        auto* Badge=WidgetTree->ConstructWidget<UPigstySymbol>();Badge->SetVisibility(ESlateVisibility::HitTestInvisible);CardBadges.Add(Badge);
        auto* BS=Overlay->AddChildToOverlay(Sized(WidgetTree,Badge,16,16));BS->SetHorizontalAlignment(HAlign_Right);BS->SetVerticalAlignment(VAlign_Top);
        Button->AddChild(Overlay);auto* Card=Sized(WidgetTree,Button,72,84);Cards->AddChild(Card);Pad(Card,FMargin(3,0));BuildButtons.Add(Button);
    }
    BuildButtons[0]->OnClicked.AddDynamic(this,&UPigstyWidget::PatchClicked);BuildButtons[1]->OnClicked.AddDynamic(this,&UPigstyWidget::LauncherClicked);
    BuildButtons[2]->OnClicked.AddDynamic(this,&UPigstyWidget::HayClicked);BuildButtons[3]->OnClicked.AddDynamic(this,&UPigstyWidget::MortarClicked);
    BuildButtons[4]->OnClicked.AddDynamic(this,&UPigstyWidget::MudClicked);
    BuildButtons[5]->OnClicked.AddDynamic(this,&UPigstyWidget::HiveClicked);
    BuildButtons[6]->OnClicked.AddDynamic(this,&UPigstyWidget::ScarecrowClicked);
    CancelButton=Action(Cards,TEXT("Close"),TEXT(""),Green);CancelButton->SetToolTipText(FText::FromString(TEXT("Cancel [RMB]")));CancelButton->OnClicked.AddDynamic(this,&UPigstyWidget::CancelClicked);
    auto C=Panel({1,1},{1,1},{-20,-20},252);ContextPanel=C.Key;
    auto* ContextRow=WidgetTree->ConstructWidget<UHorizontalBox>();C.Value->AddChild(ContextRow);
    ContextImage=WidgetTree->ConstructWidget<UImage>();auto* ContextFit=WidgetTree->ConstructWidget<UScaleBox>();ContextFit->SetStretch(EStretch::ScaleToFit);ContextFit->AddChild(ContextImage);ContextRow->AddChild(Sized(WidgetTree,ContextFit,36,36));ContextTitle=Text(ContextRow,TEXT(""),14);ContextTitle->SetAutoWrapText(false);Pad(ContextTitle,FMargin(8,0));
    if(auto* S=Cast<UHorizontalBoxSlot>(ContextTitle->Slot))S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    ContextStats=Text(C.Value,TEXT(""),14,Muted);Visible(ContextStats,false);
    ContextHealth=Bar(C.Value,252,6,FLinearColor(.27f,.67f,.32f));
    ContextMetrics=WidgetTree->ConstructWidget<UHorizontalBox>();C.Value->AddChild(ContextMetrics);
    ContextAbilities=WidgetTree->ConstructWidget<UHorizontalBox>();C.Value->AddChild(ContextAbilities);
    auto* Harvest=WidgetTree->ConstructWidget<UHorizontalBox>();C.Value->AddChild(Harvest);ContextHarvestRow=Harvest;Icon(Harvest,TEXT("Clock"),18);ContextHarvest=Text(Harvest,TEXT(""),13);
    UpgradeHintPanel=WidgetTree->ConstructWidget<UBorder>();UpgradeHintPanel->SetBrush(Round(FLinearColor(1,.84f,.38f),6));UpgradeHintPanel->SetPadding(FMargin(9,4));C.Value->AddChild(UpgradeHintPanel);auto* HintRow=WidgetTree->ConstructWidget<UHorizontalBox>();UpgradeHintPanel->SetContent(HintRow);Icon(HintRow,TEXT("Lock"),19);UpgradeHint=Text(HintRow,TEXT(""),12,Ink);UpgradeHint->SetAutoWrapText(true);if(auto* S=Cast<UHorizontalBoxSlot>(UpgradeHint->Slot))S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* MainActions=WidgetTree->ConstructWidget<UHorizontalBox>();C.Value->AddChild(MainActions);
    auto* Footer=WidgetTree->ConstructWidget<UHorizontalBox>();
    TObjectPtr<UTextBlock> UpgradeCaption=nullptr;UpgradeButton=Action(MainActions,TEXT("Upgrade"),TEXT("UPGRADE"),Green,&UpgradeCaption);UpgradeText=UpgradeCaption;
    UpgradeButton->OnClicked.AddDynamic(this,&UPigstyWidget::UpgradeClicked);
    BranchAButton=Action(MainActions,TEXT("Upgrade"),TEXT(""),Green,&BranchAText);BranchAButton->OnClicked.AddDynamic(this,&UPigstyWidget::BranchAClicked);
    BranchBButton=Action(MainActions,TEXT("Upgrade"),TEXT(""),Green,&BranchBText);BranchBButton->OnClicked.AddDynamic(this,&UPigstyWidget::BranchBClicked);
    EvolutionButton=Action(MainActions,TEXT("Upgrade"),TEXT("EVOLVE 240  [E]"),Green);EvolutionButton->OnClicked.AddDynamic(this,&UPigstyWidget::UpgradeClicked);
    FocusButton=Action(C.Value,TEXT("Inspect"),TEXT("LOCK TARGET  [Q]"),Green);FocusButton->OnClicked.AddDynamic(this,&UPigstyWidget::FocusClicked);
    PriorityButton=Action(Footer,TEXT("Focus"),TEXT(""),Green,&PriorityText);PriorityButton->OnClicked.AddDynamic(this,&UPigstyWidget::PriorityClicked);
    SellButton=Action(C.Value,TEXT("Corn"),TEXT(""),Green,&SellText);SellButton->OnClicked.AddDynamic(this,&UPigstyWidget::SellClicked);
    RepairButton=Action(MainActions,TEXT("Repair"),TEXT(""),Green,&RepairText);RepairButton->OnClicked.AddDynamic(this,&UPigstyWidget::RepairClicked);
    auto T=Panel({.5f,1},{.5f,1},{0,-192},380);ToastPanel=T.Key;ToastPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
    ToastText=Text(T.Value,TEXT(""),16);ToastText->SetJustification(ETextJustify::Center);ToastText->SetAutoWrapText(true);
    C.Value->AddChild(Footer);
    DetailsButton=Action(Footer,TEXT("Info"),TEXT(""),Green);DetailsButton->SetToolTipText(FText::FromString(TEXT("Details")));DetailsButton->OnClicked.AddDynamic(this,&UPigstyWidget::DetailsClicked);
    InspectButton=Action(Footer,TEXT("Inspect"),TEXT(""),Green);InspectButton->SetToolTipText(FText::FromString(TEXT("Close-up [F]")));InspectButton->OnClicked.AddDynamic(this,&UPigstyWidget::InspectClicked);
    MoreButton=Action(Footer,TEXT("More"),TEXT(""),Green);MoreButton->SetToolTipText(FText::FromString(TEXT("More")));MoreButton->OnClicked.AddDynamic(this,&UPigstyWidget::MoreClicked);
    CloseInspectButton=Action(Footer,TEXT("Close"),TEXT(""),Green);CloseInspectButton->OnClicked.AddDynamic(this,&UPigstyWidget::CloseInspectClicked);
    auto M=Panel({.5f,.46f},{.5f,.5f},{0,0},620);CenterPanel=M.Key;
    auto* Logo=Icon(M.Value,TEXT("Sty"),82);if(auto* S=Cast<UVerticalBoxSlot>(Logo->Slot))S->SetHorizontalAlignment(HAlign_Center);
    CenterTitle=Text(M.Value,TEXT("PIGSTY PANIC"),30);CenterTitle->SetJustification(ETextJustify::Center);
    CenterBody=Text(M.Value,TEXT("Two paths. Ten levels. One pigsty."),15,Muted);CenterBody->SetAutoWrapText(true);CenterBody->SetJustification(ETextJustify::Center);
    StartButton=Action(M.Value,TEXT("Play"),TEXT("Continue"),Green);StartButton->OnClicked.AddDynamic(this,&UPigstyWidget::StartClicked);
    LevelGrid=nullptr;LevelButtons.Empty();
    ResumeButton=Action(M.Value,TEXT("Play"),TEXT("Resume"),Green);ResumeButton->OnClicked.AddDynamic(this,&UPigstyWidget::ResumeClicked);
    RetryButton=Action(M.Value,TEXT("Restart"),TEXT("Retry"),Green);RetryButton->OnClicked.AddDynamic(this,&UPigstyWidget::RestartClicked);
    NextLevelButton=Action(M.Value,TEXT("Play"),TEXT("Next"),Green);NextLevelButton->OnClicked.AddDynamic(this,&UPigstyWidget::NextLevelClicked);
    MenuButton=Action(M.Value,TEXT("Flag"),TEXT("Levels"),Green);MenuButton->OnClicked.AddDynamic(this,&UPigstyWidget::MenuClicked);
    DefenseBookButton=Action(M.Value,TEXT("Inspect"),TEXT("Towers"),Green);DefenseBookButton->OnClicked.AddDynamic(this,&UPigstyWidget::DefenseBookClicked);
    CharacterBookButton=Action(M.Value,TEXT("Enemy"),TEXT("People"),Green);CharacterBookButton->OnClicked.AddDynamic(this,&UPigstyWidget::CharacterBookClicked);
    ControlsButton=Action(M.Value,TEXT("Help"),TEXT("Controls"),Green);ControlsButton->OnClicked.AddDynamic(this,&UPigstyWidget::ControlsClicked);
    ControlsBox=WidgetTree->ConstructWidget<UVerticalBox>();M.Value->AddChild(ControlsBox);
    Text(ControlsBox,TEXT("WASD / arrows    Move\nMouse wheel    Zoom\n1 - 7    Build\nLMB    Place / select\nRMB    Cancel / return\nF    Close-up\nE    Upgrade    |    Space    Next wave"),14);
    auto* Quit=Action(M.Value,TEXT("Quit"),TEXT("Quit"),Green);Quit->OnClicked.AddDynamic(this,&UPigstyWidget::QuitClicked);
    Frontend=WidgetTree->ConstructWidget<UPigstyFrontend>();Frontend->SetOwningPlayer(GetOwningPlayer());
    auto* FS=Root->AddChildToCanvas(Frontend);FS->SetAnchors(FAnchors(0,0,1,1));FS->SetOffsets(FMargin(0));FS->SetZOrder(100);Frontend->SetVisibility(ESlateVisibility::Collapsed);
    BuildUnlockModal(Root);
    BuildInfoLayers(Root);
    Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);BuildStatsLayers(Root);BuildTaskLayers(Root);
    return Super::RebuildWidget();
}
void UPigstyWidget::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta);auto* PC=Controller();auto* G=PC ? PC->Game() : nullptr;
    if(!G || !G->State() || !G->Balance || !G->Sty || !CornValue)return;
    auto* State=G->State();if(BoundState.Get()!=State){BoundState=State;LastCorn=State->Corn;State->OnPatchHarvested.AddUniqueDynamic(this,&UPigstyWidget::PatchHarvested);State->OnHarvestSettled.AddUniqueDynamic(this,&UPigstyWidget::HarvestSettled);State->OnCornChanged.AddUniqueDynamic(this,&UPigstyWidget::CornChanged);}
    const auto Phase=State->Phase;const bool Menu=Phase==EPigstyPhase::Menu,End=Phase==EPigstyPhase::Won || Phase==EPigstyPhase::Lost,Won=Phase==EPigstyPhase::Won,Prepare=Phase==EPigstyPhase::Preparing;
    const bool Inspect=PC->bInspecting,Paused=PC->IsPaused(),ManualPause=Paused && !Inspect && !PC->bDetailsOpen && !PC->bStatsDetails && !(G->bSmoke && G->SmokeScenario==TEXT("telemetry-preview"));
    UpdateStatsLayers(Delta);
    if(Phase!=LastPhase){LastPhase=Phase;PhaseAge=0;bControls=false;}else PhaseAge+=Delta;
    CornPulse=FMath::Max(0.f,CornPulse-Delta*3);SummaryAge+=Delta;
    CornPulseWidget->SetRenderTransformPivot(FVector2D(.5f,.5f));CornPulseWidget->SetRenderScale(FVector2D(1+CornPulse*.07f));
    CornValue->SetText(FText::FromString(PigstyRules::CornText(State->Corn)));StyValue->SetText(FText::FromString(FString::Printf(TEXT("%.0f / %.0f"),G->Sty->Health->Current,G->Sty->Health->Maximum)));
    const float HP=G->Sty->Health->Current/G->Sty->Health->Maximum;StyBar->SetPercent(HP);StyBar->SetFillColorAndOpacity(HP<.3f ? FLinearColor(.85f,.22f,.15f) : FLinearColor(.28f,.65f,.3f));
    int32 Ready=0;for(APigstyCorn* C:G->Pickups)if(C && !C->IsCollected())Ready+=C->Value;
    float Next=MAX_flt;for(APigstyDefense* D:G->Defenses)if(D && D->Kind==EDefenseKind::CornPatch && D->Health->IsAlive())Next=FMath::Min(Next,D->NextProduction());
    HarvestHint->SetText(FText::AsNumber(Ready));Visible(HarvestRowWidget,Ready>0);HarvestRowWidget->SetToolTipText(FText::FromString(TEXT("Ready to collect")));
    HUDPanel->SetToolTipText(FText::FromString(FString::Printf(TEXT("Pigsty %g / %g"),G->Sty->Health->Current,G->Sty->Health->Maximum)));
    const int32 Index=FMath::Clamp(Prepare ? State->Wave : State->Wave-1,0,G->LevelWaves().Num()-1);const auto& W=G->LevelWaves()[Index];const int32 Remaining=State->LivingInvaders+State->RemainingToSpawn;
    WaveValue->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"),Prepare ? State->Wave+1 : State->Wave,G->LevelWaves().Num())));
    WavePanel->SetToolTipText(FText::FromString(FString::Printf(TEXT("Level %d / Wave %d"),State->CurrentLevel,Index+1)));
    EnemyValue->SetText(FText::AsNumber(Prepare ? W.Total() : Remaining));WaveBar->SetPercent(Prepare ? 0 : FMath::Clamp(1.f-float(State->RemainingToSpawn)/W.Total(),0.f,1.f));WaveBar->SetToolTipText(FText::FromString(TEXT("Wave deployment")));
    const auto Cue=G->NextWaveCue();const bool CueOn=Cue.Lane!=INDEX_NONE && (Prepare || Cue.Seconds<=10 || Cue.BossBlocked);
    FString CueText;if(CueOn)CueText=Cue.BossBlocked ? FString::Printf(TEXT("G%d / Boss relay"),Cue.Lane+1) : Prepare ? FString::Printf(TEXT("G%d"),Cue.Lane+1) : FString::Printf(TEXT("G%d / %.0fs"),Cue.Lane+1,Cue.Seconds);
    BeatHint->SetText(FText::FromString(CueText));Visible(BeatHint,CueOn);
    int Counts[PigstyInvaderCount]={};for(const auto& Entry:Cue.Entries)++Counts[int(Entry.Kind)];int Shown=0;
    for(int I=0;I<PigstyInvaderCount;++I){const bool Show=CueOn && Counts[I]>0 && Shown<3;Visible(EnemyItems[I],Show);if(Show)++Shown;EnemyCounts[I]->SetText(FText::AsNumber(Counts[I]));EnemyItems[I]->SetToolTipText(G->Balance->Invader(EInvaderKind(I)).Name);}
    Visible(EnemyPreview,CueOn && !Inspect);Visible(WaveButton,Prepare && !Inspect);Visible(HUDPanel,!Menu);Visible(WavePanel,!Menu && !End);Visible(PausePanel,G->IsPlayable() && !Paused);Visible(Toolbar,G->IsPlayable() && !Paused);Visible(CancelButton,PC->bBuilding);
    const TCHAR* Descriptions[]={TEXT("Timed harvest during battle; walk near corn to collect"),TEXT("Focused single-target fire"),TEXT("Blocks humans on a path"),TEXT("Slow blast: strong center, weak edge"),TEXT("Persistent area slow"),TEXT("Damage over time + reduced healing"),TEXT("Taunts enemies up to its level; HP pays for taunts and projectile defenses")};
    for(int I=0;I<PigstyDefenseCount;++I)
    {
        const auto Kind=static_cast<EDefenseKind>(I);const auto& S=G->Balance->Defense(Kind);const bool Unlocked=G->DefenseUnlocked(Kind),Affordable=Unlocked && State->Corn>=S.Cost,Active=PC->bBuilding && PC->SelectedKind==Kind;
        const FLinearColor Color=Active ? Gold : Affordable ? FLinearColor(1,.98f,.88f) : FLinearColor(.74f,.75f,.65f);FButtonStyle Style;Style.SetNormal(Round(Color,7,Active ? 2 : 0));Style.SetHovered(Round(Color,9,3));Style.SetPressed(Round(Color*.85f,9,3));Style.SetNormalPadding(FMargin(5));Style.SetPressedPadding(FMargin(5,6,5,4));BuildButtons[I]->SetStyle(Style);
        Costs[I]->SetText(FText::FromString(Unlocked ? FString::FromInt(S.Cost) : FString::Printf(TEXT("L%d"),S.UnlockLevel)));Costs[I]->SetColorAndOpacity(Affordable ? Ink : Muted);
        CardBadges[I]->Symbol=Active ? TEXT("Check") : TEXT("Lock");Visible(CardBadges[I],Active || !Unlocked);
        FString Tip=S.Name.ToString();if(!Unlocked)Tip+=FString::Printf(TEXT(" / Clear L%d"),S.UnlockLevel-1);else if(!Affordable)Tip+=FString::Printf(TEXT(" / Need %d"),S.Cost-State->Corn);BuildButtons[I]->SetToolTipText(FText::FromString(Tip));

    }
    auto* D=PC->SelectedDefense.Get();auto* Enemy=PC->SelectedInvader.Get();if(Enemy && !Enemy->IsAlive()){PC->SelectedInvader.Reset();Enemy=nullptr;}
    Visible(ContextPanel,(D || Enemy) && G->IsPlayable() && !ManualPause && !PC->bBuilding);
    for(UWidget* ActionWidget:TArray<UWidget*>{EvolutionButton.Get(),FocusButton.Get(),UpgradeHintPanel.Get(),UpgradeButton.Get(),BranchAButton.Get(),BranchBButton.Get(),SellButton.Get(),RepairButton.Get(),PriorityButton.Get(),InspectButton.Get(),CloseInspectButton.Get()})Visible(ActionWidget,false);
    if(D)
    {
        const auto& S=D->Spec();const auto V=D->Stats();ContextImage->SetBrushFromTexture(Texture(BuildingIcons[int(D->Kind)]),true);
        ContextTitle->SetText(FText::FromString(FString::Printf(TEXT("%s\nLV. %d%s"),*S.Name.ToString(),D->Level,D->Level==3 ? D->Branch==1 ? TEXT("") : TEXT("") : TEXT(""))));
        ContextHarvest->SetText(FText::FromString(D->Kind==EDefenseKind::CornPatch ? FString::Printf(TEXT("%.1fs"),D->NextProduction()) : TEXT("")));
        const bool Close=PC->GetPawn() && FVector::DistSquared2D(D->GetActorLocation(),PC->GetPawn()->GetActorLocation())<=FMath::Square(G->Balance->BuildRange);
        if(auto* Row=Cast<UPanelWidget>(EvolutionButton->GetChildAt(0)))for(UWidget* Child:Row->GetAllChildren())if(auto* T=Cast<UTextBlock>(Child))T->SetText(FText::FromString(FString::FromInt(D->EvolutionPrice())));
        Visible(EvolutionButton,!Inspect && D->EvolutionPrice()>0);EvolutionButton->SetIsEnabled(!Paused && Close && State->Corn>=D->EvolutionPrice() && G->UnlockedLevel()>=D->EvolutionUnlock());EvolutionButton->SetToolTipText(FText::FromString(G->UnlockedLevel()<D->EvolutionUnlock() ? FString::Printf(TEXT("Clear L%d"),D->EvolutionUnlock()-1) : TEXT("Evolve")));
        Visible(FocusButton,!Inspect && D->CanManualTarget());
        if(auto* Row=Cast<UPanelWidget>(FocusButton->GetChildAt(0)))for(UWidget* Child:Row->GetAllChildren())if(auto* T=Cast<UTextBlock>(Child))T->SetText(FText::FromString(D->FocusTarget.IsValid() ? TEXT("Clear target") : PC->bPickingTarget ? TEXT("Choose target") : TEXT("Lock target")));
        if(D->Kind==EDefenseKind::MudSprinkler){Visible(PriorityButton,!Inspect);PriorityText->SetText(FText::FromString(D->bMudPrefersOil ? TEXT("JET: WASH OIL") : TEXT("JET: DOUSE FIRE")));}
        const int32 RepairCost=D->RepairCost();Visible(RepairButton,D->IsBarricade() && (RepairCost>0 || D->RepairCooldown>0) && !Inspect);
        const FString RepairPrice=RepairCost>0 ? FString::Printf(TEXT(" %d"),RepairCost) : FString();RepairText->SetText(FText::FromString((D->RepairCooldown>0 ? FString::Printf(TEXT("%.0fs"),FMath::CeilToFloat(D->RepairCooldown)) : RepairPrice.TrimStartAndEnd())));
        RepairButton->SetIsEnabled(!Paused && Close && RepairCost>0 && D->RepairCooldown<=0 && State->Corn>=RepairCost);RepairButton->SetToolTipText(FText::FromString(!Close ? TEXT("Move closer to repair") : TEXT("Repair / 12s cooldown")));
        Visible(UpgradeButton,!Inspect && D->Level==1);UpgradeButton->SetIsEnabled(!Paused && Close && State->Corn>=S.UpgradeCost);UpgradeText->SetText(FText::FromString(FString::FromInt(S.UpgradeCost)));
        const bool Specials=D->Level==2 && !Inspect;Visible(BranchAButton,Specials);Visible(BranchBButton,Specials);const bool CanSpecial=G->SpecialtyUnlocked(D->Kind);
        FString UpgradeReason;const int NextPrice=D->Level==1 ? S.UpgradeCost : D->Level==2 ? FMath::Min(S.StagePrice(3,1),S.StagePrice(3,2)) : D->EvolutionPrice();if(!Inspect && NextPrice>0){if(D->Level==2 && !CanSpecial)UpgradeReason=FString::Printf(TEXT("Clear L%d"),S.SpecialtyUnlockLevel-1);else if(D->Level>=3 && G->UnlockedLevel()<D->EvolutionUnlock())UpgradeReason=FString::Printf(TEXT("Clear L%d"),D->EvolutionUnlock()-1);else if(!Close)UpgradeReason=TEXT("Within 6m");else if(State->Corn<NextPrice)UpgradeReason=TEXT("Need ")+PigstyRules::CornText(NextPrice-State->Corn);}if(!Inspect && UpgradeReason.IsEmpty() && RepairCost>0){if(!Close)UpgradeReason=TEXT("Within 6m");else if(State->Corn<RepairCost)UpgradeReason=TEXT("Need ")+PigstyRules::CornText(RepairCost-State->Corn);}
        Visible(UpgradeHintPanel,!UpgradeReason.IsEmpty());UpgradeHint->SetText(FText::FromString(UpgradeReason));
        for(UButton* Button:{BranchAButton.Get(),BranchBButton.Get()}){Button->SetIsEnabled(CanSpecial && Close && State->Corn>=S.StagePrice(3,Button==BranchAButton.Get() ? 1 : 2) && !Paused);Button->SetToolTipText(FText::FromString(!CanSpecial ? FString::Printf(TEXT("Unlock after level %d"),S.SpecialtyUnlockLevel-1) : !Close ? TEXT("Move closer") : TEXT("Permanent choice for this building")));}
        BranchAText->SetText(FText::FromString(PigstyInfo::ShortBranch(D->Kind,1)));BranchBText->SetText(FText::FromString(PigstyInfo::ShortBranch(D->Kind,2)));
        BranchAValue->SetText(FText::AsNumber(S.StagePrice(3,1)));BranchBValue->SetText(FText::AsNumber(S.StagePrice(3,2)));
        for(UTextBlock* Caption:{BranchAText.Get(),BranchBText.Get(),BranchAValue.Get(),BranchBValue.Get()})Caption->SetColorAndOpacity(CanSpecial && Close && State->Corn>=S.StagePrice(3,(Caption==BranchAText.Get() || Caption==BranchAValue.Get()) ? 1 : 2) ? Cream : Ink);
        const bool Shooter=D->Kind==EDefenseKind::CornLauncher || D->Kind==EDefenseKind::PumpkinMortar || D->Kind==EDefenseKind::Beehive || D->Kind==EDefenseKind::MudSprinkler;Visible(PriorityButton,Shooter && !Inspect);const TCHAR* Priorities[]={TEXT("FIRST"),TEXT("HEAVY"),TEXT("SUPPORT"),TEXT("LOW HP"),TEXT("NEAREST"),TEXT("BOSS")};PriorityText->SetText(FText::FromString(FString(TEXT("TARGET: "))+Priorities[int(D->Priority)]));
        Visible(SellButton,Prepare && !Inspect);SellText->SetText(FText::FromString(FString::Printf(TEXT("Sell +%d"),FMath::FloorToInt(D->Investment*.6f))));Visible(InspectButton,!Inspect);
    }
    if(Enemy)
    {
        ContextImage->SetBrushFromTexture(Texture(EnemyIcons[int(Enemy->Kind)]),true);Visible(ContextHarvest,false);Visible(InspectButton,!Inspect);

    }
    Visible(CloseInspectButton,Inspect);FString Toast=SummaryAge<3 ? Summary : PC->NoticeUntil>G->GetWorld()->GetTimeSeconds() ? PC->Notice : TEXT("");
    const bool ToastOn=!Toast.IsEmpty() && !Menu && !Paused && (!End || PhaseAge<1.25f);ToastPanel->SetVisibility(ToastOn ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);ToastText->SetText(FText::FromString(Toast));
    const bool ShowEnd=End && (!Won || PhaseAge>=1.25f) && G->PendingUnlockLevel()==0;Visible(CenterPanel,Menu || ManualPause || ShowEnd);Visible(StartButton,Menu);Visible(LevelGrid,Menu);Visible(ResumeButton,ManualPause && !End);Visible(RetryButton,!Menu && !Inspect);Visible(NextLevelButton,ShowEnd && Won && State->CurrentLevel<G->Balance->Levels.Num());Visible(MenuButton,!Menu && !Inspect);Visible(ControlsButton,Menu || ManualPause);Visible(ControlsBox,bControls && (Menu || ManualPause));
    for(int I=0;I<LevelButtons.Num();++I){auto* Button=LevelButtons[I].Get();const bool Open=I+1<=G->UnlockedLevel(),Done=G->ProgressSave->Completed.Contains(I+1);Button->SetIsEnabled(Open);FButtonStyle Style;Style.SetNormal(Round(Open ? Done ? FLinearColor(.75f,.88f,.67f) : Cream : FLinearColor(.65f,.7f,.61f),8,1));Style.SetHovered(Round(Gold,8,2));Style.SetDisabled(Round(FLinearColor(.65f,.7f,.61f),8,1));Style.SetNormalPadding(FMargin(8));Style.SetPressedPadding(FMargin(8));Button->SetStyle(Style);Button->Caption->SetText(FText::FromString(FString::Printf(TEXT("%d  %s%s"),I+1,*G->Balance->Levels[I].Title.ToString(),Open ? Done ? TEXT("  / CLEAR") : TEXT("") : TEXT("  / LOCKED"))));Button->SetToolTipText(G->Balance->Levels[I].Tactic);}
    Visible(DefenseBookButton,ManualPause);Visible(CharacterBookButton,ManualPause);
    if(Menu && Frontend && !Frontend->IsOpen())Frontend->Open(EPigstyPage::Home);
    if(Frontend && Frontend->IsOpen())for(UWidget* PanelToHide:TArray<UWidget*>{HUDPanel.Get(),WavePanel.Get(),ContextPanel.Get(),PausePanel.Get(),Toolbar.Get(),CenterPanel.Get(),ToastPanel.Get(),Indicators.Get()})Visible(PanelToHide,false);else Visible(Indicators,!Menu);
    if(Menu){CenterTitle->SetText(FText::FromString(TEXT("PIGSTY PANIC")));CenterBody->SetText(FText::FromString(TEXT("Choose a level. Grow your defense.")));}
    else if(End){CenterTitle->SetText(FText::FromString(Won ? State->CurrentLevel==G->Balance->Levels.Num() ? TEXT("Complete") : TEXT("Cleared") : TEXT("Defeat")));CenterBody->SetText(FText::FromString(FString::Printf(TEXT("%02d  /  %d:%d"),State->CurrentLevel,State->Wave,G->LevelWaves().Num())));}
    else {CenterTitle->SetText(FText::FromString(TEXT("Paused")));CenterBody->SetText(FText::GetEmpty());}
    UpdateInfoLayers(Delta);
    UpdateUnlockModal(Delta);
    UpdateTaskLayers(Delta);
}
void UPigstyWidget::NativeDestruct()
{
    if(BoundState.IsValid()){BoundState->OnPatchHarvested.RemoveAll(this);BoundState->OnHarvestSettled.RemoveAll(this);BoundState->OnCornChanged.RemoveAll(this);}
    Super::NativeDestruct();
}
void UPigstyWidget::PatchHarvested(APigstyDefense* Patch,int32 Amount){++HarvestNotifications;if(Indicators && Patch)Indicators->AddHarvest(Patch->GetActorLocation()+FVector(0,0,130),Amount);}
void UPigstyWidget::HarvestSettled(int32 Harvest,int32 Reward){Summary=FString::Printf(TEXT("+%d"),Reward);SummaryAge=0;}
void UPigstyWidget::CornChanged(int32 Corn){if(LastCorn>=0 && Corn>LastCorn)CornPulse=1;LastCorn=Corn;}
void UPigstyWidget::StartClicked(){if(auto* P=Controller())P->Game()->LaunchLevel(P->Game()->UnlockedLevel());}
void UPigstyWidget::NextClicked(){if(auto* P=Controller())P->NextWave();}
void UPigstyWidget::RestartClicked(){if(auto* P=Controller())P->Game()->RestartMatch();}
void UPigstyWidget::ResumeClicked(){if(auto* P=Controller())P->TogglePause();}
void UPigstyWidget::PauseClicked(){if(auto* P=Controller())P->TogglePause();}
void UPigstyWidget::ControlsClicked(){bControls=!bControls;}
void UPigstyWidget::CancelClicked(){if(auto* P=Controller())P->CancelBuild();}
void UPigstyWidget::QuitClicked(){if(auto* P=Controller())UKismetSystemLibrary::QuitGame(this,P,EQuitPreference::Quit,false);}
void UPigstyWidget::PatchClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::CornPatch);}
void UPigstyWidget::LauncherClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::CornLauncher);}
void UPigstyWidget::HayClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::HayBarricade);}
void UPigstyWidget::MortarClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::PumpkinMortar);}
void UPigstyWidget::UpgradeClicked(){if(auto* P=Controller())P->Upgrade();}

void UPigstyWidget::MudClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::MudSprinkler);}
void UPigstyWidget::InspectClicked(){if(auto* P=Controller())P->Inspect(P->InspectTarget());}
void UPigstyWidget::CloseInspectClicked(){if(auto* P=Controller())P->CloseInspect();}

void UPigstyLevelButton::Choose(){if(auto* PC=Cast<APigstyController>(GetWorld()->GetFirstPlayerController()))if(PC->Game())PC->Game()->LaunchLevel(Number);}
void UPigstyWidget::HiveClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::Beehive);}
void UPigstyWidget::ScarecrowClicked(){if(auto* P=Controller())P->SelectBuild(EDefenseKind::Scarecrow);}
void UPigstyWidget::BranchAClicked(){if(auto* P=Controller())P->Specialize(1);}
void UPigstyWidget::BranchBClicked(){if(auto* P=Controller())P->Specialize(2);}
void UPigstyWidget::SellClicked(){CloseContextPopup();if(auto* P=Controller())P->SellSelected();}
void UPigstyWidget::RepairClicked(){if(auto* P=Controller())P->RepairSelected();}
void UPigstyWidget::PriorityClicked(){if(auto* P=Controller()){if(P->IsPaused())return;if(P->SelectedDefense.IsValid() && P->SelectedDefense->Kind==EDefenseKind::MudSprinkler){P->CyclePriority();return;}const bool Show=!PriorityPopup->IsVisible();CloseContextPopup();PriorityPopup->SetVisibility(Show ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);}}
void UPigstyWidget::NextLevelClicked(){if(auto* P=Controller())P->Game()->LaunchLevel(P->Game()->State()->CurrentLevel+1);}
void UPigstyWidget::MenuClicked(){if(Frontend)Frontend->Open(EPigstyPage::Levels);}
void UPigstyWidget::DefenseBookClicked(){if(Frontend)Frontend->Open(EPigstyPage::Defenses);}
void UPigstyWidget::CharacterBookClicked(){if(Frontend)Frontend->Open(EPigstyPage::Characters);}
bool UPigstyWidget::FrontendBack(){if(Frontend && Frontend->IsOpen()){Frontend->Back();return true;}return false;}

void UPigstyWidget::FocusClicked(){CloseContextPopup();if(auto* P=Controller())P->PickHiveTarget();}

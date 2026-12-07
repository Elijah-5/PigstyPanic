#include "PigstyFrontend.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "PigstyInfoPresentation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/ScrollBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"

namespace {
const FLinearColor FrontCream(1,.96f,.85f),FrontGreen(.16f,.36f,.23f),FrontGold(1,.78f,.29f),FrontInk(.07f,.18f,.12f);
const FName TowerPics[]={TEXT("Patch"),TEXT("Launcher"),TEXT("Hay"),TEXT("Mortar"),TEXT("Mud"),TEXT("Hive"),TEXT("Scarecrow")};
static_assert(sizeof(TowerPics)/sizeof(TowerPics[0])==PigstyDefenseCount,"Catalog icons must cover every defense");
const FName PersonPics[]={TEXT("Sty"),TEXT("Farmhand"),TEXT("Runner"),TEXT("Heavy"),TEXT("Captain"),TEXT("Priest"),TEXT("Slinger"),TEXT("Saboteur")};
const TCHAR* CatalogRoles[]={TEXT("Steady front-line pressure. Cover both paths."),TEXT("Fast breakthrough attacker. Slow it down and protect weak flanks."),TEXT("Shares a finite shield with three allies. Focus fire to break it."),TEXT("Boosts allied damage and speed on the same route. Prioritize support."),TEXT("Heals three wounded allies, never itself or shields. Bee stings suppress healing."),TEXT("Attacks barricades and the sty from 4.5 m. Do not rely only on hay."),TEXT("Keeps to the road and throws fire cans at nearby buildings. Prefers corn patches. Eliminate it during the orange warning to interrupt its throw.")};
USizeBox* FrontSize(UWidgetTree* Tree,UWidget* Child,float W,float H=0){auto* B=Tree->ConstructWidget<USizeBox>();B->SetWidthOverride(W);if(H>0)B->SetHeightOverride(H);B->AddChild(Child);return B;}
APigstyGameMode* FrontGame(const UUserWidget* W){auto* P=Cast<APigstyController>(W->GetOwningPlayer());return P ? P->Game() : nullptr;}
}
UPigstyPoseCombo::UPigstyPoseCombo(const FObjectInitializer& Initializer):Super(Initializer){InitFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),15));InitForegroundColor(FrontInk);InitIsFocusable(false);}
void UPigstyFrontend::AnimationChosen(FString Option,ESelectInfo::Type Selection)
{
    const TCHAR* Names[]={TEXT("Idle"),TEXT("Walking"),TEXT("Attack"),TEXT("Block 8"),TEXT("Running"),TEXT("Block 10"),TEXT("Skill")};for(int I=0;I<7;++I)if(Option==Names[I]){Choose(TEXT("Pose"),I);return;}
}
void UPigstyNavButton::Choose(){if(OwnerPage)OwnerPage->Choose(Action,Value);}
UTextBlock* UPigstyFrontend::Text(UPanelWidget* Parent,const FString& S,int32 Size,FLinearColor Color)
{
    auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(S));T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Size));T->SetColorAndOpacity(Color);T->SetAutoWrapText(true);Parent->AddChild(T);
    if(auto* V=Cast<UVerticalBoxSlot>(T->Slot))V->SetPadding(FMargin(0,5));return T;
}
UPigstyNavButton* UPigstyFrontend::Button(UPanelWidget* Parent,const FString& S,FName A,int32 V,bool Enabled,bool Active)
{
    auto* B=WidgetTree->ConstructWidget<UPigstyNavButton>();B->OwnerPage=this;B->Action=A;B->Value=V;B->SetIsEnabled(Enabled);
    const bool Primary=A==TEXT("Continue") || A==TEXT("Start") || A==TEXT("Demo");
    const FLinearColor Normal=Active ? FrontGold : Primary ? FrontGreen : A==TEXT("Entry") || A==TEXT("Back") ? FLinearColor(1,1,1,0) : FLinearColor(.94f,.96f,.92f);
    FButtonStyle Style;Style.SetNormal(FSlateRoundedBoxBrush(Normal,6.f));Style.SetHovered(FSlateRoundedBoxBrush(Primary ? FLinearColor(.22f,.44f,.29f) : FLinearColor(.82f,.89f,.80f),6.f));Style.SetPressed(FSlateRoundedBoxBrush(FrontGold,6.f));Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(.87f,.89f,.85f),6.f));Style.SetNormalPadding(FMargin(15,11));Style.SetPressedPadding(FMargin(15,12,15,10));B->SetStyle(Style);
    auto* Label=WidgetTree->ConstructWidget<UTextBlock>();Label->SetText(FText::FromString(S));Label->SetAutoWrapText(true);Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),15));Label->SetColorAndOpacity(Primary && !Active ? FrontCream : FrontInk);B->AddChild(Label);Parent->AddChild(B);
    if(auto* Slot=Cast<UVerticalBoxSlot>(B->Slot))Slot->SetPadding(FMargin(0,6));if(auto* HSlot=Cast<UHorizontalBoxSlot>(B->Slot))HSlot->SetPadding(FMargin(6,4));B->OnClicked.AddDynamic(B,&UPigstyNavButton::Choose);return B;
}
UWidget* UPigstyFrontend::Picture(FName Name,float Size,bool Silhouette)
{
    auto* I=WidgetTree->ConstructWidget<UImage>();if(auto* T=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Pigsty/UI/%s.%s"),*Name.ToString(),*Name.ToString())))I->SetBrushFromTexture(T,true);
    auto Brush=I->GetBrush();if(Name==TEXT("LevelMap"))Brush.ImageSize=FVector2D(1536,1024);else if(Name==TEXT("DefenseBook"))Brush.ImageSize=FVector2D(1312,1199);I->SetBrush(Brush);
    I->SetColorAndOpacity(Silhouette ? FLinearColor(.07f,.15f,.11f) : FLinearColor::White);
    auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);Fit->AddChild(I);return FrontSize(WidgetTree,Fit,Size,Size);
}
TSharedRef<SWidget> UPigstyFrontend::RebuildWidget()
{
    auto* Layers=WidgetTree->ConstructWidget<UOverlay>();WidgetTree->RootWidget=Layers;
    auto* Backdrop=WidgetTree->ConstructWidget<UBorder>();Backdrop->SetBrushColor(FLinearColor(.93f,.95f,.90f));Layers->AddChildToOverlay(Backdrop);
    HomeArtwork=WidgetTree->ConstructWidget<UScaleBox>();HomeArtwork->SetStretch(EStretch::ScaleToFill);HomeArtwork->SetClipping(EWidgetClipping::ClipToBoundsAlways);HomeArtwork->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Art=WidgetTree->ConstructWidget<UImage>();if(auto* T=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Pigsty/UI/FarmMenu.FarmMenu")))Art->SetBrushFromTexture(T,true);auto ArtBrush=Art->GetBrush();ArtBrush.ImageSize=FVector2D(1672,941);Art->SetBrush(ArtBrush);HomeArtwork->AddChild(Art);Layers->AddChildToOverlay(HomeArtwork);
    auto* Foreground=WidgetTree->ConstructWidget<UBorder>();Foreground->SetBrushColor(FLinearColor(1,1,1,0));Foreground->SetPadding(FMargin(30));Layers->AddChildToOverlay(Foreground);
    for(auto* Child:Layers->GetAllChildren())if(auto* Slot=Cast<UOverlaySlot>(Child->Slot)){Slot->SetHorizontalAlignment(HAlign_Fill);Slot->SetVerticalAlignment(VAlign_Fill);}
    auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);Foreground->AddChild(Fit);
    Host=WidgetTree->ConstructWidget<UBorder>();Host->SetBrush(FSlateRoundedBoxBrush(FLinearColor(1,1,1,0),0.f));Host->SetPadding(FMargin(24));Fit->AddChild(FrontSize(WidgetTree,Host,1180,740));
    return Super::RebuildWidget();
}
void UPigstyFrontend::RenderHome()
{
    auto* G=FrontGame(this);auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();Host->SetPadding(FMargin(0));Host->SetContent(Canvas);
    auto Place=[&](UWidget* W,float X,float Y,float Width,float Height){auto* Slot=Canvas->AddChildToCanvas(W);Slot->SetPosition({X,Y});Slot->SetSize({Width,Height});};
    auto Label=[&](const FString& S,int Size,FLinearColor Color,float X,float Y,float W,float H){auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(S));T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Size));T->SetColorAndOpacity(Color);Place(T,X,Y,W,H);return T;};
    const FLinearColor Title(.045f,.17f,.10f),Amber(.70f,.23f,.045f);
    Label(TEXT("PIGSTY"),43,Title,825,126,355,67);
    Label(TEXT("PANIC!"),66,Amber,822,183,355,99);
    auto* PlayParent=WidgetTree->ConstructWidget<UVerticalBox>();Place(PlayParent,830,335,310,66);
    auto* Play=Button(PlayParent,G->ProgressSave->Completed.IsEmpty() ? TEXT("Play") : TEXT("Continue"),TEXT("Continue"));
    FButtonStyle PlayStyle=Play->GetStyle();PlayStyle.SetNormal(FSlateRoundedBoxBrush(Title,14.f));PlayStyle.SetHovered(FSlateRoundedBoxBrush(FLinearColor(.09f,.29f,.15f),14.f));PlayStyle.SetPressed(FSlateRoundedBoxBrush(FrontGold,14.f));PlayStyle.SetNormalPadding(FMargin(20,15));PlayStyle.SetPressedPadding(FMargin(20,16,20,14));Play->SetStyle(PlayStyle);
    if(auto* T=Cast<UTextBlock>(Play->GetContent()))T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),19));
    auto* Chapter=Label(FString::Printf(TEXT("%02d / %d"),G->UnlockedLevel(),PigstyCampaignLevels),11,Title,830,413,310,26);Chapter->SetJustification(ETextJustify::Center);
    const FName Pics[]={TEXT("LevelMap"),TEXT("DefenseBook"),TEXT("CharacterBook")};const FName Acts[]={TEXT("Levels"),TEXT("Defenses"),TEXT("Characters")};const TCHAR* Labels[]={TEXT("Levels"),TEXT("Towers"),TEXT("People")};
    for(int I=0;I<3;++I){auto* Parent=WidgetTree->ConstructWidget<UVerticalBox>();Place(Parent,830+I*108,461,94,112);auto* Nav=Button(Parent,TEXT(""),Acts[I]);
        FButtonStyle Style=Nav->GetStyle();Style.SetNormal(FSlateRoundedBoxBrush(FLinearColor(1,.98f,.90f,.87f),14.f));Style.SetHovered(FSlateRoundedBoxBrush(FrontGold,14.f));Style.SetNormalPadding(FMargin(5,12));Style.SetPressedPadding(FMargin(5,13,5,11));Nav->SetStyle(Style);
        auto* Body=WidgetTree->ConstructWidget<UVerticalBox>();Nav->SetContent(Body);auto* Pic=Picture(Pics[I],46);Body->AddChild(Pic);if(auto* S=Cast<UVerticalBoxSlot>(Pic->Slot))S->SetHorizontalAlignment(HAlign_Center);
        auto* Caption=Text(Body,Labels[I],11,Title);Caption->SetJustification(ETextJustify::Center);if(auto* S=Cast<UButtonSlot>(Body->Slot)){S->SetHorizontalAlignment(HAlign_Center);S->SetVerticalAlignment(VAlign_Center);}
    }
    for(int I=0;I<2;++I){auto* Parent=WidgetTree->ConstructWidget<UVerticalBox>();Place(Parent,824+I*170,600,146,44);auto* B=Button(Parent,I==0 ? TEXT("Controls") : TEXT("Quit"),I==0 ? TEXT("Controls") : TEXT("Quit"));FButtonStyle Style=B->GetStyle();Style.SetNormal(FSlateRoundedBoxBrush(FLinearColor(1,1,1,0),6.f));Style.SetNormalPadding(FMargin(10,6));B->SetStyle(Style);if(auto* T=Cast<UTextBlock>(B->GetContent()))T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12));}
    Label(G->ActiveSaveSlot()==2 ? TEXT("3 / Test") : FString::Printf(TEXT("%d / Save"),G->ActiveSaveSlot()+1),11,Title,830,647,320,22);
    auto* Saves=WidgetTree->ConstructWidget<UHorizontalBox>();Place(Saves,824,674,326,58);
    for(int I=0;I<3;++I){auto* B=Button(Saves,I==2 ? TEXT("3 Test") : FString::FromInt(I+1),TEXT("SaveSlot"),I,true,G->ActiveSaveSlot()==I);
        if(auto* S=Cast<UHorizontalBoxSlot>(B->Slot))S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        auto Style=B->GetStyle();Style.SetNormalPadding(FMargin(8,9));Style.SetPressedPadding(FMargin(8,10,8,8));B->SetStyle(Style);
        if(auto* T=Cast<UTextBlock>(B->GetContent())){T->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12));T->SetJustification(ETextJustify::Center);}
        B->SetToolTipText(FText::FromString(I==2 ? TEXT("Independent testing save. All levels, defenses, upgrades and character entries unlocked.") : TEXT("Independent campaign progress. Save 1 imports your existing progress.")));
    }
    if(bControls){auto* Card=WidgetTree->ConstructWidget<UBorder>();Card->SetBrush(FSlateRoundedBoxBrush(FLinearColor(1,.98f,.90f,.97f),16.f));Card->SetPadding(FMargin(24));Place(Card,30,510,570,198);auto* Body=WidgetTree->ConstructWidget<UVerticalBox>();Card->SetContent(Body);Text(Body,TEXT("Controls"),16,Title);Text(Body,TEXT("WASD / arrows  Move       Wheel  Zoom\n1–7  Build       LMB  Select / place\nE  Upgrade       F  Close-up\nSpace  Next wave       Esc  Back / pause"),16,Title);}
}
void UPigstyFrontend::Open(EPigstyPage NewPage)
{
    if(!IsOpen()){
        if(auto* P=Cast<APigstyController>(GetOwningPlayer())){if(P->bDetailsOpen || P->bInspecting)P->CloseInspect();bPriorPause=P->IsPaused();if(P->Game() && P->Game()->IsPlayable()){P->bBuilding=false;P->SetPause(true);P->Game()->PauseAudio(true);}}
        BackStack.Empty();SelectedLevel=FrontGame(this) ? FrontGame(this)->UnlockedLevel() : 1;
    }else if(NewPage!=Page)BackStack.Add(Page);
    bDetailsExpanded=false;Page=NewPage;SelectedEntry=0;Tier=1;Branch=0;SetVisibility(ESlateVisibility::Visible);Render();
}
void UPigstyFrontend::Close()
{
    if(ModelView && ModelView->Showcase){ModelView->Showcase->Destroy();ModelView->Showcase=nullptr;}
    ModelView=nullptr;Page=EPigstyPage::None;BackStack.Empty();SetVisibility(ESlateVisibility::Collapsed);
    if(auto* P=Cast<APigstyController>(GetOwningPlayer())){P->SetPause(bPriorPause);if(P->Game())P->Game()->PauseAudio(bPriorPause);}
}
void UPigstyFrontend::Back()
{
    if(bDetailsExpanded){bDetailsExpanded=false;Render();return;}
    if(!BackStack.IsEmpty()){Page=BackStack.Pop();Tier=1;Branch=0;SelectedEntry=0;Render();}
    else if(Page!=EPigstyPage::Home)Close();
}
void UPigstyFrontend::NativeDestruct(){if(ModelView && ModelView->Showcase)ModelView->Showcase->Destroy();Super::NativeDestruct();}
void UPigstyFrontend::Choose(FName A,int32 V)
{
    auto* G=FrontGame(this);if(!G)return;
    if(A==TEXT("Back")){if(bDetailsExpanded){bDetailsExpanded=false;Render();}else Back();return;}
    if(A==TEXT("Details")){bDetailsExpanded=!bDetailsExpanded;Render();return;}
    if(A==TEXT("SaveSlot")){if(Page==EPigstyPage::Home && G->SelectSaveSlot(V)){SelectedLevel=G->UnlockedLevel();Render();}return;}
    if(A==TEXT("Levels")){Open(EPigstyPage::Levels);return;}
    if(A==TEXT("Defenses")){Open(EPigstyPage::Defenses);return;}
    if(A==TEXT("Characters")){Open(EPigstyPage::Characters);return;}
    if(A==TEXT("Continue")){Close();G->LaunchLevel(G->UnlockedLevel());return;}
    if(A==TEXT("Start")){if(SelectedLevel<=G->UnlockedLevel()){Close();G->LaunchLevel(SelectedLevel);}return;}
    if(A==TEXT("Level")){bDetailsExpanded=false;SelectedLevel=V;Render();return;}
    if(A==TEXT("Entry")){bDetailsExpanded=false;SelectedEntry=V;Tier=1;Branch=0;Render();return;}
    if(A==TEXT("Tier")){Tier=FMath::Clamp(V,1,Page==EPigstyPage::Characters && SelectedEntry>0 ? PigstyRules::MaxInvaderTier(EInvaderKind(SelectedEntry-1)) : Page==EPigstyPage::Defenses ? G->Balance->Defense(EDefenseKind(SelectedEntry)).MaximumTier() : 3);if(Page==EPigstyPage::Defenses && Tier>=3){const auto& S=G->Balance->Defense(EDefenseKind(SelectedEntry));if(Branch<1 || S.StagePrice(Tier,Branch)<=0)Branch=S.StagePrice(Tier,1)>0 ? 1 : 2;}else Branch=0;Render();return;}
    if(A==TEXT("Branch")){const auto& S=G->Balance->Defense(EDefenseKind(SelectedEntry));Branch=V;if(S.StagePrice(Tier,Branch)<=0)Tier=S.StagePrice(4,Branch)>0 ? 4 : 3;Render();return;}
    if(A==TEXT("Reset")){if(ModelView && ModelView->Showcase)ModelView->Showcase->ResetView();return;}
    if(A==TEXT("Pose")){if(ModelView && ModelView->Showcase)ModelView->Showcase->Pose(V);return;}
    if(A==TEXT("Demo")){if(ModelView && ModelView->Showcase)ModelView->Showcase->Demo();return;}
    if(A==TEXT("Controls")){bControls=!bControls;Render();return;}
    if(A==TEXT("Quit"))UKismetSystemLibrary::QuitGame(this,GetOwningPlayer(),EQuitPreference::Quit,false);
}
void UPigstyFrontend::Metric(UPanelWidget* Parent,FName Name,const FString& Value,const FString& Hint)
{
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();Parent->AddChild(Row);
    if(Name==TEXT("Corn"))Row->AddChild(Picture(Name,22));else{auto* Symbol=WidgetTree->ConstructWidget<UPigstySymbol>();Symbol->Symbol=Name;Symbol->Tint=FrontGreen;Symbol->SetVisibility(ESlateVisibility::HitTestInvisible);Row->AddChild(FrontSize(WidgetTree,Symbol,20,20));}
    auto* Number=Text(Row,Value,15);if(auto* S=Cast<UHorizontalBoxSlot>(Number->Slot)){S->SetPadding({6,0,0,0});S->SetVerticalAlignment(VAlign_Center);}Row->SetToolTipText(FText::FromString(Hint));if(auto* S=Cast<UHorizontalBoxSlot>(Row->Slot))S->SetPadding({0,8,16,8});
}
void UPigstyFrontend::Render()
{
    auto* G=FrontGame(this);if(!Host || !G)return;
    if(ModelView && ModelView->Showcase){ModelView->Showcase->Destroy();ModelView->Showcase=nullptr;}ModelView=nullptr;
    HomeArtwork->SetVisibility(Page==EPigstyPage::Home ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if(Page==EPigstyPage::Home){RenderHome();return;}Host->SetPadding({24});
    auto* Root=WidgetTree->ConstructWidget<UVerticalBox>();Host->SetContent(Root);
    auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();Root->AddChild(Header);auto* BackButton=Button(Header,TEXT("<"),TEXT("Back"));BackButton->SetToolTipText(FText::FromString(TEXT("Back")));
    Text(Header,Page==EPigstyPage::Levels ? TEXT("Levels") : Page==EPigstyPage::Defenses ? TEXT("Towers") : TEXT("People"),26);
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();Root->AddChild(Row);auto* RS=CastChecked<UVerticalBoxSlot>(Row->Slot);RS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));RS->SetPadding({0,18,0,8});
    auto* List=WidgetTree->ConstructWidget<UVerticalBox>();Row->AddChild(FrontSize(WidgetTree,List,Page==EPigstyPage::Levels ? 620 : 180));
    if(Page==EPigstyPage::Levels){
        auto* Grid=WidgetTree->ConstructWidget<UUniformGridPanel>();Grid->SetSlotPadding({5});auto* LevelScroll=WidgetTree->ConstructWidget<UScrollBox>();auto Clean=LevelScroll->GetWidgetStyle();FSlateBrush Empty;Empty.DrawAs=ESlateBrushDrawType::NoDrawType;Clean.SetTopShadowBrush(Empty);Clean.SetBottomShadowBrush(Empty);LevelScroll->SetWidgetStyle(Clean);LevelScroll->AddChild(Grid);List->AddChild(FrontSize(WidgetTree,LevelScroll,620,550));
        for(int I=0;I<G->Balance->Levels.Num();++I){const bool Open=I+1<=G->UnlockedLevel(),Done=G->ProgressSave->Completed.Contains(I+1);auto* Cell=WidgetTree->ConstructWidget<UVerticalBox>();Grid->AddChildToUniformGrid(FrontSize(WidgetTree,Cell,184,130),I/3,I%3);
            auto* B=Button(Cell,TEXT(""),TEXT("Level"),I+1,true,SelectedLevel==I+1);B->SetToolTipText(G->Balance->Levels[I].Title);auto* Content=WidgetTree->ConstructWidget<UVerticalBox>();B->SetContent(Content);
            auto* Mini=WidgetTree->ConstructWidget<UPigstyMapPreview>();Mini->Data=G->Balance;Mini->MapIndex=G->Balance->Levels[I].MapIndex;Content->AddChild(FrontSize(WidgetTree,Mini,148,68));
            auto* Caption=WidgetTree->ConstructWidget<UHorizontalBox>();Content->AddChild(Caption);auto* Num=Text(Caption,FString::Printf(TEXT("%02d"),I+1),19);CastChecked<UHorizontalBoxSlot>(Num->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
            if(!Open || Done){auto* Badge=WidgetTree->ConstructWidget<UPigstySymbol>();Badge->Symbol=Done ? TEXT("Check") : TEXT("Lock");Badge->Tint=Open ? FrontGreen : FLinearColor(.4f,.46f,.4f);Caption->AddChild(FrontSize(WidgetTree,Badge,20,20));}}
        auto* Info=WidgetTree->ConstructWidget<UVerticalBox>();Row->AddChild(FrontSize(WidgetTree,Info,440));const auto& L=G->Balance->Levels[SelectedLevel-1];Text(Info,L.Title.ToString(),24);
        auto* Stats=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Stats);Metric(Stats,TEXT("Flag"),FString::FromInt(L.Waves.Num()),TEXT("Waves"));Metric(Stats,TEXT("Corn"),FString::FromInt(L.StartingCorn),TEXT("Starting corn"));Metric(Stats,TEXT("Gate"),FString::FromInt(G->Balance->Maps[L.MapIndex].Routes.Num()),TEXT("Gates"));
        if(L.ThirdRouteWave>0){auto* Opens=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Opens);Metric(Opens,TEXT("Gate"),FString::Printf(TEXT("3 / W%d"),L.ThirdRouteWave),TEXT("Third gate opens"));}
        const auto Rewards=G->Balance->UnlocksAfterLevel(SelectedLevel);if(!Rewards.IsEmpty()){
            auto* RewardsRow=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(RewardsRow);
            for(const auto& U:Rewards){auto* Chip=WidgetTree->ConstructWidget<UVerticalBox>();RewardsRow->AddChild(Chip);Chip->AddChild(Picture(TowerPics[int(U.Kind)],48));Metric(Chip,U.Tier>=3 ? TEXT("Star") : TEXT("Blueprint"),U.Tier>=3 ? FString::FromInt(U.Tier)+(U.Branch>0 ? TEXT(" ")+PigstyInfo::ShortBranch(U.Kind,U.Branch,U.Tier) : FString()) : FString(),G->Balance->Defense(U.Kind).Name.ToString());Chip->SetToolTipText(FText::FromString(G->Balance->Defense(U.Kind).Name.ToString()+(U.Tier>=4 ? FString::Printf(TEXT(" / Lv.%d"),U.Tier)+(U.Branch>0 ? TEXT(" ")+PigstyInfo::ShortBranch(U.Kind,U.Branch,U.Tier) : FString()) : U.bSpecialty ? FString(TEXT(" / Specialties")) : FString(TEXT(" / Blueprint")))));}}
        auto* Read=Button(Info,bDetailsExpanded ? TEXT("Less") : TEXT("Details"),TEXT("Details"));Read->SetToolTipText(FText::FromString(TEXT("Tactics / rewards")));
        if(bDetailsExpanded){Text(Info,L.Tactic.ToString(),15);for(const auto& U:Rewards){const auto& S=G->Balance->Defense(U.Kind);Text(Info,S.Name.ToString()+(U.Tier>=4 ? FString::Printf(TEXT(" / Lv.%d"),U.Tier)+(U.Branch>0 ? TEXT(" ")+PigstyInfo::ShortBranch(U.Kind,U.Branch,U.Tier) : FString()) : U.bSpecialty ? TEXT(" / ")+S.BranchAName.ToString()+TEXT(" / ")+S.BranchBName.ToString() : TEXT(" / Blueprint")),14);}}
        Button(Info,SelectedLevel<=G->UnlockedLevel() ? TEXT("Start") : TEXT("Locked"),TEXT("Start"),SelectedLevel,SelectedLevel<=G->UnlockedLevel());return;
    }
    const bool Character=Page==EPigstyPage::Characters;const int Entries=Character ? PigstyInvaderCount+1 : PigstyDefenseCount;
    for(int I=0;I<Entries;++I){const bool Open=Character ? I==0 || G->SeenTier(EInvaderKind(I-1))>0 : G->DefenseUnlocked(EDefenseKind(I));auto* Line=WidgetTree->ConstructWidget<UHorizontalBox>();List->AddChild(Line);Line->AddChild(Picture(Character ? PersonPics[I] : TowerPics[I],32,!Open));const FString N=Character ? I==0 ? TEXT("Daisy") : G->Balance->Invader(EInvaderKind(I-1)).Name.ToString() : G->Balance->Defense(EDefenseKind(I)).Name.ToString();auto* Entry=Button(Line,Open ? N : TEXT("?"),TEXT("Entry"),I,true,I==SelectedEntry);CastChecked<UHorizontalBoxSlot>(Entry->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));}
    const bool Unlocked=Character ? SelectedEntry==0 || G->SeenTier(EInvaderKind(SelectedEntry-1))>0 : G->DefenseUnlocked(EDefenseKind(SelectedEntry));
    auto* Center=WidgetTree->ConstructWidget<UVerticalBox>();Row->AddChild(FrontSize(WidgetTree,Center,470));auto* Info=WidgetTree->ConstructWidget<UVerticalBox>();auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>();auto Clean=Scroll->GetWidgetStyle();FSlateBrush Empty;Empty.DrawAs=ESlateBrushDrawType::NoDrawType;Clean.SetTopShadowBrush(Empty);Clean.SetBottomShadowBrush(Empty);Scroll->SetWidgetStyle(Clean);Scroll->AddChild(Info);Row->AddChild(FrontSize(WidgetTree,Scroll,390,560));
    if(!Unlocked){Center->AddChild(Picture(Character ? PersonPics[SelectedEntry] : TowerPics[SelectedEntry],350,true));Text(Info,TEXT("Locked"),24);Text(Info,Character ? TEXT("Encounter") : FString::Printf(TEXT("Clear L%d"),G->Balance->Defense(EDefenseKind(SelectedEntry)).UnlockLevel-1),16);return;}
    ModelView=WidgetTree->ConstructWidget<UPigstyModelView>();ModelView->SetOwningPlayer(GetOwningPlayer());auto* View=FrontSize(WidgetTree,ModelView,430,430);View->SetToolTipText(FText::FromString(TEXT("Drag / wheel")));Center->AddChild(View);CastChecked<UVerticalBoxSlot>(View->Slot)->SetHorizontalAlignment(HAlign_Center);ModelView->TakeWidget();if(FApp::CanEverRender())ModelView->Present(G->Balance,SelectedEntry,Character,Tier,Branch);
    auto* Tools=WidgetTree->ConstructWidget<UHorizontalBox>();Center->AddChild(Tools);CastChecked<UVerticalBoxSlot>(Tools->Slot)->SetHorizontalAlignment(HAlign_Center);
    if(Character && SelectedEntry>0){auto* Combo=WidgetTree->ConstructWidget<UPigstyPoseCombo>();for(const TCHAR* Option:{TEXT("Idle"),TEXT("Walking"),TEXT("Running"),TEXT("Attack"),TEXT("Block 8"),TEXT("Block 10"),TEXT("Skill")})Combo->AddOption(Option);Combo->SetSelectedOption(TEXT("Idle"));Combo->SetContentPadding({12,10});Tools->AddChild(FrontSize(WidgetTree,Combo,150,42));Combo->OnSelectionChanged.AddDynamic(this,&UPigstyFrontend::AnimationChosen);}
    Button(Tools,TEXT("Reset"),TEXT("Reset"));Button(Tools,TEXT("Preview"),TEXT("Demo"));
    const int MaxTier=Character ? SelectedEntry==0 ? 1 : PigstyRules::MaxInvaderTier(EInvaderKind(SelectedEntry-1)) : G->Balance->Defense(EDefenseKind(SelectedEntry)).MaximumTier();
    auto* Tiers=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Tiers);for(int T=1;T<=MaxTier;++T)Button(Tiers,FString::FromInt(T),TEXT("Tier"),T,true,Tier==T);
    if(Character && SelectedEntry==0){Text(Info,TEXT("Daisy"),24);Text(Info,TEXT("Farm defender"),16);return;}
    PigstyInfo::FSummary Summary;FString Details;
    if(Character){const auto S=PigstyRules::Ranked(G->Balance->Invader(EInvaderKind(SelectedEntry-1)),Tier);Summary=PigstyInfo::Enemy(S,Tier,G->Balance);Details=PigstyInfo::EnemyDetails(S,Tier,G->Balance);}
    else {const auto& S=G->Balance->Defense(EDefenseKind(SelectedEntry));Summary=PigstyInfo::Defense(S,Tier,Branch);Details=PigstyInfo::DefenseDetails(S,Tier,Branch);}
    auto* NameRow=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(NameRow);auto* Name=Text(NameRow,Summary.Name,23);CastChecked<UHorizontalBoxSlot>(Name->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Metric(NameRow,TEXT("Health"),FString::Printf(TEXT("%g"),Summary.Health),TEXT("Maximum HP"));auto* Metrics=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Metrics);for(const auto& M:Summary.Metrics)Metric(Metrics,M.Icon,M.Value,M.Hint);
    if(!Character){auto* Flavor=Text(Info,PigstyInfo::Flavor(EDefenseKind(SelectedEntry),Tier,Branch),13,FLinearColor(.26f,.37f,.29f));Flavor->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),13));if(auto* FS=Cast<UVerticalBoxSlot>(Flavor->Slot))FS->SetPadding({0,4,0,10});}
    auto* Abilities=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Abilities);for(const auto& M:Summary.Abilities)Metric(Abilities,M.Icon,M.Value,M.Hint);
    if(!Character){const auto& S=G->Balance->Defense(EDefenseKind(SelectedEntry));auto* Price=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Price);const int Cost=S.StagePrice(Tier,Branch);Metric(Price,TEXT("Corn"),FString::FromInt(Cost),TEXT("Stage cost"));
        if(Tier>=3 && S.StagePrice(Tier,1)>0 && S.StagePrice(Tier,2)>0){auto* Branches=WidgetTree->ConstructWidget<UHorizontalBox>();Info->AddChild(Branches);for(int B:{1,2})Button(Branches,PigstyInfo::ShortBranch(S.Kind,B,Tier),TEXT("Branch"),B,true,Branch==B);}
        if(Tier>=4 && G->UnlockedLevel()<S.StageUnlock(Tier,Branch))Text(Info,FString::Printf(TEXT("Clear L%d"),S.StageUnlock(Tier,Branch)-1),13);
        if(Tier>=3 && !G->SpecialtyUnlocked(S.Kind))Text(Info,FString::Printf(TEXT("Clear L%d"),S.SpecialtyUnlockLevel-1),13);
    }
    Button(Info,bDetailsExpanded ? TEXT("Less") : TEXT("Details"),TEXT("Details"));if(bDetailsExpanded)Text(Info,Details,15)->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),15));
}

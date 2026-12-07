#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "PigstyFrontend.h"
#include "PigstyInfoPresentation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"

namespace {void On(UWidget* W,bool V){if(W)W->SetVisibility(V ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);}const FLinearColor Ink(.035f,.12f,.075f),Cream(1,.97f,.88f),Green(.08f,.3f,.21f);}
void UPigstyChoiceButton::Choose(){if(Owner)Owner->ChooseCompactAction(Action,Value);}
void UPigstyWidget::BuildInfoLayers(UCanvasPanel* Root)
{
    auto Popup=[&](float W){auto* B=WidgetTree->ConstructWidget<UBorder>();B->SetBrush(FSlateRoundedBoxBrush(Cream,10.f));B->SetPadding(12);auto* S=Root->AddChildToCanvas(B);S->SetAnchors({1,1});S->SetAlignment({1,1});S->SetPosition({-20,-292});S->SetSize({W,0});S->SetAutoSize(true);S->SetZOrder(35);On(B,false);return B;};
    PriorityPopup=Popup(276);auto* Grid=WidgetTree->ConstructWidget<UUniformGridPanel>();Grid->SetSlotPadding({4});PriorityPopup->SetContent(Grid);
    for(int I=0;I<6;++I){auto* B=WidgetTree->ConstructWidget<UPigstyChoiceButton>();B->Owner=this;B->Action=TEXT("Priority");B->Value=I;B->OnClicked.AddDynamic(B,&UPigstyChoiceButton::Choose);
        FButtonStyle Style;Style.SetNormal(FSlateRoundedBoxBrush(FLinearColor(.9f,.94f,.88f),6.f));Style.SetHovered(FSlateRoundedBoxBrush(FLinearColor(1,.81f,.38f),6.f));Style.SetNormalPadding({9,7});B->SetStyle(Style);
        auto* Col=WidgetTree->ConstructWidget<UVerticalBox>();B->SetContent(Col);auto* Pic=Icon(Col,PigstyInfo::PriorityIcon(EPigstyPriority(I)),22);CastChecked<UVerticalBoxSlot>(Pic->Slot)->SetHorizontalAlignment(HAlign_Center);
        auto* Caption=Text(Col,PigstyInfo::PriorityName(EPigstyPriority(I)),11);Caption->SetJustification(ETextJustify::Center);Grid->AddChildToUniformGrid(B,I/3,I%3);}
    MorePopup=Popup(236);auto* More=WidgetTree->ConstructWidget<UVerticalBox>();MorePopup->SetContent(More);
    FocusButton->RemoveFromParent();More->AddChild(FocusButton);SellButton->RemoveFromParent();More->AddChild(SellButton);
    DetailsShade=WidgetTree->ConstructWidget<UBorder>();DetailsShade->SetBrushColor({.025f,.06f,.045f,.2f});auto* ShadeSlot=Root->AddChildToCanvas(DetailsShade);ShadeSlot->SetAnchors({0,0,1,1});ShadeSlot->SetOffsets({0});ShadeSlot->SetZOrder(60);
    auto* Layer=WidgetTree->ConstructWidget<UCanvasPanel>();DetailsShade->SetContent(Layer);
    auto* Card=WidgetTree->ConstructWidget<UBorder>();Card->SetBrush(FSlateRoundedBoxBrush(Cream,12.f));Card->SetPadding(20);auto* CardSlot=Layer->AddChildToCanvas(Card);CardSlot->SetAnchors({1,0,1,1});CardSlot->SetOffsets({-540,20,520,20});
    auto* Body=WidgetTree->ConstructWidget<UVerticalBox>();Card->SetContent(Body);auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();Body->AddChild(Header);
    DetailsTitle=Text(Header,TEXT("Details"),22);CastChecked<UHorizontalBoxSlot>(DetailsTitle->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Lens=Action(Header,TEXT("Inspect"),TEXT(""),Green);DetailLensButton=Lens;Lens->SetToolTipText(FText::FromString(TEXT("Close-up [F]")));Lens->OnClicked.AddDynamic(this,&UPigstyWidget::InspectClicked);
    auto* Close=Action(Header,TEXT("Close"),TEXT(""),Green);Close->SetToolTipText(FText::FromString(TEXT("Back [Esc]")));Close->OnClicked.AddDynamic(this,&UPigstyWidget::DetailsClosed);
    auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>();Body->AddChild(Scroll);auto* SS=CastChecked<UVerticalBoxSlot>(Scroll->Slot);SS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));SS->SetPadding({0,18,0,0});
    auto* Words=WidgetTree->ConstructWidget<UVerticalBox>();Scroll->AddChild(Words);DetailsText=Text(Words,TEXT(""),16,Ink);DetailsText->SetAutoWrapText(true);On(DetailsShade,false);
    auto BranchCard=[&](UButton* B,TObjectPtr<UTextBlock>& Caption,TObjectPtr<UTextBlock>& Price){
        auto* Stack=WidgetTree->ConstructWidget<UVerticalBox>();B->SetContent(Stack);B->SetClipping(EWidgetClipping::ClipToBoundsAlways);
        Caption=Text(Stack,TEXT(""),12);Caption->SetJustification(ETextJustify::Center);CastChecked<UVerticalBoxSlot>(Caption->Slot)->SetPadding({0});auto Style=B->GetStyle();Style.SetNormalPadding({6,4});Style.SetPressedPadding({6,5,6,3});B->SetStyle(Style);
        auto* Cost=WidgetTree->ConstructWidget<UHorizontalBox>();Stack->AddChild(Cost);CastChecked<UVerticalBoxSlot>(Cost->Slot)->SetHorizontalAlignment(HAlign_Center);Icon(Cost,TEXT("Corn"),14);Price=Text(Cost,TEXT(""),12);CastChecked<UHorizontalBoxSlot>(Price->Slot)->SetPadding({0});
    };
    BranchCard(BranchAButton,BranchAText,BranchAValue);BranchCard(BranchBButton,BranchBText,BranchBValue);
    DetailsText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"),15));
    auto Plain=Scroll->GetWidgetStyle();FSlateBrush NoShadow;NoShadow.DrawAs=ESlateBrushDrawType::NoDrawType;Plain.SetTopShadowBrush(NoShadow);Plain.SetBottomShadowBrush(NoShadow);Scroll->SetWidgetStyle(Plain);
    for(UWidget* B:{static_cast<UWidget*>(Lens),static_cast<UWidget*>(Close)})CastChecked<UHorizontalBoxSlot>(B->Slot)->SetPadding({6,0,0,0});
    // Icon rails are deliberately separated from the two main action columns.
    for(UButton* B:{DetailsButton.Get(),MoreButton.Get(),InspectButton.Get(),CloseInspectButton.Get(),PriorityButton.Get()})if(auto* S=Cast<UHorizontalBoxSlot>(B->Slot))S->SetPadding({4,6,4,0});
    for(UButton* B:{UpgradeButton.Get(),RepairButton.Get(),EvolutionButton.Get(),BranchAButton.Get(),BranchBButton.Get()})if(auto* S=Cast<UHorizontalBoxSlot>(B->Slot)){S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));S->SetPadding({2,6,2,0});}
}
bool UPigstyWidget::CloseContextPopup(){const bool Had=(MorePopup && MorePopup->IsVisible()) || (PriorityPopup && PriorityPopup->IsVisible());On(MorePopup,false);On(PriorityPopup,false);return Had;}
void UPigstyWidget::DetailsClicked(){CloseTaskPanel();CloseContextPopup();DetailContentKey.Empty();if(auto* P=Controller())if(auto* Target=P->InspectTarget())P->OpenDetails(Target);}
void UPigstyWidget::WaveDetailsClicked(){CloseTaskPanel();CloseContextPopup();DetailContentKey.Empty();if(auto* P=Controller())P->OpenDetails();}
void UPigstyWidget::DetailsClosed(){if(auto* P=Controller())P->CloseInspect();}
void UPigstyWidget::MoreClicked(){CloseTaskPanel();const bool Show=!MorePopup->IsVisible();CloseContextPopup();On(MorePopup,Show);}
void UPigstyWidget::ChooseCompactAction(FName Action,int32 Value)
{
    auto* P=Controller();if(!P || P->IsPaused())return;if(Action==TEXT("TaskLocate")){if(auto* G=P->Game())G->LocateFieldTask(Value);return;}if(Action==TEXT("Priority"))if(auto* D=P->SelectedDefense.Get()){D->SelectPriority(EPigstyPriority(FMath::Clamp(Value,0,5)));P->bPickingTarget=false;}CloseContextPopup();
}
FString UPigstyWidget::WaveDetails() const
{
    auto* P=Controller();auto* G=P ? P->Game() : nullptr;if(!G)return {};auto* S=G->State();const int I=FMath::Clamp(S->Phase==EPigstyPhase::Preparing ? S->Wave : S->Wave-1,0,G->LevelWaves().Num()-1);const auto& W=G->LevelWaves()[I];
    FString R=FString::Printf(TEXT("LEVEL %d / 15\n%s\n\nWAVE %d / %d\n%s\n\n"),S->CurrentLevel,*G->LevelSpec().Title.ToString(),I+1,G->LevelWaves().Num(),*W.Tactic.ToString());
    for(const auto& F:W.Formations)R+=FString::Printf(TEXT("G%d  %s\n%d enemies / %.1fs\n\n"),F.Lane+1,*F.Label.ToString(),F.Count,F.StartTime);
    R+=TEXT("ENEMIES\n");for(int K=0;K<PigstyInvaderCount;++K){int N=0;for(const auto& E:W.Spawns)N+=int(E.Kind)==K;if(N)R+=FString::Printf(TEXT("%s  x%d\n"),*G->Balance->Invader(EInvaderKind(K)).Name.ToString(),N);}return R;
}
void UPigstyWidget::RefreshSummary(AActor* Actor)
{
    PigstyInfo::FSummary CardData;if(auto* D=Cast<APigstyDefense>(Actor))CardData=PigstyInfo::Defense(D->Spec(),D->Level,D->Branch);else if(auto* E=Cast<APigstyInvader>(Actor))CardData=PigstyInfo::Enemy(E->Spec(),E->Tier,Controller()->Game()->Balance);else return;
    const FString Key=GetNameSafe(Actor)+FString::FromInt(CardData.Tier)+(Cast<APigstyDefense>(Actor) ? FString::FromInt(Cast<APigstyDefense>(Actor)->Branch) : TEXT(""));
    if(Key!=SummaryLayoutKey){SummaryLayoutKey=Key;LastSummaryActor=Actor;CloseContextPopup();ContextMetrics->ClearChildren();ContextAbilities->ClearChildren();MetricValues.Empty();
        for(const auto& M:CardData.Metrics){auto* Chip=WidgetTree->ConstructWidget<UHorizontalBox>();ContextMetrics->AddChild(Chip);Icon(Chip,M.Icon,17);auto* Value=Text(Chip,M.Value,13);MetricValues.Add(Value);Chip->SetToolTipText(FText::FromString(M.Hint));CastChecked<UHorizontalBoxSlot>(Chip->Slot)->SetPadding({0,6,12,4});}
        for(const auto& M:CardData.Abilities){auto* Chip=WidgetTree->ConstructWidget<UHorizontalBox>();ContextAbilities->AddChild(Chip);Icon(Chip,M.Icon,15);Text(Chip,M.Value,11);Chip->SetToolTipText(FText::FromString(M.Hint));CastChecked<UHorizontalBoxSlot>(Chip->Slot)->SetPadding({0,0,12,4});}
    }
    for(int I=0;I<MetricValues.Num() && I<CardData.Metrics.Num();++I)MetricValues[I]->SetText(FText::FromString(CardData.Metrics[I].Value));
    ContextTitle->SetText(FText::FromString(CardData.Name+FString::Printf(TEXT("  Lv.%d"),CardData.Tier)));ContextImage->SetBrushFromTexture(Texture(CardData.Portrait),true);
    auto* HP=Cast<APigstyDefense>(Actor) ? Cast<APigstyDefense>(Actor)->Health.Get() : Cast<APigstyInvader>(Actor)->Health.Get();ContextHealth->SetPercent(HP->Current/HP->Maximum);ContextHealth->SetToolTipText(FText::FromString(FString::Printf(TEXT("%g / %g HP"),HP->Current,HP->Maximum)));
}
void UPigstyWidget::UpdateInfoLayers(float Delta)
{
    auto* P=Controller();auto* G=P ? P->Game() : nullptr;if(!G)return;const bool Read=P->bDetailsOpen;const bool Front=Frontend && Frontend->IsOpen();
    On(DetailsShade,Read && !Front);if(Read){On(ContextPanel,false);On(Toolbar,false);On(HUDPanel,false);On(WavePanel,false);On(PausePanel,false);On(CenterPanel,false);On(ToastPanel,false);CloseContextPopup();
        const FString Key=P->bDetailsHasTarget ? GetNameSafe(P->ReadingTarget.Get()) : TEXT("Wave");if(Key!=DetailContentKey){DetailContentKey=Key;
            if(auto* D=Cast<APigstyDefense>(P->ReadingTarget.Get())){DetailsTitle->SetText(FText::FromString(D->Spec().Name.ToString()+FString::Printf(TEXT("  Lv.%d"),D->Level)));DetailsText->SetText(FText::FromString(PigstyInfo::LiveDetails(D)));}
            else if(auto* E=Cast<APigstyInvader>(P->ReadingTarget.Get())){DetailsTitle->SetText(FText::FromString(E->Spec().Name.ToString()+FString::Printf(TEXT("  Lv.%d"),E->Tier)));DetailsText->SetText(FText::FromString(PigstyInfo::LiveDetails(E)));}
            else{DetailsTitle->SetText(FText::FromString(TEXT("Wave")));DetailsText->SetText(FText::FromString(WaveDetails()));}}
        On(DetailLensButton,P->bDetailsHasTarget);
    }else DetailContentKey.Empty();
    if(!Read && G->IsPlayable())if(auto* A=P->InspectTarget())RefreshSummary(A);
    On(ContextStats,false);On(PriorityText,false);On(StyValue,false);On(LevelTitle,false);
    if(P->IsPaused() || P->bBuilding || Front || !G->IsPlayable() || !P->InspectTarget())CloseContextPopup();
    auto AnchorPopup=[&](UBorder* Popup,UButton* Button){if(Popup && Popup->IsVisible() && GetCachedGeometry().GetLocalSize().Y>0){const FVector2D Top=GetCachedGeometry().AbsoluteToLocal(Button->GetCachedGeometry().GetAbsolutePosition());CastChecked<UCanvasPanelSlot>(Popup->Slot)->SetPosition({-20,Top.Y-GetCachedGeometry().GetLocalSize().Y-8});}};
    AnchorPopup(MorePopup,MoreButton);AnchorPopup(PriorityPopup,PriorityButton);
    const bool More=MorePopup && MorePopup->IsVisible();On(FocusButton,More && P->SelectedDefense.IsValid() && P->SelectedDefense->CanManualTarget());On(SellButton,More && P->SelectedDefense.IsValid() && G->State()->Phase==EPigstyPhase::Preparing);
    On(MoreButton,P->SelectedDefense.IsValid() && !P->bInspecting && (G->State()->Phase==EPigstyPhase::Preparing || P->SelectedDefense->CanManualTarget()));
    if(auto* D=P->SelectedDefense.Get())if(PriorityButton){for(auto* W:CastChecked<UPanelWidget>(PriorityButton->GetChildAt(0))->GetAllChildren())if(auto* Glyph=Cast<UPigstySymbol>(Cast<USizeBox>(W) ? Cast<USizeBox>(W)->GetChildAt(0) : W))Glyph->Symbol=D->Kind==EDefenseKind::MudSprinkler ? TEXT("Water") : PigstyInfo::PriorityIcon(D->Priority);PriorityButton->SetToolTipText(FText::FromString(D->Kind==EDefenseKind::MudSprinkler ? D->bMudPrefersOil ? TEXT("Wash oil") : TEXT("Douse fire") : PigstyInfo::PriorityName(D->Priority)));}
    for(UButton* B:{UpgradeButton.Get(),EvolutionButton.Get(),BranchAButton.Get(),BranchBButton.Get()}){
        const FLinearColor Color=B->GetIsEnabled() ? FLinearColor(1,.94f,.79f) : Ink;
        TArray<UWidget*> Pending;if(B->GetChildAt(0))Pending.Add(B->GetChildAt(0));while(!Pending.IsEmpty()){UWidget* W=Pending.Pop();if(auto* T=Cast<UTextBlock>(W))T->SetColorAndOpacity(Color);if(auto* S=Cast<UPigstySymbol>(W))S->Tint=Color;if(auto* Panel=Cast<UPanelWidget>(W))Pending.Append(Panel->GetAllChildren());}
    }
    On(ContextHarvestRow,P->SelectedDefense.IsValid() && P->SelectedDefense->Kind==EDefenseKind::CornPatch);
}

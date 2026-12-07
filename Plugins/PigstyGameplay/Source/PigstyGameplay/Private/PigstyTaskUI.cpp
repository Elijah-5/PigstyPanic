#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "PigstyFrontend.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/ProgressBar.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/World.h"
namespace {const FLinearColor TaskInk(.035f,.12f,.075f),TaskCream(1,.96f,.85f),TaskGold(.9f,.62f,.13f);void Show(UWidget* W,bool V){if(W)W->SetVisibility(V ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);}}
void UPigstyWidget::BuildTaskLayers(UCanvasPanel* Root)
{
    TaskOpen=false;TaskLocations.Empty();TaskSeenNotice.Empty();TaskPendingNotice.Empty();TaskSeenReward=TaskSeenState=0;TaskBannerUntil=TaskPulseUntil=0;
    TaskEntry=WidgetTree->ConstructWidget<UPigstyButton>();FButtonStyle Button;Button.SetNormal(FSlateRoundedBoxBrush(TaskCream,8.f));Button.SetHovered(FSlateRoundedBoxBrush(FLinearColor(1,.85f,.48f),8.f));Button.SetPressed(FSlateRoundedBoxBrush(TaskGold,8.f));Button.SetNormalPadding({10,4});Button.SetPressedPadding({10,5,10,3});TaskEntry->SetStyle(Button);TaskEntry->OnClicked.AddDynamic(this,&UPigstyWidget::TaskClicked);
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();TaskEntry->SetContent(Row);TaskIcon=WidgetTree->ConstructWidget<UImage>();auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);Fit->SetContent(TaskIcon);auto* ImageBox=WidgetTree->ConstructWidget<USizeBox>();ImageBox->SetWidthOverride(25);ImageBox->SetHeightOverride(25);ImageBox->SetContent(Fit);Row->AddChild(ImageBox);TaskCaption=Text(Row,TEXT("Task"),13,TaskInk);CastChecked<UHorizontalBoxSlot>(TaskCaption->Slot)->SetPadding({8,0,0,0});TaskCaption->SetAutoWrapText(false);
    auto* EntrySlot=Root->AddChildToCanvas(TaskEntry);EntrySlot->SetAnchors({1,0});EntrySlot->SetAlignment({1,0});EntrySlot->SetPosition({-20,100});EntrySlot->SetSize({156,40});EntrySlot->SetZOrder(32);
    TaskPanel=WidgetTree->ConstructWidget<UBorder>();TaskPanel->SetBrush(FSlateRoundedBoxBrush(TaskCream,10.f));TaskPanel->SetPadding(14);auto* PanelSlot=Root->AddChildToCanvas(TaskPanel);PanelSlot->SetAnchors({1,0});PanelSlot->SetAlignment({1,0});PanelSlot->SetPosition({-20,148});PanelSlot->SetAutoSize(true);PanelSlot->SetZOrder(34);
    auto* Body=WidgetTree->ConstructWidget<UVerticalBox>();auto* Width=WidgetTree->ConstructWidget<USizeBox>();Width->SetWidthOverride(294);Width->SetContent(Body);TaskPanel->SetContent(Width);
    auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();Body->AddChild(Header);TaskTitle=Text(Header,TEXT("Optional task"),18,TaskInk);CastChecked<UHorizontalBoxSlot>(TaskTitle->Slot)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));auto* Close=Action(Header,TEXT("Close"),TEXT(""),TaskInk);Close->OnClicked.AddDynamic(this,&UPigstyWidget::TaskClosed);
    TaskAction=Text(Body,TEXT(""),14,TaskInk);TaskProgress=Text(Body,TEXT(""),17,TaskInk);
    TaskBar=WidgetTree->ConstructWidget<UProgressBar>();FProgressBarStyle Bar;Bar.SetBackgroundImage(FSlateRoundedBoxBrush(FLinearColor(.77f,.82f,.69f),3.f));Bar.SetFillImage(FSlateRoundedBoxBrush(TaskGold,3.f));TaskBar->SetWidgetStyle(Bar);TaskBar->SetFillColorAndOpacity(FLinearColor::White);auto* BarSize=WidgetTree->ConstructWidget<USizeBox>();BarSize->SetHeightOverride(6);BarSize->SetContent(TaskBar);Body->AddChild(BarSize);
    TaskReward=Text(Body,TEXT(""),14,TaskInk);TaskTiming=Text(Body,TEXT(""),13,TaskInk);TaskRules=Text(Body,TEXT(""),11,FLinearColor(.2f,.31f,.24f));
    for(auto* T:{TaskAction.Get(),TaskReward.Get(),TaskTiming.Get(),TaskRules.Get()}){T->SetAutoWrapText(true);}
    auto* LocateRow=WidgetTree->ConstructWidget<UHorizontalBox>();Body->AddChild(LocateRow);
    for(int I=0;I<2;++I){auto* B=WidgetTree->ConstructWidget<UPigstyChoiceButton>();B->Owner=this;B->Action=TEXT("TaskLocate");B->Value=I;B->OnClicked.AddDynamic(B,&UPigstyChoiceButton::Choose);B->SetStyle(Button);auto* Label=WidgetTree->ConstructWidget<UTextBlock>();Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12));Label->SetColorAndOpacity(TaskInk);Label->SetText(FText::FromString(FString::Printf(TEXT("Locate %d"),I+1)));B->SetContent(Label);LocateRow->AddChild(B);CastChecked<UHorizontalBoxSlot>(B->Slot)->SetPadding({0,8,8,0});TaskLocations.Add(B);}
    TaskBanner=WidgetTree->ConstructWidget<UBorder>();TaskBanner->SetBrush(FSlateRoundedBoxBrush(TaskCream,10.f));TaskBanner->SetPadding({18,10});auto* BannerSlot=Root->AddChildToCanvas(TaskBanner);BannerSlot->SetAnchors({.5f,0});BannerSlot->SetAlignment({.5f,0});BannerSlot->SetPosition({0,210});BannerSlot->SetAutoSize(true);BannerSlot->SetZOrder(44);auto* BannerWidth=WidgetTree->ConstructWidget<USizeBox>();BannerWidth->SetWidthOverride(400);TaskBannerText=WidgetTree->ConstructWidget<UTextBlock>();TaskBannerText->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),15));TaskBannerText->SetColorAndOpacity(TaskInk);TaskBannerText->SetAutoWrapText(true);TaskBannerText->SetJustification(ETextJustify::Center);BannerWidth->SetContent(TaskBannerText);TaskBanner->SetContent(BannerWidth);TaskBanner->SetVisibility(ESlateVisibility::HitTestInvisible);Show(TaskEntry,false);Show(TaskPanel,false);Show(TaskBanner,false);
}
void UPigstyWidget::TaskClicked(){if(TaskOpen)CloseTaskPanel();else OpenTaskPanel();}
void UPigstyWidget::TaskClosed(){CloseTaskPanel();}
bool UPigstyWidget::CloseTaskPanel(){const bool Was=TaskOpen;TaskOpen=false;Show(TaskPanel,false);if(Was)if(auto* P=Controller())if(auto* G=P->Game())if(G->Recorder)G->Recorder->Event(TEXT("task_close"));return Was;}
void UPigstyWidget::OpenTaskPanel(int32 Site)
{
    auto* P=Controller();auto* G=P ? P->Game() : nullptr;if(!G || !G->IsPlayable() || P->IsPaused() || P->bInspecting || P->bDetailsOpen || HasUnlockPrompt())return;
    CloseContextPopup();TaskOpen=true;Show(TaskPanel,true);if(Site!=INDEX_NONE)G->LocateFieldTask(Site);if(G->Recorder)G->Recorder->Event(TEXT("task_open"),0,Site);
}
void UPigstyWidget::UpdateTaskLayers(float Delta)
{
    auto* P=Controller();auto* G=P ? P->Game() : nullptr;if(!G)return;const auto V=G->FieldTaskView();const bool Have=V.State!=EPigstyFieldTaskState::Hidden;
    const bool Allowed=Have && !P->IsPaused() && !P->bInspecting && !P->bDetailsOpen && !(Frontend && Frontend->IsOpen()) && !HasUnlockPrompt();const float Now=GetWorld()->GetTimeSeconds();
    if(Have){
        if(V.State==EPigstyFieldTaskState::Active && !V.NoticeKey.IsEmpty() && TaskSeenNotice!=V.NoticeKey){TaskSeenNotice=V.NoticeKey;TaskPendingNotice=V.Kind==1 ? TEXT("OPTIONAL: FORWARD HARVEST\nDefeat 4 / 8 enemies in a yellow circle. +30 / +30 corn.") : TEXT("CROP READY - 25 SECONDS\nReach the crop and hold E for 2 seconds. +30 corn.");}
        if(V.Reward>TaskSeenReward)TaskPendingNotice=FString::Printf(TEXT("HARVEST REWARD  +%d CORN\n%d / 60 corn collected"),V.Reward-TaskSeenReward,V.Reward);
        else if(TaskSeenState==int(EPigstyFieldTaskState::Active) && V.State!=EPigstyFieldTaskState::Active && V.State!=EPigstyFieldTaskState::Completed)TaskPendingNotice=TEXT("HARVEST WINDOW ENDED\nOpen the task for progress and the next opportunity.");
        TaskSeenReward=V.Reward;TaskSeenState=int(V.State);
    }
    if(!Allowed)CloseTaskPanel();Show(TaskEntry,Allowed);Show(TaskPanel,Allowed && TaskOpen);
    if(Allowed && !TaskPendingNotice.IsEmpty()){TaskBannerText->SetText(FText::FromString(TaskPendingNotice));TaskPendingNotice.Empty();TaskBannerUntil=Now+3.5f;TaskPulseUntil=Now+1.4f;G->PlaySound(TEXT("harvest"),.18f);if(G->Recorder)G->Recorder->Event(TEXT("task_notice"),0,V.Reward);}
    Show(TaskBanner,Allowed && Now<TaskBannerUntil);TaskBanner->SetVisibility(Allowed && Now<TaskBannerUntil ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);CastChecked<UCanvasPanelSlot>(TaskBanner->Slot)->SetPosition({0,BattleHeaderBottom()+12});
    if(!Have)return;
    const TCHAR* State=V.State==EPigstyFieldTaskState::Waiting ? TEXT("Later") : V.State==EPigstyFieldTaskState::Completed ? TEXT("Done") : V.State==EPigstyFieldTaskState::Ended ? TEXT("Ended") : V.Kind==1 ? TEXT("Defeat") : TEXT("Harvest");TaskCaption->SetText(FText::FromString(FString::Printf(TEXT("%s %d/%d"),State,V.Progress,V.Goal)));TaskEntry->SetToolTipText(FText::FromString(V.Title));
    if(Indicators && Indicators->CooperationIcons){FSlateBrush B;B.SetResourceObject(Indicators->CooperationIcons);B.ImageSize=FVector2D(512,512);const int Index=V.Kind==1 ? 2 : 3;B.SetUVRegion(FBox2D(FVector2D((Index%2)/2.f,.5f),FVector2D((Index%2+1)/2.f,1)));TaskIcon->SetBrush(B);}
    const float Pulse=Now<TaskPulseUntil ? 1+.05f*FMath::Abs(FMath::Sin((TaskPulseUntil-Now)*PI*2/.7f)) : 1;TaskEntry->SetRenderScale({Pulse,Pulse});
    TaskTitle->SetText(FText::FromString(V.Title));TaskAction->SetText(FText::FromString(V.Action));TaskProgress->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"),V.Progress,V.Goal)+(V.Kind==1 ? V.NextReward>0 ? TEXT(" defeats - next payout") : TEXT(" defeats - final") : TEXT(" harvests"))));TaskBar->SetPercent(float(V.Progress)/FMath::Max(1,V.Goal));TaskReward->SetText(FText::FromString(FString::Printf(TEXT("Next +%d corn  |  Earned %d / 60"),V.NextReward,V.Reward)));TaskTiming->SetText(FText::FromString(V.Timing));TaskRules->SetText(FText::FromString(V.Rules));
    for(int I=0;I<TaskLocations.Num();++I)Show(TaskLocations[I],(V.State==EPigstyFieldTaskState::Active || V.State==EPigstyFieldTaskState::Waiting) && (V.Kind==1 ? V.Site==INDEX_NONE || V.Site==I : V.Site==I));
    if(TaskOpen)Show(ContextPanel,false);
}

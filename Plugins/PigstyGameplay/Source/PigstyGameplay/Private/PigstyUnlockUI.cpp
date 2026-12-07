#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "PigstyInfoPresentation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Brushes/SlateRoundedBoxBrush.h"

bool UPigstyWidget::HasUnlockPrompt()const{return UnlockShade && UnlockShade->IsVisible();}
void UPigstyWidget::BuildUnlockModal(UCanvasPanel* Root)
{
    UnlockShade=WidgetTree->ConstructWidget<UBorder>();UnlockShade->SetBrushColor(FLinearColor(.015f,.045f,.025f,.48f));UnlockShade->SetPadding(FMargin(40));UnlockShade->SetHorizontalAlignment(HAlign_Center);UnlockShade->SetVerticalAlignment(VAlign_Center);
    auto* Slot=Root->AddChildToCanvas(UnlockShade);Slot->SetAnchors(FAnchors(0,0,1,1));Slot->SetOffsets(FMargin(0));Slot->SetZOrder(120);
    auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);UnlockShade->SetContent(Fit);auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(620);Fit->AddChild(Size);
    UnlockCard=WidgetTree->ConstructWidget<UBorder>();UnlockCard->SetBrush(FSlateRoundedBoxBrush(FLinearColor(1,.97f,.87f),18.f));UnlockCard->SetPadding(FMargin(28));UnlockCard->SetRenderTransformPivot({.5f,.5f});Size->AddChild(UnlockCard);
    auto* Body=WidgetTree->ConstructWidget<UVerticalBox>();UnlockCard->SetContent(Body);auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();Body->AddChild(Header);if(auto* S=Cast<UVerticalBoxSlot>(Header->Slot))S->SetHorizontalAlignment(HAlign_Center);
    Icon(Header,TEXT("StarMini"),34);Text(Header,TEXT("Unlocked"),28,FLinearColor(.035f,.16f,.085f));
    UnlockSubtitle=Text(Body,TEXT(""),15,FLinearColor(.12f,.24f,.15f));UnlockSubtitle->SetJustification(ETextJustify::Center);UnlockSubtitle->SetAutoWrapText(true);
    UnlockList=WidgetTree->ConstructWidget<UVerticalBox>();Body->AddChild(UnlockList);if(auto* S=Cast<UVerticalBoxSlot>(UnlockList->Slot))S->SetPadding(FMargin(0,14,0,12));
    auto* Confirm=Action(Body,TEXT("Play"),TEXT("OK"),FLinearColor(.035f,.16f,.085f));Confirm->OnClicked.AddDynamic(this,&UPigstyWidget::UnlockDismissed);
    UnlockShade->SetVisibility(ESlateVisibility::Collapsed);
}
void UPigstyWidget::UpdateUnlockModal(float Delta)
{
    auto* PC=Controller();auto* G=PC ? PC->Game() : nullptr;if(!G || !UnlockShade)return;
    const auto Phase=G->State()->Phase;const int N=G->PendingUnlockLevel();const int StageKey=G->PendingStageNoticeKey();const bool Show=N>0 && (Phase==EPigstyPhase::Won || Phase==EPigstyPhase::Menu);
    UnlockShade->SetVisibility(Show ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);if(!Show){DisplayedUnlock=0;return;}
    if(DisplayedUnlock!=N){DisplayedUnlock=N;UnlockAge=0;UnlockList->ClearChildren();UnlockSubtitle->SetText(FText::FromString(FString::Printf(TEXT("L%d"),N)));
        auto Reward=[&](FName Picture,const FString& Tag,const FString& Title,const FString& Detail){
            auto* Card=WidgetTree->ConstructWidget<UBorder>();Card->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.87f,.92f,.80f),10.f));Card->SetPadding(FMargin(12));UnlockList->AddChild(Card);if(auto* S=Cast<UVerticalBoxSlot>(Card->Slot))S->SetPadding(FMargin(0,4));
            auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();Card->SetContent(Row);Icon(Row,Picture,66);auto* Words=WidgetTree->ConstructWidget<UVerticalBox>();Row->AddChild(Words);if(auto* S=Cast<UHorizontalBoxSlot>(Words->Slot)){S->SetPadding(FMargin(10,0,0,0));S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));}
            Text(Words,Tag,11,FLinearColor(.24f,.37f,.15f));auto* T=Text(Words,Title,21,FLinearColor(.035f,.16f,.085f));T->SetAutoWrapText(true);Words->SetToolTipText(FText::FromString(Detail));
        };
        const FName Images[]={TEXT("Patch"),TEXT("Launcher"),TEXT("Hay"),TEXT("Mortar"),TEXT("Mud"),TEXT("Hive"),TEXT("Scarecrow")};
        static_assert(sizeof(Images)/sizeof(Images[0])==PigstyDefenseCount,"Unlock icons must cover every defense");
        TArray<FPigstyUnlock> Rewards=StageKey>0 ? TArray<FPigstyUnlock>{{EDefenseKind(StageKey/100),false,StageKey%100/10,StageKey%10}} : G->Balance->UnlocksAfterLevel(N);
        for(const auto& U:Rewards){if(StageKey==0 && G->ProgressSave->WallOnlyUnlocks.Contains(N) && U.Kind!=EDefenseKind::HayBarricade)continue;if(StageKey==0 && G->ProgressSave->WallOnlyUnlocks.Contains(N) && U.Tier<4)continue;const auto& D=G->Balance->Defense(U.Kind);Reward(Images[int(U.Kind)],U.Tier>=4 ? FString::Printf(TEXT("%d / Evolution"),U.Tier) : U.bSpecialty ? FString(TEXT("3 / Specialties")) : FString(TEXT("Blueprint")),D.Name.ToString()+(U.Branch>0 ? TEXT(" / ")+PigstyInfo::ShortBranch(U.Kind,U.Branch,U.Tier) : FString()),U.Tier>=4 ? U.Kind==EDefenseKind::Beehive && U.Branch==1 ? TEXT("Healing apiary ascension: stronger healing, emergency reserves and two-tower support.") : U.Branch==2 ? TEXT("The scatter branch can now evolve. Full details are in the almanac.") : TEXT("Both branches can now evolve. Full details are in the almanac.") : U.bSpecialty ? D.BranchAName.ToString()+TEXT(" / ")+D.BranchBName.ToString() : TEXT("Build it on your next run. Full details are in the almanac."));}
        const auto& Next=G->Balance->Levels[N];if(StageKey==0)Reward(TEXT("LevelMap"),TEXT("Level"),FString::Printf(TEXT("%02d  %s"),N+1,*Next.Title.ToString()),FString::Printf(TEXT("%d waves · %d starting corn"),Next.Waves.Num(),Next.StartingCorn));G->PlaySound(TEXT("upgrade"),.8f);
    }
    UnlockAge+=Delta;const float Scale=UnlockAge<.65f ? 1-.035f*FMath::Exp(-UnlockAge*8)*FMath::Cos(UnlockAge*16) : 1;UnlockCard->SetRenderScale(FVector2D(Scale));
}
void UPigstyWidget::UnlockDismissed()
{
    if(!HasUnlockPrompt())return;if(auto* P=Controller()){P->Game()->AcknowledgeUnlock();P->Game()->PlaySound(TEXT("click"),.4f);}DisplayedUnlock=0;UnlockShade->SetVisibility(ESlateVisibility::Collapsed);
}

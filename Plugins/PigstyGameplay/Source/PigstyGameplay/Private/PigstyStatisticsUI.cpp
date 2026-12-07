#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Button.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Misc/ConfigCacheIni.h"
#include "Dom/JsonObject.h"

namespace {
FString Compact(double V){if(V>=1000000)return FString::Printf(TEXT("%.1fM"),V/1000000);if(V>=1000)return FString::Printf(TEXT("%.1fK"),V/1000);return FString::Printf(V<10 && V>0 ? TEXT("%.1f") : TEXT("%.0f"),V);}
const FLinearColor StatsInk(.07f,.24f,.18f),StatsCream(1,.97f,.87f),StatsGreen(.12f,.42f,.30f);
}
void UPigstyWidget::BuildStatsLayers(UCanvasPanel* Root)
{
    auto* Entry=WidgetTree->ConstructWidget<UVerticalBox>();StatsEntry=Action(Entry,TEXT("Statistics"),TEXT(""),StatsGreen);StatsEntry->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsClicked);StatsEntry->SetToolTipText(FText::FromString(TEXT("Statistics [Tab]")));
    auto* ES=Root->AddChildToCanvas(Entry);ES->SetAnchors(FAnchors(1,0));ES->SetAlignment({1,0});ES->SetPosition({-104,20});ES->SetAutoSize(true);ES->SetZOrder(12);
    auto Legend=[&](UPanelWidget* Parent){auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();Parent->AddChild(Row);Text(Row,TEXT("Damage"),10,FLinearColor(.76f,.43f,.05f));Text(Row,TEXT("  /  Support"),10,FLinearColor(.08f,.48f,.37f));};
    auto Border=[&](FLinearColor C,FMargin Padding){auto* B=WidgetTree->ConstructWidget<UBorder>();B->SetBrush(FSlateRoundedBoxBrush(C,10));B->SetPadding(Padding);return B;};
    StatsPanel=Border(StatsCream,FMargin(12));auto* Side=WidgetTree->ConstructWidget<UVerticalBox>();StatsPanel->AddChild(Side);
    auto* PS=Root->AddChildToCanvas(StatsPanel);PS->SetAnchors(FAnchors(0,0));PS->SetPosition({20,190});PS->SetSize({270,330});PS->SetZOrder(18);
    auto* Head=WidgetTree->ConstructWidget<UHorizontalBox>();Side->AddChild(Head);StatsTitle=Text(Head,TEXT("THIS WAVE"),13);auto* Expand=Action(Head,TEXT("Inspect"),TEXT(""),StatsGreen);Expand->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsExpanded);
    auto* Buttons=WidgetTree->ConstructWidget<UHorizontalBox>();Side->AddChild(Buttons);
    auto* Scope=Action(Buttons,TEXT("Flag"),TEXT(""),StatsGreen);Scope->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsScope);Scope->SetToolTipText(FText::FromString(TEXT("This wave / whole level")));
    auto* Mode=Action(Buttons,TEXT("Statistics"),TEXT(""),StatsGreen);Mode->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsMode);Mode->SetToolTipText(FText::FromString(TEXT("Contribution / damage / support")));
    Legend(Side);for(int I=0;I<5;++I)AppendStatsRow(Side,false);
    StatsShade=Border(FLinearColor(.025f,.055f,.04f,.88f),FMargin(30));auto* SS=Root->AddChildToCanvas(StatsShade);SS->SetAnchors(FAnchors(0,0,1,1));SS->SetOffsets(FMargin(0));SS->SetZOrder(120);
    auto* Card=Border(StatsCream,FMargin(20));StatsShade->AddChild(Card);auto* Body=WidgetTree->ConstructWidget<UVerticalBox>();Card->AddChild(Body);
    auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();Body->AddChild(Header);Text(Header,TEXT("FIELD REPORT"),23);auto* Close=Action(Header,TEXT("Close"),TEXT(""),StatsGreen);Close->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsClosed);
    auto* Filters=WidgetTree->ConstructWidget<UHorizontalBox>();Body->AddChild(Filters);
    auto* F1=Action(Filters,TEXT("Flag"),TEXT("Wave"),StatsGreen,&StatsScopeLabel);F1->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsScope);
    auto* F2=Action(Filters,TEXT("Statistics"),TEXT("Contribution"),StatsGreen,&StatsModeLabel);F2->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsMode);
    auto* F3=Action(Filters,TEXT("Blueprint"),TEXT("Each tower"),StatsGreen,&StatsGroupLabel);F3->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsGrouping);
    auto* F4=Action(Filters,TEXT("Damage"),TEXT("Numbers on"),StatsGreen,&StatsNumberLabel);F4->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsNumbers);
    auto* F5=Action(Filters,TEXT("Save"),TEXT("Detail log"),StatsGreen,&StatsRecordLabel);F5->OnClicked.AddDynamic(this,&UPigstyWidget::StatisticsRecording);
    for(UButton* Button:{F1,F2,F3,F4,F5})if(auto* Slot=Cast<UHorizontalBoxSlot>(Button->Slot))Slot->SetPadding(FMargin(0,0,8,0));
    for(UTextBlock* Label:{StatsScopeLabel.Get(),StatsModeLabel.Get(),StatsGroupLabel.Get(),StatsNumberLabel.Get(),StatsRecordLabel.Get()}){Label->SetAutoWrapText(false);Label->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),12));}
    StatsSummary=Text(Body,TEXT(""),13);StatsSummary->SetAutoWrapText(true);
    Text(Body,TEXT("PRESSURE   0 - 100   /   observed each second"),11);
    auto* Chart=WidgetTree->ConstructWidget<UPigstyStatsGraph>();Chart->SetOwningPlayer(GetOwningPlayer());Chart->SetVisibility(ESlateVisibility::HitTestInvisible);auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetHeightOverride(85);Size->AddChild(Chart);Body->AddChild(Size);
    Legend(Body);
    auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>();Body->AddChild(Scroll);if(auto* S=Cast<UVerticalBoxSlot>(Scroll->Slot))S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));StatsRowsBox=WidgetTree->ConstructWidget<UVerticalBox>();Scroll->AddChild(StatsRowsBox);
    auto* Note=Text(Body,TEXT("Contribution includes support. Damage totals never include the same hit twice. Buff / haste attribution is estimated. Repairs and upgrade refills are separate. Score weights: damage 40, shields / mechanics 10, amplification / antiheal 15, healing 15, protection 10, control 5, economy 5."),11);Note->SetAutoWrapText(true);
    StatsPanel->SetVisibility(ESlateVisibility::Collapsed);StatsShade->SetVisibility(ESlateVisibility::Collapsed);
}
void UPigstyWidget::AppendStatsRow(UPanelWidget* Parent,bool Full)
{
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();Parent->AddChild(Row);
    auto* Image=WidgetTree->ConstructWidget<UImage>();auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(Full ? 36 : 28);Size->SetHeightOverride(Full ? 36 : 28);auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();Fit->SetStretch(EStretch::ScaleToFit);Fit->AddChild(Image);Size->AddChild(Fit);Row->AddChild(Size);if(auto* Slot=Cast<UHorizontalBoxSlot>(Size->Slot))Slot->SetVerticalAlignment(VAlign_Center);
    auto* Stack=WidgetTree->ConstructWidget<UVerticalBox>();Row->AddChild(Stack);if(auto* Slot=Cast<UHorizontalBoxSlot>(Stack->Slot)){Slot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));Slot->SetPadding(FMargin(9,4,0,6));}
    auto* Label=Text(Stack,TEXT(""),Full ? 13 : 11);Label->SetAutoWrapText(true);
    auto* Bar=WidgetTree->ConstructWidget<UPigstyContributionBar>();Bar->SetVisibility(ESlateVisibility::HitTestInvisible);Bar->ForceVolatile(true);auto* BarSize=WidgetTree->ConstructWidget<USizeBox>();BarSize->SetHeightOverride(Full ? 10 : 8);BarSize->AddChild(Bar);Stack->AddChild(BarSize);
    (Full ? StatsFullLines : StatsSideLines).Add(Label);(Full ? StatsFullIcons : StatsSideIcons).Add(Image);(Full ? StatsFullBars : StatsSideBars).Add(Bar);(Full ? StatsFullRows : StatsSideRows).Add(Row);
}
int32 UPigstyContributionBar::NativePaint(const FPaintArgs& A,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& E,int32 L,const FWidgetStyle& S,bool B)const
{
    L=Super::NativePaint(A,G,C,E,L,S,B)+1;const FVector2D Size=G.GetLocalSize();const FSlateRoundedBoxBrush Back(FLinearColor(.15f,.27f,.23f,.13f),3);FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(),&Back,ESlateDrawEffect::None,FLinearColor(.15f,.27f,.23f,.13f));
    const float Max=FMath::Max(.001f,Maximum),OW=Size.X*FMath::Clamp(Output/Max,0.f,1.f),SW=Size.X*FMath::Clamp(Support/Max,0.f,1.f);const FSlateColorBrush Gold(FLinearColor(.96f,.63f,.13f)),Teal(FLinearColor(.13f,.63f,.51f));
    if(OW>0)FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(OW,Size.Y),FSlateLayoutTransform()),&Gold,ESlateDrawEffect::None,FLinearColor(.96f,.63f,.13f));
    if(SW>0)FSlateDrawElement::MakeBox(E,L+1,G.ToPaintGeometry(FVector2D(SW,Size.Y),FSlateLayoutTransform(FVector2D(OW,0))),&Teal,ESlateDrawEffect::None,FLinearColor(.13f,.63f,.51f));return L+1;
}
void UPigstyWidget::StatisticsClicked(){auto* P=Controller();if(!P || !P->Game() || P->Game()->State()->Phase==EPigstyPhase::Menu)return;if(CloseStatistics())return;StatsVisible=!StatsVisible;StatsRefresh=0;}
void UPigstyWidget::StatisticsExpanded(){auto* P=Controller();if(!P)return;P->CloseInspect();StatsWasPaused=P->IsPaused();P->bStatsDetails=true;P->SetPause(true);P->Game()->PauseAudio(true);StatsRefresh=0;}
bool UPigstyWidget::CloseStatistics(){auto* P=Controller();if(!P || !P->bStatsDetails)return false;P->bStatsDetails=false;P->SetPause(StatsWasPaused);P->Game()->PauseAudio(StatsWasPaused);StatsRefresh=0;return true;}
void UPigstyWidget::StatisticsClosed(){CloseStatistics();}
void UPigstyWidget::StatisticsScope(){StatsThisWave=!StatsThisWave;StatsRefresh=0;}
void UPigstyWidget::StatisticsMode(){StatsMode=(StatsMode+1)%3;StatsRefresh=0;}
void UPigstyWidget::StatisticsGrouping(){StatsGrouped=!StatsGrouped;StatsRefresh=0;}
void UPigstyWidget::StatisticsNumbers(){auto* P=Controller();if(!P || !P->Game()->Recorder)return;auto& R=*P->Game()->Recorder;R.ShowNumbers=!R.ShowNumbers;if(!R.ShowNumbers)R.Numbers.Empty();if(GConfig){GConfig->SetBool(TEXT("PigstyStatistics"),TEXT("DamageNumbers"),R.ShowNumbers,GGameUserSettingsIni);GConfig->Flush(false,GGameUserSettingsIni);}StatsRefresh=0;}
void UPigstyWidget::StatisticsRecording(){auto* P=Controller();if(P && P->Game()->Recorder){auto& R=*P->Game()->Recorder;R.Detailed=!R.Detailed;R.Event(TEXT("detail_recording"),0,R.Detailed ? 1 : 0);StatsRefresh=0;}}
void UPigstyWidget::UpdateStatsLayers(float Delta)
{
    auto* P=Controller();auto* G=P ? P->Game() : nullptr;if(!G || !StatsPanel)return;auto* R=G->Recorder.Get();const bool Menu=G->State()->Phase==EPigstyPhase::Menu;
    StatsPanel->SetVisibility(StatsVisible && !Menu && !P->bStatsDetails && !P->bDetailsOpen && !P->bInspecting ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);StatsShade->SetVisibility(P->bStatsDetails && !Menu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);StatsEntry->SetVisibility(!Menu && !P->bStatsDetails ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if(auto* Slot=Cast<UCanvasPanelSlot>(StatsPanel->Slot)){const float Y=30+(HUDPanel ? HUDPanel->GetCachedGeometry().GetLocalSize().Y : 150);const float Height=FMath::Clamp(GetCachedGeometry().GetLocalSize().Y-Y-170,190.f,330.f);Slot->SetPosition({20,Y});Slot->SetSize({270,Height});}
    if(!R || (!StatsVisible && !P->bStatsDetails))return;StatsRefresh-=Delta;if(StatsRefresh>0)return;StatsRefresh=.25f;
    const TCHAR* ModeNames[]={TEXT("Contribution"),TEXT("Damage"),TEXT("Support")};StatsTitle->SetText(FText::FromString(FString(StatsThisWave ? TEXT("WAVE  /  ") : TEXT("LEVEL  /  "))+ModeNames[StatsMode]));
    StatsScopeLabel->SetText(FText::FromString(StatsThisWave ? TEXT("Wave") : TEXT("Level")));StatsModeLabel->SetText(FText::FromString(ModeNames[StatsMode]));StatsGroupLabel->SetText(FText::FromString(StatsGrouped ? TEXT("Tower type") : TEXT("Each tower")));StatsNumberLabel->SetText(FText::FromString(R->ShowNumbers ? TEXT("Numbers on") : TEXT("Numbers off")));StatsRecordLabel->SetText(FText::FromString(R->Detailed ? TEXT("Log on") : TEXT("Log off")));
    const auto Team=R->Team(StatsThisWave);const double Seconds=FMath::Max(.01,R->Elapsed(StatsThisWave));auto DPS=[&](double Value){return Seconds<.5 ? FString(TEXT("—")) : Compact(Value/Seconds);};auto Rows=R->Ranking(StatsThisWave,StatsMode,StatsGrouped);
    const FName IconNames[]={TEXT("Patch"),TEXT("Launcher"),TEXT("Hay"),TEXT("Mortar"),TEXT("Mud"),TEXT("Hive"),TEXT("Scarecrow")};
    const double Maximum=Rows.IsEmpty() ? 1 : FMath::Max(.001,R->Score(Rows[0].Total,Team,StatsMode));
    auto PaintRow=[&](int I,bool Full){auto& RowIcons=Full ? StatsFullIcons : StatsSideIcons;auto& Bars=Full ? StatsFullBars : StatsSideBars;const auto& X=Rows[I];RowIcons[I]->SetBrushFromTexture(Texture(IconNames[X.Kind]),true);RowIcons[I]->SetOpacity(X.Alive ? 1 : .55f);const auto Parts=R->ScoreParts(X.Total,Team,StatsMode);Bars[I]->Output=Parts.Key;Bars[I]->Support=Parts.Value;Bars[I]->Maximum=Maximum;Bars[I]->SetToolTipText(FText::FromString(FString::Printf(TEXT("Damage %.1f + Support %.1f = %.1f"),Parts.Key,Parts.Value,Parts.Key+Parts.Value)));};
    for(int I=0;I<5;++I){const auto* PanelSlot=Cast<UCanvasPanelSlot>(StatsPanel->Slot);const int VisibleRows=PanelSlot ? FMath::Clamp(int((PanelSlot->GetSize().Y-105)/39),2,5) : 5;const bool Visible=I<VisibleRows && Rows.IsValidIndex(I);StatsSideRows[I]->SetVisibility(Visible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);if(!Visible)continue;PaintRow(I,false);const auto& X=Rows[I];StatsSideLines[I]->SetText(FText::FromString(FString::Printf(TEXT("%d  %s     %s%s"),I+1,StatsGrouped ? *G->Balance->Defense(EDefenseKind(X.Kind)).Name.ToString() : *FString::Printf(TEXT("#%u · L%d"),X.ID,X.Tier),*Compact(R->Score(X.Total,Team,StatsMode)),StatsMode==1 ? TEXT("") : TEXT(" pt"))));StatsSideRows[I]->SetToolTipText(FText::FromString(G->Balance->Defense(EDefenseKind(X.Kind)).Name.ToString()));}
    if(!P->bStatsDetails)return;
    StatsSummary->SetText(FText::FromString(FString::Printf(TEXT("%s damage    %s DPS    %s shield    %s healing    %.0f s     %s"),*Compact(Team.Get(EPigstyMetric::Life)),*DPS(Team.Get(EPigstyMetric::Life)),*Compact(Team.Get(EPigstyMetric::Shield)),*Compact(Team.Get(EPigstyMetric::Heal)),Seconds,R->WriteFailed ? TEXT("Export unavailable; live data retained") : TEXT("Local recording"))));
    while(StatsFullLines.Num()<Rows.Num())AppendStatsRow(StatsRowsBox,true);
    for(int I=0;I<StatsFullLines.Num();++I){StatsFullRows[I]->SetVisibility(I<Rows.Num() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);if(I>=Rows.Num())continue;PaintRow(I,true);const auto& X=Rows[I];const auto& T=X.Total;
        const FString Title=FString::Printf(TEXT("%02d  %s  %s   %s pts   |   %d corn invested"),I+1,*G->Balance->Defense(EDefenseKind(X.Kind)).Name.ToString(),StatsGrouped ? TEXT("") : *FString::Printf(TEXT("#%u · L%d"),X.ID,X.Tier),*Compact(R->Score(T,Team,StatsMode)),X.Investment);
        const FString Detail=FString::Printf(TEXT("%s  /  %s DPS  /  %s shield  /  %s break  /  +%s HP  /  %s guard  /  %s s  /  %s corn"),*Compact(T.Get(EPigstyMetric::Life)),*DPS(T.Get(EPigstyMetric::Life)),*Compact(T.Get(EPigstyMetric::Shield)),*Compact(T.Get(EPigstyMetric::Mechanic)),*Compact(T.Get(EPigstyMetric::Heal)),*Compact(FMath::Max(0.,T.Get(EPigstyMetric::Blocked)-T.Get(EPigstyMetric::GuardCost))+FMath::Max(0.,T.Get(EPigstyMetric::Tanked)-T.Get(EPigstyMetric::GuardCost))),*Compact(T.Get(EPigstyMetric::Control)),*Compact(T.Get(EPigstyMetric::Corn)));
        StatsFullLines[I]->SetText(FText::FromString(Title));StatsFullLines[I]->SetToolTipText(FText::FromString(Detail+TEXT("\n")+FString::Printf(TEXT("Amp / haste estimate: %s · prevented healing: %s · requested healing: %s · kills: %.0f"),*Compact(T.Get(EPigstyMetric::Amp)),*Compact(T.Get(EPigstyMetric::AntiHeal)),*Compact(T.Get(EPigstyMetric::HealRequested)),T.Get(EPigstyMetric::Kills))));
    }
}
int32 UPigstyStatsGraph::NativePaint(const FPaintArgs& A,const FGeometry& G,const FSlateRect& C,FSlateWindowElementList& E,int32 L,const FWidgetStyle& S,bool B)const
{
    L=Super::NativePaint(A,G,C,E,L,S,B)+1;auto* P=Cast<APigstyController>(GetOwningPlayer());auto* R=P && P->Game() ? P->Game()->Recorder.Get() : nullptr;if(!R)return L;const auto& Samples=R->Samples();if(Samples.Num()<2)return L;
    const auto Size=G.GetLocalSize();TArray<FVector2D> Points;const int Start=FMath::Max(0,Samples.Num()-120);
    for(int I=Start;I<Samples.Num();++I)Points.Add(FVector2D((I-Start)*Size.X/FMath::Max(1,Samples.Num()-Start-1),Size.Y-8-Samples[I]->AsObject()->GetNumberField(TEXT("pressure"))*.01f*(Size.Y-16)));
    FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),{FVector2D(0,Size.Y-8),FVector2D(Size.X,Size.Y-8)},ESlateDrawEffect::None,FLinearColor(.5f,.65f,.55f,.5f),true,1);
    FSlateDrawElement::MakeLines(E,L+1,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,FLinearColor(.87f,.39f,.16f),true,2);return L+1;
}

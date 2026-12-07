#include "PigstyPlayer.h"
#include "PigstyWorld.h"
#include "PigstyPriestPresentation.h"
#include "PigstyStatusPresentation.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"

namespace
{
    const FLinearColor IndicatorInk(.035f,.12f,.075f), IndicatorCream(1,.94f,.79f);
    void Box(FSlateWindowElementList& E,int32 L,const FGeometry& G,FVector2D P,FVector2D S,FLinearColor C,float Radius=3)
    {
        if(S.X<=0 || S.Y<=0)return;
        const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius);
        FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(P)),&Brush,ESlateDrawEffect::None,C);
    }
    void Text(FSlateWindowElementList& E,int32 L,const FGeometry& G,FVector2D P,const FString& S,int Size,FLinearColor C,bool Bold=false)
    {FSlateDrawElement::MakeText(E,L,G.ToPaintGeometry(FVector2D(240,50),FSlateLayoutTransform(P)),S,FCoreStyle::GetDefaultFontStyle(Bold ? TEXT("Bold") : TEXT("Regular"),Size),ESlateDrawEffect::None,C);}
    void Lines(FSlateWindowElementList& E,int32 L,const FGeometry& G,const TArray<FVector2D>& Points,FLinearColor C,float Width=2.5f)
    {FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,C,true,Width);}
}
int32 UPigstySymbol::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    const int32 L=Super::NativePaint(Args,G,Cull,E,Layer,Style,Enabled)+1;
    const FVector2D S=G.GetLocalSize();const float K=FMath::Min(S.X,S.Y);
    auto Line=[&](std::initializer_list<FVector2D> P){TArray<FVector2D> Scaled;for(auto V:P)Scaled.Add(V*K);Lines(E,L,G,Scaled,Tint,FMath::Max(2.f,K*.10f));};
    if(Symbol==TEXT("Statistics")){Box(E,L,G,S*FVector2D(.13f,.56f),S*FVector2D(.17f,.3f),Tint,2);Box(E,L,G,S*FVector2D(.42f,.32f),S*FVector2D(.17f,.54f),Tint,2);Box(E,L,G,S*FVector2D(.71f,.12f),S*FVector2D(.17f,.74f),Tint,2);}
    else if(Symbol==TEXT("Pause")){Box(E,L,G,S*FVector2D(.23f,.15f),S*FVector2D(.18f,.7f),Tint);Box(E,L,G,S*FVector2D(.59f,.15f),S*FVector2D(.18f,.7f),Tint);}
    else if(Symbol==TEXT("Play")) Line({{.27f,.17f},{.8f,.5f},{.27f,.83f},{.27f,.17f}});
    else if(Symbol==TEXT("Close")) {Line({{.2f,.2f},{.8f,.8f}});Line({{.8f,.2f},{.2f,.8f}});}
    else if(Symbol==TEXT("Upgrade")) {Line({{.2f,.46f},{.5f,.15f},{.8f,.46f}});Line({{.2f,.78f},{.5f,.47f},{.8f,.78f}});}
    else if(Symbol==TEXT("Repair")) {Line({{.23f,.82f},{.62f,.43f},{.78f,.44f},{.88f,.28f},{.76f,.15f},{.66f,.28f},{.56f,.18f},{.45f,.32f},{.46f,.48f},{.1f,.82f},{.23f,.82f}});}
    else if(Symbol==TEXT("Flag")) {Line({{.2f,.9f},{.2f,.13f},{.8f,.13f},{.64f,.36f},{.8f,.55f},{.2f,.55f}});}
    else if(Symbol==TEXT("Enemy")) {TArray<FVector2D> Head;for(int32 I=0;I<=16;++I){const float Angle=I*2*PI/16;Head.Add(FVector2D(.5f+FMath::Cos(Angle)*.17f,.28f+FMath::Sin(Angle)*.17f)*K);}Lines(E,L,G,Head,Tint,2);Line({{.15f,.87f},{.2f,.66f},{.35f,.55f},{.65f,.55f},{.8f,.66f},{.85f,.87f},{.15f,.87f}});}
    else if(Symbol==TEXT("Quit")) {Line({{.45f,.16f},{.15f,.16f},{.15f,.84f},{.45f,.84f}});Line({{.4f,.5f},{.88f,.5f},{.67f,.3f}});Line({{.88f,.5f},{.67f,.7f}});}
    else if(Symbol==TEXT("Restart")) {Line({{.77f,.3f},{.55f,.13f},{.25f,.23f},{.12f,.53f},{.3f,.82f},{.67f,.82f},{.85f,.65f}});Line({{.77f,.1f},{.77f,.34f},{.52f,.34f}});}
    else if(Symbol==TEXT("Help")) {Line({{.25f,.28f},{.38f,.13f},{.66f,.13f},{.78f,.3f},{.67f,.45f},{.5f,.52f},{.5f,.65f}});Box(E,L,G,S*FVector2D(.44f,.8f),S*.12f,Tint);}
    else if(Symbol==TEXT("Inspect")){TArray<FVector2D> Ring;for(int32 I=0;I<=20;++I){const float A=I*PI/10;Ring.Add(FVector2D(.42f+.28f*FMath::Cos(A),.42f+.28f*FMath::Sin(A))*K);}Lines(E,L,G,Ring,Tint,2);Line({{.63f,.63f},{.9f,.9f}});}
    else if(Symbol==TEXT("Lock")){Line({{.25f,.45f},{.25f,.25f},{.4f,.1f},{.6f,.1f},{.75f,.25f},{.75f,.45f}});Box(E,L,G,S*FVector2D(.13f,.43f),S*FVector2D(.74f,.5f),Tint,3);}
    else if(Symbol==TEXT("Priest")){Box(E,L,G,S*FVector2D(.1f,.35f),S*FVector2D(.8f,.3f),Tint);Box(E,L,G,S*FVector2D(.35f,.1f),S*FVector2D(.3f,.8f),Tint);}
    else if(Symbol==TEXT("Mud")){Line({{.2f,.8f},{.8f,.8f},{.8f,.9f},{.2f,.9f},{.2f,.8f}});Line({{.5f,.8f},{.5f,.4f},{.2f,.4f},{.8f,.4f}});Line({{.2f,.18f},{.12f,.3f}});Line({{.8f,.18f},{.88f,.3f}});}
    else if(Symbol==TEXT("Beam")){Line({{.12f,.72f},{.83f,.2f}});Line({{.23f,.84f},{.94f,.32f}});Line({{.12f,.42f},{.17f,.12f},{.35f,.22f}});}
    else if(Symbol==TEXT("Cluster")){Line({{.5f,.14f},{.5f,.46f},{.18f,.8f}});Line({{.5f,.46f},{.83f,.8f}});Box(E,L,G,S*FVector2D(.08f,.72f),S*.18f,Tint,3);Box(E,L,G,S*FVector2D(.74f,.72f),S*.18f,Tint,3);}
    else if(Symbol==TEXT("Solar")){Line({{.5f,.1f},{.5f,.24f}});Line({{.5f,.76f},{.5f,.9f}});Line({{.1f,.5f},{.24f,.5f}});Line({{.76f,.5f},{.9f,.5f}});Line({{.26f,.25f},{.74f,.75f}});Line({{.74f,.25f},{.26f,.75f}});Box(E,L,G,S*.34f,S*.32f,Tint,7);}
    else if(Symbol==TEXT("Repel")){Line({{.15f,.15f},{.15f,.85f}});Line({{.35f,.5f},{.86f,.5f},{.65f,.27f}});Line({{.86f,.5f},{.65f,.73f}});}
    else if(Symbol==TEXT("Fatigue")){Line({{.16f,.15f},{.8f,.82f},{.8f,.5f}});Line({{.8f,.82f},{.48f,.82f}});}
    else if(Symbol==TEXT("Briar")){Line({{.5f,.12f},{.82f,.5f},{.5f,.88f},{.18f,.5f},{.5f,.12f}});Line({{.12f,.15f},{.35f,.34f},{.1f,.37f}});Line({{.88f,.85f},{.65f,.66f},{.9f,.63f}});}
    else if(Symbol==TEXT("Info")){Line({{.5f,.41f},{.5f,.76f}});Box(E,L,G,S*FVector2D(.45f,.23f),S*.1f,Tint,2);Line({{.25f,.12f},{.75f,.12f},{.9f,.3f},{.9f,.7f},{.75f,.88f},{.25f,.88f},{.1f,.7f},{.1f,.3f},{.25f,.12f}});}
    else if(Symbol==TEXT("More")){for(float X:{.17f,.45f,.73f})Box(E,L,G,FVector2D(X,.43f)*K,FVector2D(.12f)*K,Tint,K*.06f);}
    else if(Symbol==TEXT("Clock")){Line({{.28f,.12f},{.72f,.12f},{.9f,.3f},{.9f,.7f},{.72f,.88f},{.28f,.88f},{.1f,.7f},{.1f,.3f},{.28f,.12f}});Line({{.5f,.27f},{.5f,.51f},{.69f,.62f}});}
    else if(Symbol==TEXT("Range")){Line({{.12f,.38f},{.12f,.12f},{.38f,.12f}});Line({{.62f,.12f},{.88f,.12f},{.88f,.38f}});Line({{.88f,.62f},{.88f,.88f},{.62f,.88f}});Line({{.38f,.88f},{.12f,.88f},{.12f,.62f}});Box(E,L,G,S*.43f,S*.14f,Tint,2);}
    else if(Symbol==TEXT("Health")){Line({{.5f,.85f},{.14f,.5f},{.12f,.29f},{.28f,.15f},{.44f,.18f},{.5f,.3f},{.56f,.18f},{.72f,.15f},{.88f,.29f},{.86f,.5f},{.5f,.85f}});}
    else if(Symbol==TEXT("Damage")){Line({{.16f,.85f},{.73f,.14f},{.87f,.12f},{.85f,.29f},{.29f,.86f}});Line({{.22f,.53f},{.48f,.78f}});}
    else if(Symbol==TEXT("Splash")){Line({{.5f,.08f},{.61f,.34f},{.9f,.21f},{.74f,.49f},{.94f,.72f},{.64f,.68f},{.51f,.93f},{.38f,.69f},{.1f,.79f},{.26f,.5f},{.07f,.29f},{.38f,.33f},{.5f,.08f}});}
    else if(Symbol==TEXT("Speed")){Line({{.12f,.27f},{.47f,.5f},{.12f,.73f}});Line({{.49f,.27f},{.85f,.5f},{.49f,.73f}});}
    else if(Symbol==TEXT("Shield") || Symbol==TEXT("Armor")){Line({{.5f,.1f},{.85f,.24f},{.79f,.63f},{.5f,.88f},{.21f,.63f},{.15f,.24f},{.5f,.1f}});}
    else if(Symbol==TEXT("Focus")){Line({{.5f,.08f},{.5f,.32f}});Line({{.5f,.68f},{.5f,.92f}});Line({{.08f,.5f},{.32f,.5f}});Line({{.68f,.5f},{.92f,.5f}});Line({{.28f,.28f},{.72f,.28f},{.72f,.72f},{.28f,.72f},{.28f,.28f}});}
    else if(Symbol==TEXT("Water") || Symbol==TEXT("Poison") || Symbol==TEXT("AntiHeal") || Symbol==TEXT("Slow")){Line({{.5f,.08f},{.77f,.46f},{.81f,.7f},{.67f,.86f},{.32f,.86f},{.17f,.7f},{.22f,.46f},{.5f,.08f}});if(Symbol==TEXT("AntiHeal"))Line({{.14f,.87f},{.88f,.12f}});else if(Symbol==TEXT("Slow"))Line({{.33f,.5f},{.5f,.68f},{.67f,.5f}});}
    else if(Symbol==TEXT("Reflect")){Line({{.83f,.24f},{.43f,.24f},{.22f,.45f},{.44f,.69f},{.78f,.69f}});Line({{.4f,.11f},{.2f,.25f},{.4f,.4f}});}
    else if(Symbol==TEXT("Taunt")){Line({{.12f,.5f},{.32f,.24f},{.68f,.24f},{.88f,.5f},{.68f,.76f},{.32f,.76f},{.12f,.5f}});Box(E,L,G,S*.41f,S*.18f,Tint,4);}
    else if(Symbol==TEXT("Blueprint")){Line({{.18f,.1f},{.8f,.1f},{.8f,.87f},{.18f,.87f},{.18f,.1f}});Line({{.32f,.5f},{.49f,.32f},{.67f,.5f},{.67f,.71f},{.32f,.71f},{.32f,.5f}});}
    else if(Symbol==TEXT("Save")){Line({{.16f,.12f},{.75f,.12f},{.87f,.26f},{.87f,.87f},{.16f,.87f},{.16f,.12f}});Line({{.31f,.12f},{.31f,.39f},{.69f,.39f},{.69f,.12f}});Line({{.32f,.86f},{.32f,.59f},{.69f,.59f},{.69f,.86f}});}
    else if(Symbol==TEXT("Gate")){Line({{.16f,.87f},{.16f,.25f},{.84f,.25f},{.84f,.87f}});Line({{.08f,.16f},{.92f,.16f}});}
    else if(Symbol==TEXT("Crown")){Line({{.15f,.3f},{.34f,.49f},{.5f,.17f},{.66f,.49f},{.86f,.3f},{.75f,.83f},{.25f,.83f},{.15f,.3f}});}
    else if(Symbol==TEXT("Nuclear")){for(int I=0;I<3;++I){const float A=I*120;TArray<FVector2D> P;for(FVector2D V:{FVector2D(.1f,0),FVector2D(.4f,0),FVector2D(.2f,.32f),FVector2D(.05f,.09f)}){const FVector D(V.X,V.Y,0);const FVector Q=D.RotateAngleAxis(A,FVector::UpVector);P.Add((FVector2D(.5f)+FVector2D(Q.X,Q.Y))*K);}Lines(E,L,G,P,Tint,2);}Box(E,L,G,S*.45f,S*.1f,Tint,2);}
    else if(Symbol==TEXT("Star"))
    {
        TArray<FVector2D>P;for(int32 I=0;I<=10;++I){const float A=-PI*.5f+I*PI/5,R=I%2 ? .21f : .44f;P.Add(FVector2D(.5f+FMath::Cos(A)*R,.5f+FMath::Sin(A)*R)*K);}Lines(E,L,G,P,Tint,2);
    }
    else {Line({{.15f,.5f},{.4f,.75f},{.85f,.2f}});}
    return L;
}
void UPigstyIndicators::AddHarvest(FVector Position,int32 Amount)
{if(Amount>0)HarvestFloats.Add({Position,Amount,0});}
bool UPigstyIndicators::ShowsHealth(AActor* Actor) const
{
    const auto* PC=Cast<APigstyController>(GetOwningPlayer());if(!PC || !PC->Game() || !PC->Game()->IsPlayable())return false;
    if(auto* Enemy=Cast<APigstyInvader>(Actor))return Enemy->IsAlive() && (Enemy->Tier>=3 || Enemy->Health->Current<Enemy->Health->Maximum-.01f || PC->HoverInvader.Get()==Enemy || PC->SelectedInvader.Get()==Enemy || !PigstyStatusUI::Collect(Enemy).IsEmpty());
    if(auto* D=Cast<APigstyDefense>(Actor))return D->Health->IsAlive() && (D->Health->Current<D->Health->Maximum-.01f || D->BurnRemaining>0 || (D->IsBarricade() && (PC->SelectedDefense.Get()==D || PC->HoverDefense()==D)) || !PigstyStatusUI::Collect(D).IsEmpty());
    return false;
}
void UPigstyIndicators::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta);auto* PC=Cast<APigstyController>(GetOwningPlayer());auto* G=PC ? PC->Game() : nullptr;if(!G)return;
    const float Step=PC->IsPaused() ? 0 : Delta;
    auto Update=[&](AActor* Actor,UPigstyHealth* HP)
    {
        const float Ratio=HP->Current/HP->Maximum;const TWeakObjectPtr<AActor> Key(Actor);
        auto* Existing=HealthVisuals.Find(Key);
        if(!Existing){FPigstyHealthVisual Initial;Initial.Last=Initial.Trail=Ratio;HealthVisuals.Add(Key,Initial);return;}
        auto& V=*Existing;
        if(Ratio<V.Last-.001f){V.Delay=.18f;V.Flash=.10f;V.Trail=FMath::Max(V.Trail,V.Last);}
        else if(Ratio>V.Last)V.Trail=Ratio;
        V.Last=Ratio;V.Delay-=Step;V.Flash=FMath::Max(0.f,V.Flash-Step);
        if(V.Delay<=0)V.Trail=FMath::FInterpConstantTo(V.Trail,Ratio,Step,1.8f);
    };
    for(APigstyInvader* E:G->Invaders)if(E && E->IsAlive())Update(E,E->Health);
    for(APigstyDefense* D:G->Defenses)if(D && D->Health->IsAlive())Update(D,D->Health);
    for(auto It=HealthVisuals.CreateIterator();It;++It)if(!It.Key().IsValid() || It.Key()->IsActorBeingDestroyed())It.RemoveCurrent();
    for(auto& H:HarvestFloats)H.Age+=Step;
    HarvestFloats.RemoveAll([](const FPigstyHarvestFloat& H){return H.Age>1.6f;});
}
int32 UPigstyIndicators::NativePaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Cull,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    const int32 L=Super::NativePaint(Args,Geo,Cull,E,Layer,Style,Enabled)+1;
    auto* PC=Cast<APigstyController>(GetOwningPlayer());auto* G=PC ? PC->Game() : nullptr;if(!G || !G->State() || G->State()->Phase==EPigstyPhase::Menu)return L;
    const float Scale=FMath::Max(.1f,UWidgetLayoutLibrary::GetViewportScale(this));const FVector2D Size=Geo.GetLocalSize();
    auto Project=[&](FVector P,FVector2D& Screen)
    {if(!PC->ProjectWorldLocationToScreen(P,Screen,true))return false;Screen/=Scale;return Screen.X>0 && Screen.X<Size.X && Screen.Y>0 && Screen.Y<Size.Y;};
    FVector2D Pointer(MAX_flt);float MouseX=0,MouseY=0;if(UWidgetLayoutLibrary::GetMousePositionScaledByDPI(PC,MouseX,MouseY))Pointer=FVector2D(MouseX,MouseY);
    auto States=[&](AActor* A){if(auto* Unit=Cast<APigstyInvader>(A))return PigstyStatusUI::Collect(Unit);if(auto* Tower=Cast<APigstyDefense>(A))return PigstyStatusUI::Collect(Tower);return PigstyStatusUI::FList();};
    const auto Task=G->FieldTaskView();
    if(G->FieldLocateUntil>GetWorld()->GetTimeSeconds() && G->FieldPoints.IsValidIndex(G->FieldLocatedSite)){
        FVector2D Q;const FVector Target=G->FieldPoints[G->FieldLocatedSite]+FVector(0,0,80);
        if(!Project(Target,Q)){
            if(PC->ProjectWorldLocationToScreen(Target,Q,true))Q/=Scale;else Q=Size*.5f+FVector2D(Target.X-G->Pig->GetActorLocation().X,Target.Y-G->Pig->GetActorLocation().Y);
            FVector2D D=(Q-Size*.5f).GetSafeNormal();const float T=FMath::Min((Size.X*.5f-36)/FMath::Max(.001f,FMath::Abs(D.X)),(Size.Y*.5f-150)/FMath::Max(.001f,FMath::Abs(D.Y)));const FVector2D At=Size*.5f+D*T,N(-D.Y,D.X);TArray<FVector2D> Arrow={At-D*9+N*7,At+D*12,At-D*9-N*7};Lines(E,L+36,Geo,Arrow,FLinearColor(1,.74f,.12f),3);Text(E,L+37,Geo,At+FVector2D(-15,16),FString::Printf(TEXT("%dm"),FMath::CeilToInt(FVector::Dist2D(Target,G->Pig->GetActorLocation())/100)),12,IndicatorInk,true);
        }
    }
    for(int I=0;I<G->FieldPoints.Num();++I){
        const bool Forward=G->FieldObjectiveKind()==1;
        const bool Visible=Task.State==EPigstyFieldTaskState::Active && (Forward ? G->FieldChoice==INDEX_NONE || G->FieldChoice==I : Task.Site==I);
        if(!Visible)continue;FVector2D P;if(!Project(G->FieldPoints[I]+FVector(0,0,120),P))continue;
        PigstyStatusUI::FList Badges;Badges.Add({Forward ? PigstyStatusUI::EIcon::ForwardHarvest : PigstyStatusUI::EIcon::TimedHarvest,Forward ? G->FieldKills : INDEX_NONE,1});
        PigstyStatusUI::Paint(E,L+35,Geo,Badges,P,1,24,Pointer,StatusCoreIcons,StatusSupportIcons,StatusGrowthIcons,CooperationIcons);
        if(!Forward){Text(E,L+36,Geo,P+FVector2D(16,0),TEXT("E"),13,IndicatorInk,true);Box(E,L+35,Geo,P+FVector2D(-25,28),FVector2D(50,3),IndicatorCream,1);Box(E,L+36,Geo,P+FVector2D(-25,28),FVector2D(50*FMath::Clamp(G->FieldChannel/2.f,0.f,1.f),3),FLinearColor(.2f,.75f,.5f),1);}
        if((G->FieldLocateUntil>GetWorld()->GetTimeSeconds() && G->FieldLocatedSite==I) || FVector2D::Distance(P,Pointer)<30){TArray<FVector2D> Ring;for(int J=0;J<=32;++J){const float A=J*2*PI/32;FVector2D Q;if(Project(G->FieldPoints[I]+FVector(FMath::Cos(A)*(Forward ? 300 : 180),FMath::Sin(A)*(Forward ? 300 : 180),8),Q))Ring.Add(Q);}Lines(E,L+34,Geo,Ring,FLinearColor(.9f,.68f,.1f,.65f),1.7f);}

    }
    TMap<const AActor*,float> AvoidanceLift;
    auto Shield=[&](AActor* A){return PigstyStatusUI::ShieldMeter(Cast<APigstyInvader>(A));};
    auto BaseLift=[&](AActor* A){const int Count=States(A).Num();return (Count>0 ? PigstyStatusUI::Height(Count)+5 : 0.f)+(Shield(A).Visible ? 4 : 0);};
    auto Lift=[&](AActor* A){return BaseLift(A)+AvoidanceLift.FindRef(A);};
    auto LayerFor=[&](AActor* A){return L+((PC->SelectedDefense.Get()==A || PC->SelectedInvader.Get()==A) ? 24 : 0);};
    auto Bar=[&](AActor* A,UPigstyHealth* HP,FLinearColor Color,float Width)
    {
        const int32 L=LayerFor(A);
        if(!ShowsHealth(A))return;FVector P=A->GetActorLocation();float Top=-MAX_flt;
        TArray<UStaticMeshComponent*> Pieces;A->GetComponents(Pieces);for(auto* C:Pieces)if(C->IsVisible())Top=FMath::Max(Top,float(C->Bounds.GetBox().Max.Z));
        TArray<USkeletalMeshComponent*> Skins;A->GetComponents(Skins);for(auto* C:Skins)Top=FMath::Max(Top,float(C->Bounds.GetBox().Max.Z));
        P.Z=(Top>-MAX_flt ? Top : float(A->GetComponentsBoundingBox(true).Max.Z))+18;
        FVector2D Screen;if(!Project(P,Screen))return;Screen.X-=Width*.5f;Screen.Y-=Lift(A);
        const auto Meter=Shield(A);const auto* V=HealthVisuals.Find(TWeakObjectPtr<AActor>(A));const float Ratio=FMath::Clamp(HP->Current/HP->Maximum,0.f,1.f);
        Box(E,L,Geo,Screen-FVector2D(2),FVector2D(Width+4,Meter.Visible ? 17 : 14),IndicatorCream,5);
        Box(E,L+1,Geo,Screen,FVector2D(Width,10),IndicatorInk,3);
        if(V)Box(E,L+2,Geo,Screen,FVector2D(Width*V->Trail,10),FLinearColor(1,.72f,.18f),3);
        Box(E,L+3,Geo,Screen,FVector2D(Width*Ratio,10),V && V->Flash>0 ? FLinearColor::White : Color,3);
        if(Meter.Visible){Box(E,L+2,Geo,Screen+FVector2D(0,10),FVector2D(Width,3),FLinearColor(.09f,.12f,.17f),1);Box(E,L+3,Geo,Screen+FVector2D(0,10),FVector2D(Width*Meter.Fraction,3),Meter.Tint,1);}
    };
    TArray<FSlateRect> Labels;
    auto Plate=[&](FVector World,const FString& Caption,FLinearColor Background,float Width=60.f,bool Compact=false)
    {
        FVector2D Anchor;if(!Project(World,Anchor))return;const float Height=Compact ? 15 : 20;FVector2D P=Anchor+(Compact ? FVector2D(7,-18) : FVector2D(-Width*.5f,-12));
        for(int Try=0;Try<4;++Try){bool Overlap=false;const FSlateRect R(P.X,P.Y,P.X+Width,P.Y+Height+2);for(const auto& O:Labels)if(FSlateRect::DoRectanglesIntersect(R,O)){Overlap=true;break;}if(!Overlap)break;P.Y-=Height+3;}
        P.X=FMath::Clamp(P.X,3.f,FMath::Max(3.f,float(Size.X)-Width-3));P.Y=FMath::Max(3.f,float(P.Y));Labels.Add(FSlateRect(P.X,P.Y,P.X+Width,P.Y+Height+2));
        if(Compact)Lines(E,L+6,Geo,{Anchor,P+FVector2D(2,Height)},FLinearColor(.52f,.40f,.13f,.65f),1);
        Box(E,L+7,Geo,P,FVector2D(Width,Height),Background,3);
        FSlateDrawElement::MakeText(E,L+8,Geo.ToPaintGeometry(FVector2D(Width,Height),FSlateLayoutTransform(P+FVector2D(Compact ? 3 : 5,0))),Caption,FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Compact ? 10 : 12),ESlateDrawEffect::None,IndicatorInk);
    };
    auto TopOf=[&](AActor* Actor){FVector P=Actor->GetActorLocation();float Top=float(P.Z);TArray<UMeshComponent*> Meshes;Actor->GetComponents(Meshes);for(auto* Mesh:Meshes)if(Mesh->IsVisible())Top=FMath::Max(Top,float(Mesh->Bounds.GetBox().Max.Z));P.Z=Top+18;return P;};
    auto Glyph=[&](UTexture2D* Texture,FVector2D Center,float Side,float Alpha=1.f,int32 GlyphLayer=INDEX_NONE)
    {
        if(!Texture)return;const FVector2D Source(Texture->GetSizeX(),Texture->GetSizeY());const FVector2D Extent=Source*(Side/FMath::Max(Source.X,Source.Y));
        FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.ImageSize=Source;
        FSlateDrawElement::MakeBox(E,GlyphLayer==INDEX_NONE ? L+6 : GlyphLayer,Geo.ToPaintGeometry(Extent,FSlateLayoutTransform(Center-Extent*.5f)),&Brush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
    };
    struct FVitalBlock{AActor* Actor;FVector2D Anchor;float HalfWidth,Height;int Priority;};TArray<FVitalBlock,TInlineAllocator<128>> Vitals;
    auto Reserve=[&](AActor* A,int Order){FVector2D Anchor;if(!ShowsHealth(A) || !Project(TopOf(A),Anchor))return;const int Count=States(A).Num();const float W=FMath::Max(45.f,FMath::Min(5,Count)*23.f*.5f+5);int Priority=Order+2;if(PC->SelectedInvader.Get()==A || PC->SelectedDefense.Get()==A)Priority=-2;else if(auto* Unit=Cast<APigstyInvader>(A))if(Unit->IsBoss())Priority=-1;Vitals.Add({A,Anchor,W,18+PigstyStatusUI::Height(Count)+(Shield(A).Visible ? 4 : 0),Priority});};
    int Order=0;for(APigstyInvader* A:G->Invaders)if(A && A->IsAlive())Reserve(A,Order++);for(APigstyDefense* D:G->Defenses)if(D && D->Health->IsAlive())Reserve(D,Order++);
    Vitals.StableSort([](const FVitalBlock& A,const FVitalBlock& B){return A.Priority<B.Priority;});TArray<FSlateRect,TInlineAllocator<128>> Occupied;
    for(const auto& V:Vitals){float Extra=0;FSlateRect Bounds;for(int Try=0;Try<5;++Try){const float Top=V.Anchor.Y-BaseLift(V.Actor)-Extra-3;Bounds=FSlateRect(V.Anchor.X-V.HalfWidth,Top,V.Anchor.X+V.HalfWidth,Top+V.Height);bool Hit=false;for(const auto& Old:Occupied)if(FSlateRect::DoRectanglesIntersect(Bounds,Old)){Hit=true;break;}if(!Hit || Extra>=24 || Top-V.Height-5<4)break;Extra=FMath::Min(24.f,Extra+V.Height+5);}AvoidanceLift.Add(V.Actor,Extra);Occupied.Add(Bounds);if(Extra>0)Lines(E,L,Geo,{V.Anchor+FVector2D(0,4),V.Anchor+FVector2D(0,4-Extra)},FLinearColor(.18f,.27f,.22f,.4f),.8f);}
    auto RankBadge=[&](AActor* Actor,int Rank,bool Enemy,bool HasBar,float BarWidth)
    {
        const int32 L=LayerFor(Actor);
        FVector2D Anchor;if(!Project(TopOf(Actor),Anchor))return;
        Anchor.Y-=Lift(Actor);
        const FVector2D P=Anchor+FVector2D(HasBar || Enemy ? -BarWidth*.5f-20 : -8,HasBar || Enemy ? -4 : -20);
        const bool Selected=PC->SelectedDefense.Get()==Actor || PC->SelectedInvader.Get()==Actor;
        const FLinearColor Color=Selected ? FLinearColor(1,.79f,.34f) : Enemy ? FLinearColor(.62f,.26f,.16f) : FLinearColor(.16f,.38f,.25f);
        if(!HasBar && !Enemy)Lines(E,L+6,Geo,{P+FVector2D(8,16),Anchor},Color,1);
        Box(E,L+7,Geo,P,FVector2D(16,16),Color,3);
        FSlateDrawElement::MakeText(E,L+8,Geo.ToPaintGeometry(FVector2D(16),FSlateLayoutTransform(P+FVector2D(4,0))),FString::FromInt(Rank),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),11),ESlateDrawEffect::None,Selected ? IndicatorInk : IndicatorCream);
    };
    if(!PC->bInspecting)for(int Lane=0;Lane<G->Routes.Num();++Lane){
        const bool Closed=Lane==2 && G->State()->Wave<G->LevelSpec().ThirdRouteWave;
        Plate(G->Routes[Lane]->Position(0)+FVector(0,0,210),Closed ? FString::Printf(TEXT("3 / W%d"),G->LevelSpec().ThirdRouteWave) : FString::Printf(TEXT("G%d"),Lane+1),Closed ? FLinearColor(.68f,.72f,.65f,.85f) : IndicatorCream,Closed ? 62 : 60);
    }
    for(APigstyDefense* D:G->Defenses)if(D && D->Health->IsAlive())
    {
        RankBadge(D,D->Level,false,ShowsHealth(D),54);
        const auto Badges=States(D);FVector2D Anchor;if(!Badges.IsEmpty() && Project(TopOf(D),Anchor)){Anchor.Y-=Lift(D);PigstyStatusUI::Paint(E,LayerFor(D)+10,Geo,Badges,Anchor+FVector2D(0,Shield(D).Visible ? 18 : 14),5,18,Pointer,StatusCoreIcons,StatusSupportIcons,StatusGrowthIcons,CooperationIcons);}
        if(D->Kind==EDefenseKind::CornPatch && (PC->SelectedDefense.Get()==D || PC->HoverDefense()==D)){
            FVector2D P;if(Project(TopOf(D)+FVector(0,0,27),P)){Box(E,L+4,Geo,P-FVector2D(28,0),FVector2D(56,5),IndicatorCream,2);Box(E,L+5,Geo,P-FVector2D(27,-1),FVector2D(54*D->ProductionProgress,3),FLinearColor(.42f,.65f,.24f),2);}}
    }
    for(APigstyCorn* C:G->Pickups)if(C && !C->IsCollected()){const FString Amount=PigstyRules::CornText(C->Value);Plate(TopOf(C),Amount,FLinearColor(1,.88f,.42f,.94f),FMath::Max(16.f,Amount.Len()*6.f+6),true);}
    for(APigstyAbyssPortal* Portal:G->AbyssPortals)if(IsValid(Portal) && !Portal->IsActorBeingDestroyed() && Portal->Remaining>0){FVector2D Anchor;if(Project(Portal->GetActorLocation()+FVector(0,0,220),Anchor)){PigstyStatusUI::FList Badges;Badges.Add({PigstyStatusUI::EIcon::Portal,Portal->Remaining,1});PigstyStatusUI::Paint(E,L+10,Geo,Badges,Anchor,1,20,Pointer,StatusCoreIcons,StatusSupportIcons,StatusGrowthIcons,CooperationIcons);}}
    for(APigstyInvader* A:G->Invaders)if(A && A->IsAlive()){
        if(A->Tier>1 || PC->SelectedInvader.Get()==A || PC->HoverInvader.Get()==A)RankBadge(A,A->Tier,true,ShowsHealth(A),44);
        Bar(A,A->Health,G->GetWorld()->GetTimeSeconds()-A->LastHealed<1.2f ? FLinearColor(.3f,.85f,.55f) : FLinearColor(.94f,.28f,.20f),44);
        const auto Badges=States(A);FVector2D Anchor;if(!Badges.IsEmpty() && Project(TopOf(A),Anchor)){Anchor.Y-=Lift(A);PigstyStatusUI::Paint(E,LayerFor(A)+10,Geo,Badges,Anchor+FVector2D(0,Shield(A).Visible ? 18 : 14),5,18,Pointer,StatusCoreIcons,StatusSupportIcons,StatusGrowthIcons,CooperationIcons);}
    }
    for(APigstyDefense* D:G->Defenses)if(D && D->Health->IsAlive())Bar(D,D->Health,D->BurnRemaining>0 ? FLinearColor(1,.36f,.07f) : FLinearColor(.27f,.67f,.32f),54);
    if(auto* D=PC->SelectedDefense.Get())if(G->IsPlayable() && !PC->bBuilding)
    {
        TArray<FVector2D> Corners;const FVector Base=D->GetActorLocation()+FVector(0,0,12);
        for(FVector Offset:{FVector(-92,-92,0),FVector(92,-92,0),FVector(92,92,0),FVector(-92,92,0),FVector(-92,-92,0)})
        {FVector2D P;if(Project(Base+Offset,P))Corners.Add(P);}
        if(Corners.Num()==5){Lines(E,L,Geo,Corners,IndicatorCream,6);Lines(E,L+1,Geo,Corners,FLinearColor(.12f,.42f,.23f),3);}
    }
    if(G->Recorder && G->Recorder->ShowNumbers && !PC->bStatsDetails){
        const double Now=G->GetWorld()->GetTimeSeconds();
        for(const auto& N:G->Recorder->Numbers){
            const float Age=Now-N.Born;if(Age<0 || Age>.65f)continue;FVector2D P;if(!Project(N.Position,P))continue;
            const int Lane=N.Periodic ? 4 : N.Serial%4;P+=FVector2D((Lane-2)*13,13-Age*55-(N.Serial%3)*8);
            FLinearColor C(1,.97f,.81f);switch(N.Style){case EPigstyHitStyle::Beam:C={1,.85f,.19f};break;case EPigstyHitStyle::Blast:C={1,.53f,.17f};break;case EPigstyHitStyle::Nuclear:C={.8f,1,.23f};break;case EPigstyHitStyle::Poison:C={.33f,1,.54f};break;case EPigstyHitStyle::Queen:C={.83f,.49f,1};break;case EPigstyHitStyle::Thorns:C={.7f,.88f,.34f};break;case EPigstyHitStyle::Reflect:C={.4f,.88f,1};break;case EPigstyHitStyle::Incoming:C={1,.37f,.32f};break;default:break;}
            const float Alpha=FMath::Clamp((.65f-Age)/.2f,0.f,1.f);C.A=Alpha;
            auto Number=[](float V){return V>=1 ? FString::Printf(TEXT("%.0f"),V) : V>=.05f ? FString::Printf(TEXT("%.1f"),V) : FString(TEXT("<0.1"));};
            const int FontSize=N.Critical ? 18 : N.Periodic ? 12 : 13;const auto Font=FCoreStyle::GetDefaultFontStyle(N.Critical ? TEXT("Bold") : TEXT("Regular"),FontSize);
            auto Print=[&](FString S,FVector2D At,FLinearColor Tint){FSlateDrawElement::MakeText(E,L+68,Geo.ToPaintGeometry(FVector2D(90,24),FSlateLayoutTransform(At+FVector2D(1,1))),S,Font,ESlateDrawEffect::None,FLinearColor(.03f,.04f,.05f,Alpha*.85f));FSlateDrawElement::MakeText(E,L+69,Geo.ToPaintGeometry(FVector2D(90,24),FSlateLayoutTransform(At)),S,Font,ESlateDrawEffect::None,Tint);};
            if(N.Life>0)Print(Number(N.Life),P,C);
            if(N.Shield>0){const FVector2D Q=P+FVector2D(N.Life>0 ? 35 : 0,0);Print(Number(N.Shield),Q,FLinearColor(.35f,.8f,1,Alpha));if(ShieldIcon)Glyph(ShieldIcon,Q+FVector2D(-8,8),11,Alpha,L+70);}
        }
    }
    if(!PC->bInspecting)if(auto* Target=PC->InspectTarget())
    {
        float Radius=0;FLinearColor Color(.25f,.7f,.65f);
        if(auto* Unit=Cast<APigstyInvader>(Target)){Radius=Unit->Kind==EInvaderKind::Captain ? G->Balance->CaptainRadius : Unit->Kind==EInvaderKind::Priest ? Unit->IsBoss() ? 800 : G->Balance->PriestRadius : Unit->Kind==EInvaderKind::Saboteur ? Unit->Spec().FireRange : 0;Color=Unit->Spec().Color;}
        if(auto* Tower=Cast<APigstyDefense>(Target))Radius=Tower->Range();
        TArray<FVector2D> Ring;
        auto FlushRing=[&](){if(Ring.Num()>1)Lines(E,L,Geo,Ring,Color,1.5f);Ring.Reset();};
        for(int32 I=0;I<=64 && Radius>0;++I){const float A=I*2*PI/64;FVector2D P;
            if(Project(Target->GetActorLocation()+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,8),P))Ring.Add(P);
            else FlushRing(); // Never connect separate visible arcs across the screen.
        }
        FlushRing();
        if(auto* Tower=Cast<APigstyDefense>(Target)){
            const float Extra=Tower->Kind==EDefenseKind::Scarecrow ? Tower->Stats().ProtectionRange : Tower->Kind==EDefenseKind::MudSprinkler ? 1050 : Tower->Kind==EDefenseKind::Beehive && Tower->Level==4 && Tower->Branch==1 ? PigstyRules::HiveHealingRange : 0;
            if(Extra>0 && !FMath::IsNearlyEqual(Extra,Radius))for(int Segment=0;Segment<24;++Segment){TArray<FVector2D> Dash;
                for(int J=0;J<=3;++J){const float Angle=(Segment+J/4.f)*2*PI/24;FVector2D Q;if(Project(Target->GetActorLocation()+FVector(FMath::Cos(Angle)*Extra,FMath::Sin(Angle)*Extra,10),Q))Dash.Add(Q);}
                if(Dash.Num()>1)Lines(E,L,Geo,Dash,FLinearColor(.2f,.7f,.82f,.45f),1.5f);
            }
        }
    }
    if(!PC->bInspecting && !PC->bDetailsOpen && G->State()->Phase==EPigstyPhase::WaveActive){
        TArray<APigstyInvader*> Bosses;for(APigstyInvader* B:G->Invaders)if(B && B->IsAlive() && B->IsBoss())Bosses.Add(B);
        const bool Across=Size.X>=1100;const float Width=220;const float Total=Across ? Bosses.Num()*Width+FMath::Max(0,Bosses.Num()-1)*10 : Width;
        for(int I=0;I<Bosses.Num();++I){auto* B=Bosses[I];const auto Badges=States(B);const int Columns=7;const float Height=FMath::Max(54.f,30+PigstyStatusUI::Height(Badges.Num(),Columns));const FVector2D P((Size.X-Total)*.5f+(Across ? I*(Width+10) : 0),FMath::Max(80.f,PC->Interface ? PC->Interface->BattleHeaderBottom() : 80.f)+(Across ? 0 : I*80));const int BL=Layer+80;
            Box(E,BL,Geo,P,FVector2D(Width,Height),FLinearColor(1,.96f,.83f,.94f),7);
            if(EnemyPortraits.IsValidIndex(int(B->Kind)))Glyph(EnemyPortraits[int(B->Kind)],P+FVector2D(23,22),32,1.f,BL+4);
            FSlateDrawElement::MakeText(E,BL+3,Geo.ToPaintGeometry(FVector2D(24,15),FSlateLayoutTransform(P+FVector2D(9,38))),FString::Printf(TEXT("G%d"),B->Lane+1),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10),ESlateDrawEffect::None,IndicatorInk);
            Box(E,BL+1,Geo,P+FVector2D(46,9),FVector2D(164,10),IndicatorInk,2);Box(E,BL+2,Geo,P+FVector2D(46,9),FVector2D(164*B->Health->Current/B->Health->Maximum,10),FLinearColor(.83f,.25f,.18f),2);
            const auto Meter=Shield(B);if(Meter.Visible){Box(E,BL+1,Geo,P+FVector2D(46,19),FVector2D(164,3),FLinearColor(.09f,.12f,.17f),1);Box(E,BL+2,Geo,P+FVector2D(46,19),FVector2D(164*Meter.Fraction,3),Meter.Tint,1);}
            PigstyStatusUI::Paint(E,BL+4,Geo,Badges,P+FVector2D(128,27),Columns,16,Pointer,StatusCoreIcons,StatusSupportIcons,StatusGrowthIcons,CooperationIcons);
        }
    }

    for(APigstyInvader* P:G->Invaders)if(P && P->IsAlive() && P->ReviveWindup>0){
        const auto Souls=P->ReviveSouls.IsEmpty() ? TArray<int32>{P->ReviveSoul} : P->ReviveSouls;int Index=0;
        for(int Soul:Souls){const auto* F=G->Fallen.FindByPredicate([&](const FPigstyFallen& V){return V.Soul==Soul;});
            if(F){const FVector World=G->Routes[F->Lane]->Position(F->Progress)+FVector(0,0,8);FVector2D Source,Destination;
                if(Project(TopOf(P),Source) && Project(World,Destination))PigstyPriestUI::Revival(E,L+16,Geo,P,FString::Printf(TEXT("%d/%d LV.%d %s"),Index+1,Souls.Num(),F->Tier,*G->Balance->Invader(F->Kind).Name.ToString()),Source,Destination,Size,G->GetWorld()->GetTimeSeconds(),Index,StatusSupportIcons);
            }++Index;
        }
    }
    for(const auto& H:HarvestFloats)
    {
        FVector2D P;if(!Project(H.Position,P))continue;P+=FVector2D(-40,-H.Age*35);
        const float Alpha=FMath::Clamp((1.6f-H.Age)/.35f,0.f,1.f);FLinearColor Background=IndicatorCream;Background.A=Alpha;
        Box(E,L+5,Geo,P-FVector2D(6,3),FVector2D(94,34),Background,10);
        Glyph(CornIcon,P+FVector2D(13),26,Alpha);
        auto Color=IndicatorInk;Color.A=Alpha;FSlateDrawElement::MakeText(E,L+6,Geo.ToPaintGeometry(FVector2D(60,30),FSlateLayoutTransform(P+FVector2D(29,0))),TEXT("+")+PigstyRules::CornText(H.Amount),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),20),ESlateDrawEffect::None,Color);
    }
    return L+110;
}

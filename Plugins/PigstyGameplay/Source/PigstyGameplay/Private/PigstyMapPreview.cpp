#include "PigstyFrontend.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateColorBrush.h"
int32 UPigstyMapPreview::NativePaint(const FPaintArgs& Args,const FGeometry& Geo,const FSlateRect& Cull,FSlateWindowElementList& E,int32 L,const FWidgetStyle& Style,bool Enabled)const
{
    L=Super::NativePaint(Args,Geo,Cull,E,L,Style,Enabled)+1;if(!Data || !Data->Maps.IsValidIndex(MapIndex))return L;const auto& M=Data->Maps[MapIndex];const auto Size=Geo.GetLocalSize();const FVector2D Dimensions(M.Maximum.X-M.Minimum.X+1,M.Maximum.Y-M.Minimum.Y+1);const float Scale=FMath::Min(Size.X/Dimensions.X,Size.Y/Dimensions.Y);const FVector2D Offset=(Size-Dimensions*Scale)*.5f;static const FSlateColorBrush Brush(FLinearColor::White);
    auto Point=[&](FIntPoint C){return Offset+FVector2D(C.X-M.Minimum.X,M.Maximum.Y-C.Y)*Scale;};
    FSlateDrawElement::MakeBox(E,L,Geo.ToPaintGeometry(Dimensions*Scale,FSlateLayoutTransform(Offset)),&Brush,ESlateDrawEffect::None,M.GroundColor);
    for(auto C:M.ReservedCells)FSlateDrawElement::MakeBox(E,L+1,Geo.ToPaintGeometry(FVector2D(Scale),FSlateLayoutTransform(Point(C))),&Brush,ESlateDrawEffect::None,FLinearColor(.65f,.32f,.22f));
    const FLinearColor Colors[]={FLinearColor(.75f,.4f,.12f),FLinearColor(.22f,.48f,.75f),FLinearColor(.55f,.3f,.68f)};
    for(int I=0;I<M.StrategyZones.Num();++I){const auto& Z=M.StrategyZones[I];const FLinearColor C=I==0 ? FLinearColor(.95f,.8f,.3f,.25f) : I==1 ? FLinearColor(.2f,.85f,.8f,.25f) : FLinearColor(.5f,.65f,1,.25f);FSlateDrawElement::MakeBox(E,L+1,Geo.ToPaintGeometry(FVector2D(Scale*3),FSlateLayoutTransform(Point(Z.Cell)-FVector2D(Scale))),&Brush,ESlateDrawEffect::None,C);}
    for(int I=0;I<M.Routes.Num();++I){for(auto C:PigstyRules::RoadFootprint(M.Routes[I]))FSlateDrawElement::MakeBox(E,L+1,Geo.ToPaintGeometry(FVector2D(Scale),FSlateLayoutTransform(Point(C))),&Brush,ESlateDrawEffect::None,Colors[I%3]);if(!M.Routes[I].Corners.IsEmpty())FSlateDrawElement::MakeText(E,L+2,Geo.ToPaintGeometry(FVector2D(14),FSlateLayoutTransform(Point(M.Routes[I].Corners[0])-FVector2D(0,10))),FString::FromInt(I+1),FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10),ESlateDrawEffect::None,FLinearColor(.04f,.16f,.1f));}
    for(FVector W:PigstyRules::FieldObjectivePoints(M,Data->CellSize)){const FVector2D P=Point(PigstyRules::WorldToCell(W,Data->CellSize));FSlateDrawElement::MakeBox(E,L+3,Geo.ToPaintGeometry(FVector2D(FMath::Max(4.f,Scale)),FSlateLayoutTransform(P)),&Brush,ESlateDrawEffect::None,FLinearColor(1,.9f,.18f));}
    FSlateDrawElement::MakeBox(E,L+3,Geo.ToPaintGeometry(FVector2D(Scale*2),FSlateLayoutTransform(Point({12,1})-FVector2D(Scale*.5f))),&Brush,ESlateDrawEffect::None,FLinearColor(.85f,.25f,.12f));return L+3;
}

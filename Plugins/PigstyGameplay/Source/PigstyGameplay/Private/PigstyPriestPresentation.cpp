#include "PigstyPriestPresentation.h"
#include "PigstyWorld.h"
#include "PigstyStatusPresentation.h"
#include "PigstyPlayer.h"
#include "Rendering/DrawElements.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"

namespace PigstyPriestUI
{
static const FLinearColor Dark(.035f,.085f,.12f,.94f),Cream(1,.96f,.83f,.97f),Ink(.035f,.12f,.12f);
static const FLinearColor Mint(.18f,.95f,.65f);
static void Box(FSlateWindowElementList& E,int L,const FGeometry& G,FVector2D P,FVector2D S,FLinearColor C,float Radius=3)
{
    if(S.X<=0 || S.Y<=0)return;
    FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius);
    FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(P)),&Brush,ESlateDrawEffect::None,C);
}
static void Path(FSlateWindowElementList& E,int L,const FGeometry& G,const TArray<FVector2D>& P,FLinearColor C,float Width=2)
{FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),P,ESlateDrawEffect::None,C,true,Width);}
void Revival(FSlateWindowElementList& E,int L,const FGeometry& G,const APigstyInvader* /*A*/,const FString& /*Target*/,FVector2D Source,FVector2D Destination,FVector2D Viewport,float Time,int SlotIndex,UTexture2D* SupportAtlas)
{
    const float Side=Destination.X<Viewport.X*.5f ? -1 : 1;
    const FVector2D Start=Source+FVector2D(Side*58,-31),Control=(Start+Destination)*.5f+FVector2D(Side*80,-65);
    auto Point=[&](float T){return Start*FMath::Square(1-T)+Control*(2*(1-T)*T)+Destination*T*T;};
    TArray<FVector2D> Curve;for(int I=0;I<=24;++I)Curve.Add(Point(I/24.f));
    Path(E,L,G,Curve,FLinearColor(.025f,.18f,.13f,.78f),6);Path(E,L+1,G,Curve,FLinearColor(.18f,.95f,.65f,.85f),3);
    for(int I=0;I<3;++I){const float T=FMath::Fmod(Time*.75f+I/3.f,1.f);const FVector2D Q=Point(T);Box(E,L+3,G,Q-FVector2D(3),FVector2D(6),FLinearColor(.78f,1,.88f,.94f),3);}
    const FVector2D Q=Point(.85f),Dir=(Point(.87f)-Point(.83f)).GetSafeNormal(),Normal(-Dir.Y,Dir.X);
    Path(E,L+3,G,{Q-Dir*10+Normal*5,Q,Q-Dir*10-Normal*5},Mint,2.5f);
    const float R=27+FMath::Sin(Time*5)*2;
    for(int I=0;I<4;++I){const float Angle=PI*.25f+I*PI*.5f;const FVector2D U(FMath::Cos(Angle),FMath::Sin(Angle)),V(-U.Y,U.X),C=Destination+U*R;
        const TArray<FVector2D> Bracket={C+V*9-U*7,C+V*9,C-V*9,C-V*9-U*7};Path(E,L+2,G,Bracket,Dark,5);Path(E,L+3,G,Bracket,Mint,2.5f);}
    const FVector2D Label=Destination+FVector2D(Side*35-13,25);
    PigstyStatusUI::FList Badges;Badges.Add({PigstyStatusUI::EIcon::Revive,SlotIndex+1,1});PigstyStatusUI::Paint(E,L+3,G,Badges,Label+FVector2D(13,0),1,24,FVector2D(MAX_flt),nullptr,SupportAtlas);

}
}

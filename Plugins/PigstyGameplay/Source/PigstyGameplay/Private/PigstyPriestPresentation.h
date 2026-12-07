#pragma once
#include "CoreMinimal.h"
class APigstyInvader;
class APigstyController;class UTexture2D;
class FSlateWindowElementList;
struct FGeometry;

// Native vector marks stay sharp and square at every viewport scale.
namespace PigstyPriestUI
{
    void Revival(FSlateWindowElementList& E,int L,const FGeometry& G,const APigstyInvader* A,const FString& Target,FVector2D Source,FVector2D Destination,FVector2D Viewport,float Time,int SlotIndex=0,UTexture2D* SupportAtlas=nullptr);
}

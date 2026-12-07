#pragma once
#include "CoreMinimal.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
class APigstyInvader;class APigstyDefense;class UTexture2D;
namespace PigstyStatusUI
{
enum class EIcon:uint8 { Seal,Blessing,Shield,ShieldEmpty,Protected,Weak,Revive,Portal,Cover,Poison,Vulnerable,AntiHeal,Slow,Root,Rally,Attack,Taunt,Doused,Dousing,Regen,Burn,Rage,Enchant,Bottle,Reflect,Repair,Cast,Briar,Fatigue,Beam,Nectar,MudCoat,ForwardHarvest,TimedHarvest,Paralyzed,Suppressed,DispelImmune,EscortWard,Charge };
struct FBadge {EIcon Icon;int32 Number=INDEX_NONE;float Fill=1;};
using FList=TArray<FBadge,TInlineAllocator<16>>;
FList Collect(const APigstyInvader* Unit);
FList Collect(const APigstyDefense* Tower);
struct FShieldMeter {bool Visible=false;float Fraction=0;FLinearColor Tint=FLinearColor::Blue;};
FShieldMeter ShieldMeter(const APigstyInvader* Unit);
FLinearColor Color(EIcon Icon);
FString Description(const FBadge& Badge);
float Height(int Count,int Columns=5,float Side=18);
void Paint(FSlateWindowElementList& Elements,int Layer,const FGeometry& Geometry,const FList& Badges,FVector2D TopCenter,int Columns=5,float Side=18,FVector2D Pointer=FVector2D(MAX_flt),UTexture2D* Core=nullptr,UTexture2D* Support=nullptr,UTexture2D* Growth=nullptr,UTexture2D* Cooperation=nullptr);
}

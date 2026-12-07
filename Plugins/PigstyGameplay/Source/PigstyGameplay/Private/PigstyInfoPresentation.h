#pragma once
#include "PigstyTypes.h"
class APigstyDefense;class APigstyInvader;
namespace PigstyInfo
{
struct FMetric {FName Icon;FString Value,Hint;};
struct FSummary {FName Portrait;FString Name;int32 Tier=1;float Health=0;TArray<FMetric> Metrics,Abilities;};
FSummary Defense(const FDefenseSpec& Spec,int32 Tier,int32 Branch);
FSummary Enemy(const FInvaderSpec& Spec,int32 Tier,const UPigstyBalance* Balance);
FString DefenseDetails(const FDefenseSpec& Spec,int32 Tier,int32 Branch);
FString EnemyDetails(const FInvaderSpec& Spec,int32 Tier,const UPigstyBalance* Balance);
FString LiveDetails(const APigstyDefense* Defense);
FString LiveDetails(const APigstyInvader* Enemy);
FString ShortBranch(EDefenseKind Kind,int32 Branch,int32 Tier=3);
FString Flavor(EDefenseKind Kind,int32 Tier,int32 Branch);
FName PriorityIcon(EPigstyPriority Priority);
FString PriorityName(EPigstyPriority Priority);
}

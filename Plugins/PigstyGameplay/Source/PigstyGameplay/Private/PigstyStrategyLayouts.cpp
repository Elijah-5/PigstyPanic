#include "PigstyTypes.h"
void UPigstyBalance::ApplyStrategyLayouts()
{

#include "PigstyStrategyLayouts.inl"
    // Spawn times and rosters stay authored; only the displayed arrival estimate follows the new geometry.
    for(auto& L:Levels)for(auto& W:L.Waves)for(auto& F:W.Formations){const auto& P=Maps[L.MapIndex].Routes[F.Lane].Corners;float Length=0;for(int I=1;I<P.Num();++I)Length+=FVector2D::Distance(FVector2D(P[I-1]),FVector2D(P[I]))*CellSize;F.ReferenceProgress=FMath::Max(0.f,Length-1500);F.ArrivalTime=F.StartTime+F.ReferenceProgress/FMath::Max(1.f,F.MarchSpeed);}
}

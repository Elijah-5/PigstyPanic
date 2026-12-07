#include "PigstyTypes.h"

// Candidate-only layouts. All roads occupy full cells; cell scale never changes.
void UPigstyBalance::BuildLateCampaign()
{
    auto Map=[&](const TCHAR* Name,FIntPoint Min,FIntPoint Max,FLinearColor Color,int Theme,TArray<TArray<FIntPoint>> Paths,TArray<int> Widths){FPigstyMapLayout M;M.Name=FText::FromString(Name);M.Minimum=Min;M.Maximum=Max;M.GroundColor=Color;M.Theme=Theme;M.FieldObjective=(Theme==1 || Theme==4 || Theme==5) ? 1 : 2;for(int I=0;I<Paths.Num();++I){FPigstyRouteLayout R;R.Corners=Paths[I];R.WidthCells=Widths[I];M.Routes.Add(R);}Maps.Add(M);};
    Map(TEXT("Harvest crossroads"),{1,0},{22,17},{.43f,.49f,.22f},1,{{{3,16},{3,11},{7,11},{7,5},{11,5},{11,3}},{{20,16},{20,9},{16,9},{16,4},{13,4},{13,3}}},{1,1});
    Map(TEXT("Haymill siege"),{0,0},{23,19},{.48f,.43f,.20f},2,{{{2,18},{2,13},{5,13},{5,7},{8,7},{8,4},{11,4},{11,3}},{{21,15},{21,9},{17,9},{17,4},{13,4},{13,3}}},{2,1});
    Map(TEXT("Irrigation divide"),{0,0},{23,17},{.30f,.46f,.34f},3,{{{3,16},{3,12},{6,12},{6,5},{11,5},{11,3}},{{20,16},{20,11},{17,11},{17,5},{13,5},{13,3}}},{1,2});
    Map(TEXT("Orchard trifork"),{1,0},{22,17},{.47f,.49f,.21f},4,{{{3,16},{3,10},{7,10},{7,4},{11,4},{11,3}},{{20,16},{20,10},{17,10},{17,4},{13,4},{13,3}},{{12,16},{12,8},{12,3}}},{1,1,1});
    Map(TEXT("Sanctuary fields"),{0,0},{23,19},{.40f,.48f,.29f},5,{{{2,18},{2,12},{5,12},{5,5},{10,5},{10,3},{11,3}},{{21,18},{21,12},{18,12},{18,5},{14,5},{14,3},{13,3}},{{12,18},{12,9},{12,3}}},{2,2,1});
    Map(TEXT("Final harvest"),{3,0},{21,14},{.46f,.40f,.27f},6,{{{5,11},{5,7},{8,7},{8,4},{11,4},{11,3}},{{19,11},{19,7},{16,7},{16,4},{13,4},{13,3}},{{12,13},{12,3}}},{2,2,1});
    const float Gaps[6][8]={{11,10,8,12,8,7,6,0},{8,7,13,9,8,12,6,0},{12,10,9,8,14,7,6,0},{10,9,13,8,7,12,0,0},{12,10,8,14,8,7,10,0},{11,10,8,14,8,7,6,0}};
    const TCHAR* Themes[]={TEXT("Split investments; the third assault tests both roads."),TEXT("Defend early; wave three gives room to invest."),TEXT("Ranged fire arrives in packets; repair during wave five."),TEXT("Three short roads; two separate boss encounters."),TEXT("Break the guard while denying the priest's healing."),TEXT("Two-road pressure, rotating peaks, four bosses in relay.")};
    for(int L=9;L<FMath::Min(15,Levels.Num());++L){auto& S=Levels[L];S.MapIndex=3+L-9;S.ThirdRouteWave=Maps[S.MapIndex].Routes.Num()==3 ? (L==12 ? 1 : 3) : 0;S.Tactic=FText::FromString(Themes[L-9]);
        // Move whole authored waves: no bodies, ranks, rewards or boss health are added.
        if(L==10 || L==12)S.Waves.Swap(2,3);if(L==11)S.Waves.Swap(3,4);
        for(int W=0;W<S.Waves.Num();++W){auto& Wave=S.Waves[W];bool Boss=false;for(const auto& E:Wave.Spawns)Boss|=E.Tier==5;
            if(Boss){if(L==13){for(auto& E:Wave.Spawns)E.Lane=0;for(auto& F:Wave.Formations)F.Lane=0;}continue;}
            int LaneOrder[3]={0,0,0};const int N=Maps[S.MapIndex].Routes.Num();const bool Third=N==3 && W+1>=S.ThirdRouteWave;const int Active=Third ? 3 : 2;
            for(int F=0;F<Wave.Formations.Num();++F){auto& Group=Wave.Formations[F];int Lane=Group.Lane;if(Lane>=Active)Lane=(F+W)%2;if(L==10 && !Wave.Recovery)Lane=(F+W)%2;Group.Lane=Lane;const int Batch=LaneOrder[Lane]++;const float Start=.5f+Batch*Gaps[L-9][W]+(Lane==((W+L)%Active) ? 0.f : L==14 ? 3.f : 5.f);float First=MAX_flt;for(const auto& E:Wave.Spawns)if(E.Squad==F)First=FMath::Min(First,E.AtTime);
                for(auto& E:Wave.Spawns)if(E.Squad==F){E.Lane=Lane;E.AtTime=Start+FMath::Max(0.f,E.AtTime-First);}
                Group.StartTime=Start;float Length=0;const auto& Path=Maps[S.MapIndex].Routes[Lane].Corners;for(int I=1;I<Path.Num();++I)Length+=FVector2D::Distance(FVector2D(Path[I-1]),FVector2D(Path[I]))*CellSize;Group.ReferenceProgress=FMath::Max(0.f,Length-1500);Group.ArrivalTime=Start+Group.ReferenceProgress/FMath::Max(1.f,Group.MarchSpeed);
            }
            Wave.MainLane=Wave.Formations.IsEmpty() ? 0 : Wave.Formations[0].Lane;Wave.Spawns.StableSort([](const FPigstySpawn& A,const FPigstySpawn& B){return A.AtTime<B.AtTime;});
        }
    }
}

TSet<FIntPoint> PigstyRules::RoadFootprint(const FPigstyRouteLayout& R)
{
    TSet<FIntPoint> Result;const auto& P=R.Corners;if(P.Num()<2)return Result;TArray<FIntPoint> Q;
    auto Normal=[](FIntPoint D){return FIntPoint(-FMath::Sign(D.Y),FMath::Sign(D.X));};
    for(int I=0;I<P.Num();++I){FIntPoint N;if(I==0)N=Normal(P[1]-P[0]);else if(I==P.Num()-1)N=Normal(P[I]-P[I-1]);else{const auto A=Normal(P[I]-P[I-1]),B=Normal(P[I+1]-P[I]);N=A==B ? A : A+B;}Q.Add(P[I]+N*(FMath::Clamp(R.WidthCells,1,2)-1));}
    for(int I=1;I<P.Num();++I){const int MinX=FMath::Min(FMath::Min(P[I-1].X,P[I].X),FMath::Min(Q[I-1].X,Q[I].X)),MaxX=FMath::Max(FMath::Max(P[I-1].X,P[I].X),FMath::Max(Q[I-1].X,Q[I].X)),MinY=FMath::Min(FMath::Min(P[I-1].Y,P[I].Y),FMath::Min(Q[I-1].Y,Q[I].Y)),MaxY=FMath::Max(FMath::Max(P[I-1].Y,P[I].Y),FMath::Max(Q[I-1].Y,Q[I].Y));for(int X=MinX;X<=MaxX;++X)for(int Y=MinY;Y<=MaxY;++Y)Result.Add({X,Y});}return Result;
}

// Exact body/rank budgets for the new chapters; no hidden health multipliers.
FPigstyWave MakeExtendedPressureWave(const UPigstyBalance& Balance,const FPigstyLevel& Stage,int L,int W)
{
    const int Bodies[5][3]={{30,48,64},{30,48,64},{32,50,68},{32,50,68},{32,52,72}};
    const int Fours[5][3]={{1,2,3},{1,2,3},{1,3,4},{2,3,5},{2,4,6}};
    const ETeam Themes[5][2]={{ETeam::Shield,ETeam::Fast},{ETeam::Full,ETeam::Healing},{ETeam::Breach,ETeam::Full},{ETeam::Command,ETeam::Healing},{ETeam::Full,ETeam::Convoy}};
    FPigstyWave Wave;Wave.Farmhands=Wave.Runners=0;
    Wave.Title=FText::FromString(W==4 ? TEXT("Build the first peak") : W==5 ? TEXT("Escort pressure") : TEXT("Three-road crescendo"));
    Wave.Tactic=FText::FromString(TEXT("Staggered teams. Guards lead; support follows; counter the other road."));
    const int N=Bodies[L-15][W-4],Groups=W==6 ? 9 : 6,FireQuota=W-3;
    int FireLeft=FireQuota;
    for(int G=0;G<Groups;++G){const int Lane=(G+L)%3,Count=N/Groups+(G<N%Groups ? 1 : 0);
        const auto Team=Themes[L-15][G%2];const bool Fire=FireLeft>0 && Team!=ETeam::Fast && Team!=ETeam::Farm;
        const auto Kinds=Members(Team,Count,Fire ? 1 : 0);if(Fire)--FireLeft;
        FPigstyFormation F;F.Lane=Lane;F.Count=Count;F.Label=FText::FromString(TeamLabel(Team));F.StartTime=.5f+(G/3)*(W==4 ? 14 : W==5 ? 12 : 10)+(G%3)*4;
        F.ReferenceProgress=FMath::Max(0.f,RouteLength(Balance.Maps[Stage.MapIndex].Routes[Lane],Balance.CellSize)-1500);F.MarchSpeed=MAX_flt;
        for(int I=0;I<Kinds.Num();++I){FPigstySpawn E;E.Kind=Kinds[I];E.Lane=Lane;E.Squad=G;E.Delay=1.1f;E.AtTime=F.StartTime+I*1.1f;Wave.Spawns.Add(E);F.MarchSpeed=FMath::Min(F.MarchSpeed,Balance.Invader(E.Kind).Speed);}
        F.ArrivalTime=F.StartTime+F.ReferenceProgress/F.MarchSpeed;Wave.Formations.Add(F);
    }
    const int Elite=FMath::RoundToInt(N*.2f),Four=Fours[L-15][W-4];int Assigned=0;
    // Spread rank-four bodies among formations, then use remaining elite slots for rank three.
    for(int Row=0;Assigned<Four && Row<12;++Row)for(int G=0;G<Groups && Assigned<Four;++G){int I=G+(Row*Groups);if(Wave.Spawns.IsValidIndex(I) && Wave.Spawns[I].Tier==1 && PigstyRules::MaxInvaderTier(Wave.Spawns[I].Kind)>=4){Wave.Spawns[I].Tier=4;++Assigned;}}
    for(int I=0;Assigned<Elite && I<N;++I){const int Index=(I*7+L)%N;if(Wave.Spawns[Index].Tier==1){Wave.Spawns[Index].Tier=3;++Assigned;}}
    for(int I=0;Assigned<Elite && I<N;++I)if(Wave.Spawns[I].Tier==1){Wave.Spawns[I].Tier=3;++Assigned;}
    int Twos=FMath::RoundToInt(N*.45f);for(int I=0;I<N && Twos>0;++I)if(Wave.Spawns[I].Tier==1){Wave.Spawns[I].Tier=2;--Twos;}
    Wave.Farmhands=Wave.Runners=Wave.Heavies=Wave.Captains=Wave.Priests=Wave.Slingers=Wave.Saboteurs=0;
    int* Counts[]={&Wave.Farmhands,&Wave.Runners,&Wave.Heavies,&Wave.Captains,&Wave.Priests,&Wave.Slingers,&Wave.Saboteurs};for(const auto& E:Wave.Spawns)++*Counts[int(E.Kind)];
    Wave.SplitRaid=true;Wave.Spawns.StableSort([](const FPigstySpawn& A,const FPigstySpawn& B){return A.AtTime<B.AtTime;});return Wave;
}

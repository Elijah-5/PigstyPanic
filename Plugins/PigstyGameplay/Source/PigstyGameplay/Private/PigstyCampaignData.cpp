#include "PigstyTypes.h"

namespace {
enum class EPlan {Tutorial,Alternate,Double,RunnerFlank,Feint,Shield,ShieldTail,Recovery,Command,CommandTail,Healing,Convoy,ConvoyTail,GateProbe,Slingers,SplitRoles,Relay,Crossfire,ThreePeaks,Finale};
enum class ETeam {Farm,Fast,Shield,Command,Healing,Breach,Convoy,Full};
struct FPressureRecipe {const TCHAR* Title;const TCHAR* Tactic;EPlan Plan;int Main,Beats,MainCount,SideCount;float Gap;ETeam MainTeam,SideTeam,ThirdTeam;int Saboteurs=0;};
#include "PigstyCampaignRecipes.inl"
struct FGroup {int Lane,Count;ETeam Team;float Offset;bool Direct=false,Probe=false;int Saboteurs=0;};
const TCHAR* TeamLabel(ETeam T){switch(T){case ETeam::Fast:return TEXT("Runner flank");case ETeam::Shield:return TEXT("Shield escort");case ETeam::Command:return TEXT("Rally escort");case ETeam::Healing:return TEXT("Guard + priest");case ETeam::Breach:return TEXT("Wall breakers");case ETeam::Convoy:return TEXT("Rally + healing");case ETeam::Full:return TEXT("Full escort");default:return TEXT("Farm patrol");}}
TArray<EInvaderKind> Members(ETeam T,int Count,int Saboteurs=0){
    TArray<EInvaderKind> M;if(T==ETeam::Fast){M.Init(EInvaderKind::Runner,Count);return M;}
    if(T!=ETeam::Farm)M.Add(EInvaderKind::Heavy);
    if(T!=ETeam::Farm && Count>2)M.Add(EInvaderKind::Farmhand);
    if(T==ETeam::Command || T==ETeam::Convoy || T==ETeam::Full)M.Add(EInvaderKind::Captain);
    if(T==ETeam::Healing || T==ETeam::Convoy || T==ETeam::Full)M.Add(EInvaderKind::Priest);
    if(T==ETeam::Breach || T==ETeam::Full)M.Add(EInvaderKind::Slinger);
    while(M.Num()<Count)M.Add(EInvaderKind::Farmhand);
    for(int I=1;I<M.Num() && Saboteurs>0;++I)if(M[I]==EInvaderKind::Farmhand){M[I]=EInvaderKind::Saboteur;--Saboteurs;}return M;
}
float RouteLength(const FPigstyRouteLayout& R,float Cell){float Length=0;for(int I=1;I<R.Corners.Num();++I)Length+=FVector2D::Distance(FVector2D(R.Corners[I-1]),FVector2D(R.Corners[I]))*Cell;return Length;}
FPigstyWave MakePressureWave(const UPigstyBalance& Balance,const FPigstyLevel& Stage,int L,int W,const FPressureRecipe& R){
    FPigstyWave Wave;Wave.Title=FText::FromString(R.Title);Wave.Tactic=FText::FromString(R.Tactic);Wave.MainLane=R.Main;Wave.Recovery=R.Plan==EPlan::Recovery;Wave.SpawnInterval=.9f;
    Wave.Farmhands=Wave.Runners=Wave.Heavies=Wave.Captains=Wave.Priests=Wave.Slingers=Wave.Saboteurs=0;
    const int Routes=Stage.MapIndex==2 && W+1>=Stage.ThirdRouteWave ? 3 : 2;
    const int Other=R.Plan==EPlan::GateProbe ? 1-R.Main : (R.Main+1)%Routes,Third=(R.Main+2)%Routes;
    TArray<FGroup> Groups;
    auto Add=[&](int Lane,ETeam Team,int Count,float Offset,bool Direct=false,bool Probe=false){if(Count>0)Groups.Add({Lane,Count,Team,Offset,Direct,Probe});};
    if(R.Plan==EPlan::Tutorial){for(int B=0;B<R.Beats;++B)Add(R.Main,ETeam::Farm,R.MainCount,B*R.Gap,true);}
    else if(R.Plan==EPlan::Alternate){Add(R.Main,ETeam::Farm,R.MainCount,0,true);Add(Other,ETeam::Farm,R.SideCount,R.Gap,true);}
    else if(Wave.Recovery)Add(R.Main,ETeam::Farm,R.MainCount,0,true);
    else if(R.Plan==EPlan::Feint){
        Add(R.Main,ETeam::Fast,2,0,true,true);
        for(int B=0;B<R.Beats-1;++B){Add(R.Main,R.MainTeam,R.MainCount,B*R.Gap);Add(Other,ETeam::Farm,R.SideCount,B*R.Gap);}
        Add(R.Main,ETeam::Fast,R.SideCount,(R.Beats-1)*R.Gap);Add(Other,ETeam::Fast,R.SideCount,(R.Beats-1)*R.Gap+2);
    }else if(R.Plan==EPlan::Relay){
        for(int B=0;B<R.Beats;++B){const int Main=(R.Main+B)%Routes;Add(Main,R.MainTeam,R.MainCount,B*R.Gap);Add((Main+1)%Routes,R.SideTeam,R.SideCount,B*R.Gap+2);}
    }else if(R.Plan==EPlan::Finale){
        for(int B=0;B<3;++B)for(int Lane=0;Lane<Routes;++Lane)Add(Lane,B==0 ? ETeam::Breach : B==1 ? ETeam::Full : ETeam::Fast,Lane==R.Main ? R.MainCount : Lane==Other ? R.SideCount : FMath::Max(3,R.SideCount-1),B*R.Gap);
        Add(Other,ETeam::Healing,3,2*R.Gap+3);
    }else{
        for(int B=0;B<R.Beats;++B){
            const ETeam Main=R.Plan==EPlan::ConvoyTail && Routes==3 ? B==0 ? ETeam::Breach : B==1 ? ETeam::Fast : ETeam::Convoy : R.MainTeam;
            Add(R.Main,Main,R.MainCount,B*R.Gap);
            Add(Other,R.SideTeam,R.SideCount,B*R.Gap+(R.SideTeam==ETeam::Fast ? 3 : 0));
            if(Routes==3 && (R.Plan==EPlan::SplitRoles || R.Plan==EPlan::Crossfire || R.Plan==EPlan::ThreePeaks))Add(Third,R.ThirdTeam,FMath::Max(3,R.SideCount-2),B*R.Gap+(R.Plan==EPlan::Crossfire ? 3 : B%2 ? 2 : 0));
        }
        if(R.Plan==EPlan::GateProbe)Add(2,ETeam::Farm,2,0,true,true);
        if(R.Plan==EPlan::ShieldTail || R.Plan==EPlan::CommandTail || R.Plan==EPlan::ConvoyTail){Add(Other,ETeam::Fast,FMath::Max(2,R.SideCount-1),(R.Beats-1)*R.Gap+5);if(Routes==3)Add(Third,ETeam::Breach,FMath::Max(3,R.SideCount-1),(R.Beats-1)*R.Gap+1);}
    }
    // Replace a regular escort rather than adding bodies or changing wave timing.
    int FireQuota=R.Saboteurs;
    for(auto& G:Groups)if(FireQuota>0 && !Wave.Recovery && !G.Probe && G.Team!=ETeam::Farm && G.Team!=ETeam::Fast && G.Count>=3){G.Saboteurs=1;--FireQuota;}
    ensureMsgf(FireQuota==0,TEXT("Saboteur quota exceeds guarded formation capacity"));
    TArray<float> Reference,Speeds;float BaseArrival=.5f,LongestTravel=0;
    auto Metrics=[&](const FGroup& G,float& Progress,float& Speed){
        Progress=FMath::Max(200.f,RouteLength(Balance.Maps[Stage.MapIndex].Routes[G.Lane],Balance.CellSize)-2000);
        const auto Team=Members(G.Team,G.Count,G.Saboteurs);Speed=MAX_flt;bool Captain=false;for(auto K:Team){Speed=FMath::Min(Speed,Balance.Invader(K).Speed);Captain|=K==EInvaderKind::Captain;}
        if(Captain)Speed*=Balance.CaptainSpeedMultiplier;
    };
    for(const auto& G:Groups){float P,S;Metrics(G,P,S);LongestTravel=FMath::Max(LongestTravel,P/S);if(!G.Direct)BaseArrival=FMath::Max(BaseArrival,.5f+P/S-G.Offset);}
    // The long orchard cannot create a free economy-only opening while its escort travels.
    if(Stage.MapIndex==1 && !Wave.Recovery && LongestTravel>42){Add(1,ETeam::Fast,2,0,true,true);Add(1,ETeam::Farm,3,18,true,true);if(LongestTravel>65)Add(1,ETeam::Fast,2,34,true,true);}
    TArray<int> Eligible;
    for(const auto& G:Groups){
        float Progress,Speed;Metrics(G,Progress,Speed);const auto Team=Members(G.Team,G.Count,G.Saboteurs);const float Travel=Progress/Speed;
        const float Start=G.Direct ? .5f+G.Offset : BaseArrival+G.Offset-Travel;
        FPigstyFormation F;F.Label=FText::FromString(G.Saboteurs>0 ? FString(TeamLabel(G.Team))+TEXT(" + fire") : FString(G.Probe ? G.Lane==2 ? TEXT("New gate probe") : TEXT("Short-road probe") : TeamLabel(G.Team)));F.Lane=G.Lane;F.Count=Team.Num();F.StartTime=Start;F.ArrivalTime=Start+Travel;F.ReferenceProgress=Progress;F.MarchSpeed=Speed;
        const int Squad=Wave.Formations.Add(F);const float Gap=G.Team==ETeam::Fast ? .55f : G.Team==ETeam::Farm ? .9f : 1.35f;
        const int Burst=L<6 ? 6 : L<10 && W<(PressureRecipes[L].Num()+1)/2 ? 8 : MAX_int32;const float Pause=L<6 ? 2.f : 1.5f;
        for(int I=0;I<Team.Num();++I){FPigstySpawn E;E.Kind=Team[I];E.Lane=G.Lane;E.Squad=Squad;E.AtTime=Start+I*Gap+(I>=Burst ? Pause : 0);E.Delay=Gap+(I==Burst ? Pause : 0);if(!G.Probe && !Wave.Recovery)Eligible.Add(Wave.Spawns.Num());Wave.Spawns.Add(E);int* Counts[]={&Wave.Farmhands,&Wave.Runners,&Wave.Heavies,&Wave.Captains,&Wave.Priests,&Wave.Slingers,&Wave.Saboteurs};++*Counts[int(E.Kind)];}
    }
    float P2=0,P3=0;const int N=PressureRecipes[L].Num();
    if(!Wave.Recovery){if(L==3 || L==4)P2=W>=N-2 ? .25f : 0;
        else if(L==5 || L==6){P2=W>=2 ? .35f*(W-1)/(N-2) : 0;P3=W>=N-2 ? .1f : 0;}
        else if(L==7 || L==8){P2=W>=1 ? .4f : 0;P3=W>=3 ? .15f : 0;}
        else if(L>=9){P2=.45f;P3=W>=2 ? .2f : 0;}}
    const int Quota3=FMath::RoundToInt(Eligible.Num()*P3);for(int I=0;I<Quota3;++I)Wave.Spawns[Eligible[FMath::Min(Eligible.Num()-1,FMath::FloorToInt((I+.5f)*Eligible.Num()/Quota3))]].Tier=3;
    TArray<int> RankTwo;for(int I:Eligible)if(Wave.Spawns[I].Tier==1)RankTwo.Add(I);const int Quota2=FMath::Min(RankTwo.Num(),FMath::RoundToInt(Eligible.Num()*P2));for(int I=0;I<Quota2;++I)Wave.Spawns[RankTwo[FMath::Min(RankTwo.Num()-1,FMath::FloorToInt((I+.5f)*RankTwo.Num()/Quota2))]].Tier=2;
    if(L==7 && W==3)for(auto& S:Wave.Spawns)if(S.Kind==EInvaderKind::Saboteur)S.Tier=1;
    Wave.SplitRaid=Groups.ContainsByPredicate([&](const FGroup& G){return G.Lane!=R.Main;});
    Wave.Spawns.StableSort([](const FPigstySpawn& A,const FPigstySpawn& B){return A.AtTime<B.AtTime;});return Wave;
}
#include "PigstyExtendedWaves.inl"
}

void UPigstyBalance::BuildCampaign()
{
    Maps.Empty();Levels.Empty();
    auto Map=[&](const TCHAR* Name,FLinearColor Color,TArray<TArray<FIntPoint>> Paths){FPigstyMapLayout M;M.Name=FText::FromString(Name);M.GroundColor=Color;for(const auto& P:Paths){FPigstyRouteLayout R;R.Corners=P;M.Routes.Add(R);}Maps.Add(M);};
    Map(TEXT("Meadow farm"),{.30f,.46f,.19f},{{{2,18},{2,15},{5,15},{5,11},{8,11},{8,6},{10,6},{10,3},{11,3}},{{21,18},{21,15},{18,15},{18,11},{15,11},{15,6},{13,6},{13,3}}});
    Map(TEXT("Orchard loop"),{.37f,.44f,.17f},{{{2,18},{2,12},{8,12},{8,16},{12,16},{12,8},{9,8},{9,4},{11,4},{11,3}},{{21,18},{21,10},{18,10},{18,5},{13,5},{13,3}}});
    Map(TEXT("Three-way fields"),{.42f,.44f,.19f},{{{2,18},{2,14},{6,14},{6,9},{9,9},{9,4},{11,4},{11,3}},{{21,18},{21,14},{18,14},{18,9},{15,9},{15,4},{13,4},{13,3}},{{12,18},{12,14},{10,14},{10,11},{13,11},{13,8},{12,8},{12,3}}});
    const TCHAR* Titles[]={TEXT("First footsteps"),TEXT("Quick feet"),TEXT("Iron vanguard"),TEXT("Split raid"),TEXT("Rally round"),TEXT("Priest on patrol"),TEXT("Stones over hay"),TEXT("Shield convoy"),TEXT("Two-front trouble"),TEXT("Last harvest"),TEXT("Iron siege"),TEXT("Fields of fire"),TEXT("Two challengers"),TEXT("The holy convoy"),TEXT("Pigsty panic"),TEXT("Terrace breakthrough"),TEXT("Holy fire"),TEXT("Furnace siege"),TEXT("Rally at dusk"),TEXT("The final harvest")};
    const TCHAR* Tactics[]={TEXT("Cover two roads; wave three begins overlapping attacks."),TEXT("Runners reach the other road while the main group fights."),TEXT("Guard escorts grow into repeated two-road attacks."),TEXT("A strong opening, a short wave-three breather, then larger peaks."),TEXT("Regroup in wave three; captains lead the later assault."),TEXT("Priests arrive with guards; repeated escorts demand sustained fire."),TEXT("Gate three probes in wave three while the original fronts continue."),TEXT("Regroup in wave three, then face complete shield convoys."),TEXT("Different teams rotate among three gates without a large recovery wave."),TEXT("One breather in wave four, then breaker / escort / runner finales."),TEXT("Break shared cover before the iron siege strikes."),TEXT("Douse the furnace or wash oil before ignition."),TEXT("Two full boss encounters with a preparation break."),TEXT("Guard and priest together: pierce cover, suppress healing."),TEXT("Four bosses in relay; at most two at once."),TEXT("Break the charge while banners accelerate the flank."),TEXT("Cleanse holy light while dousing twin oil marks."),TEXT("Shatter the dome and intercept the fire volley."),TEXT("Clear banners and suppress the priest escort."),TEXT("Two coordinated boss pairs. Interrupt, cleanse, then counterattack.")};
    for(int L=0;L<PressureRecipes.Num();++L){FPigstyLevel Stage;Stage.Title=FText::FromString(Titles[L]);Stage.Tactic=FText::FromString(Tactics[L]);Stage.MapIndex=L<3 ? 0 : L<6 ? 1 : 2;Stage.ThirdRouteWave=L<6 ? 0 : L==6 ? 3 : 2;Stage.StartingCorn=L>=15 ? 480 : 200+20*L+(L<3 ? 60 : 0);if(L>=15)Stage.ThirdRouteWave=3;Stage.UnlockMessage=FText::FromString(UnlockSummary(L+1));
        for(int W=0;W<PressureRecipes[L].Num();++W){
            auto Wave=L>=15 && W>=4 && W<=6 ? MakeExtendedPressureWave(*this,Stage,L,W) : MakePressureWave(*this,Stage,L,W,PressureRecipes[L][W]);
            int Mechanicals=0;for(auto& E:Wave.Spawns){if(L<3 && PigstyRules::HasEliteMechanic(E.Kind))E.Tier=FMath::Min(E.Tier,2);if(L<15 && E.Tier>=3 && PigstyRules::HasEliteMechanic(E.Kind) && ++Mechanicals>4)E.Tier=2;}
            if((L==3 && W==3) || (L==4 && W==3) || (L==5 && W==2)){
                const auto Kind=L==3 ? EInvaderKind::Farmhand : L==4 ? EInvaderKind::Heavy : EInvaderKind::Priest;for(auto& E:Wave.Spawns)if(E.Kind==Kind){E.Tier=3;break;}}
            if(L>=8 && L<15 && W>=4){int Ranked=0;for(auto& E:Wave.Spawns)if(PigstyRules::HasEliteMechanic(E.Kind) && E.Tier>=2 && Ranked++<2)E.Tier=4;}
            TArray<EInvaderKind> Bosses;
            if(L>=6 && W==PressureRecipes[L].Num()-1){
                if(L>=15){const EInvaderKind Pairs[4][2]={{EInvaderKind::Heavy,EInvaderKind::Farmhand},{EInvaderKind::Priest,EInvaderKind::Saboteur},{EInvaderKind::Heavy,EInvaderKind::Saboteur},{EInvaderKind::Farmhand,EInvaderKind::Priest}};if(L==19)Bosses={EInvaderKind::Heavy,EInvaderKind::Priest,EInvaderKind::Farmhand,EInvaderKind::Saboteur};else Bosses={Pairs[L-15][0],Pairs[L-15][1]};}
                else if(L==6)Bosses={EInvaderKind::Farmhand};else if(L==7 || L==10)Bosses={EInvaderKind::Heavy};else if(L==8)Bosses={EInvaderKind::Priest};else if(L==9 || L==11)Bosses={EInvaderKind::Saboteur};else if(L==12)Bosses={EInvaderKind::Heavy};else if(L==13)Bosses={EInvaderKind::Heavy,EInvaderKind::Priest};else Bosses={EInvaderKind::Farmhand,EInvaderKind::Saboteur,EInvaderKind::Heavy,EInvaderKind::Priest};
            }
            if(L==12 && W==PressureRecipes[L].Num()-2)Bosses={EInvaderKind::Farmhand};
            if(!Bosses.IsEmpty()){
                Wave.Spawns.Empty();Wave.Formations.Empty();Wave.Recovery=false;Wave.Title=FText::FromString(Bosses.Num()>1 ? TEXT("BOSS ENCOUNTER") : TEXT("BOSS SIEGE"));Wave.Tactic=FText::FromString(TEXT("Use the counter mechanic. Elite escorts accompany each boss. Abyss portals are announced at their source; summoned and revived units share a live cap and drop no corn."));
                for(int I=0;I<Bosses.Num();++I){FPigstySpawn E;E.Kind=Bosses[I];E.Tier=5;E.Lane=I%2;E.AtTime=.5f+(I%2)*2;E.Delay=2;E.AfterBossDefeats=I>=2 ? 1 : 0;E.Squad=Wave.Formations.Num();Wave.Spawns.Add(E);FPigstyFormation F;F.Label=FText::FromString(TEXT("BOSS: ")+Invader(E.Kind).Name.ToString());F.Lane=E.Lane;F.Count=1;F.StartTime=E.AtTime;F.ArrivalTime=E.AtTime;Wave.Formations.Add(F);
                    TArray<EInvaderKind> Escort=Bosses[I]==EInvaderKind::Priest ? TArray<EInvaderKind>{EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Saboteur} : Bosses[I]==EInvaderKind::Saboteur ? TArray<EInvaderKind>{EInvaderKind::Heavy,EInvaderKind::Priest,EInvaderKind::Farmhand} : Bosses[I]==EInvaderKind::Heavy ? TArray<EInvaderKind>{EInvaderKind::Farmhand,EInvaderKind::Priest,EInvaderKind::Saboteur} : TArray<EInvaderKind>{EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Runner};
                    for(int J=0;J<Escort.Num();++J){FPigstySpawn A;A.Kind=Escort[J];A.Tier=FMath::Min(4,PigstyRules::MaxInvaderTier(A.Kind));A.Lane=E.Lane;A.AtTime=E.AtTime+1.2f*(J+1);A.Delay=1.2f;A.AfterBossDefeats=E.AfterBossDefeats;A.Squad=E.Squad;A.BossEscort=true;A.EscortBossKind=E.Kind;Wave.Spawns.Add(A);}
                    Wave.Formations.Last().Count=1+Escort.Num();}
            }
            Wave.Farmhands=Wave.Runners=Wave.Heavies=Wave.Captains=Wave.Priests=Wave.Slingers=Wave.Saboteurs=0;
            Wave.Spawns.StableSort([](const FPigstySpawn& A,const FPigstySpawn& B){return A.AtTime<B.AtTime;});
            int* Counts[]={&Wave.Farmhands,&Wave.Runners,&Wave.Heavies,&Wave.Captains,&Wave.Priests,&Wave.Slingers,&Wave.Saboteurs};for(const auto& E:Wave.Spawns)++*Counts[int(E.Kind)];Stage.Waves.Add(Wave);
        }Levels.Add(Stage);
    }if(!CandidateVersion.IsEmpty()){BuildLateCampaign();ApplyStrategyLayouts();ApplyOpeningRelief();}Waves=Levels[0].Waves;
}

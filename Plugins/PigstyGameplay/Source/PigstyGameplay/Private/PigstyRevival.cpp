#include "PigstyWorld.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "PigstyPlayer.h"

// Birth spacing is a preference, not a reason to hold an entire wave or a
// resurrection cast forever. All candidates remain on the same narrow road.
void APigstyGameMode::PlaceArrival(APigstyInvader* Unit,float Progress,int32 PreferredColumn,int32 Rows)
{
    const auto* R=Routes[Unit->Lane].Get();float Best=MAX_flt,ChosenProgress=Progress;int ChosenColumn=PreferredColumn%R->ColumnCount();FVector Chosen;
    bool Found=false;
    for(int Row=0;Row<FMath::Max(1,Rows) && !Found;++Row)for(int I=0;I<R->ColumnCount();++I){
        const int C=(PreferredColumn+I)%R->ColumnCount();const float P=FMath::Clamp(Progress-Row*65,0.f,R->Length()-80);const FVector Trial=R->ColumnPosition(P,C);float Crowding=0;
        for(APigstyInvader* E:Invaders)if(E && E!=Unit && E->IsAlive() && !E->YieldsCrowdSpace()){
            const float Space=FMath::Max(28.f,(Unit->CollisionRadius()+E->CollisionRadius())*.55f);
            Crowding+=FMath::Max(0.f,1.f-float(FVector::DistSquared2D(E->GetActorLocation(),Trial))/FMath::Square(Space));
        }
        if(Crowding<=0){Chosen=Trial;ChosenProgress=P;ChosenColumn=C;Found=true;break;}
        const float Score=Crowding+Row*.03f+I*.0001f;
        if(Score<Best){Best=Score;Chosen=Trial;ChosenProgress=P;ChosenColumn=C;}
    }
    Unit->Column=ChosenColumn;Unit->Progress=ChosenProgress;Unit->SetActorLocation(Chosen);
}
void APigstyGameMode::RecordFallen(APigstyInvader* U)
{
    if(!U || U->IsBoss() || U->bRevived || ResurrectedSouls.Contains(U->SoulID))return;
    FPigstyFallen F;F.Kind=U->Kind;F.Tier=U->Tier;F.Lane=U->Lane;F.Progress=U->Progress;F.Soul=U->SoulID;F.Expires=BattleTime+30;F.HolyUsed=U->bHolyTriggered;Fallen.Add(F);
    if(Fallen.Num()>32)Fallen.RemoveAt(0);
}
void APigstyGameMode::ReleaseRevival(APigstyInvader* P)
{
    if(!P)return;
    for(auto& F:Fallen)if(F.Soul==P->ReviveSoul || P->ReviveSouls.Contains(F.Soul))F.Reserved=false;
    P->ReviveWindup=0;P->ReviveSoul=INDEX_NONE;P->ReviveSouls.Empty();
}
int32 APigstyGameMode::SummonCapacity() const {return 10;}
int32 APigstyGameMode::SummonOccupancy(const APigstyInvader* Exclude) const
{
    int N=EscortQueue.Num();for(APigstyInvader* E:Invaders)if(E && E->IsAlive()){N+=E->bBossSummon; if(E!=Exclude)N+=E->ReviveSouls.Num();}return N;
}
bool APigstyGameMode::BeginRevival(APigstyInvader* P)
{
    if(!P || !P->IsAlive() || !P->IsBoss() || P->Kind!=EInvaderKind::Priest || P->HolyDurability<=0 || P->ReviveCharge<P->RevivalThreshold() || P->WeakRemaining>0 || P->EscortCallWindup>0)return false;
    const int Slots=FMath::Min(3,SummonCapacity()-SummonOccupancy());if(Slots<=0)return false;
    TArray<int> Candidates;
    for(int I=0;I<Fallen.Num();++I){const auto& F=Fallen[I];if(F.Reserved || F.Expires<BattleTime || ResurrectedSouls.Contains(F.Soul) || !Routes.IsValidIndex(F.Lane))continue;
        if(FVector::DistSquared2D(Routes[F.Lane]->Position(F.Progress),P->GetActorLocation())<=FMath::Square(800.f))Candidates.Add(I);
    }
    Candidates.Sort([&](int A,int B){return Fallen[A].Tier!=Fallen[B].Tier ? Fallen[A].Tier>Fallen[B].Tier : Fallen[A].Expires>Fallen[B].Expires;});
    if(Candidates.IsEmpty())return false;
    for(int I=0;I<FMath::Min(Slots,Candidates.Num());++I){auto& F=Fallen[Candidates[I]];F.Reserved=true;P->ReviveSouls.Add(F.Soul);FX(TEXT("ReviveBeacon"),Routes[F.Lane]->Position(F.Progress)+FVector(0,0,20),FLinearColor(.18f,.95f,.65f,.5f),1.5f);}
    if(auto* R=PigstyTelemetry::Get(P))R->Event(TEXT("priest_revive_begin"),0,P->ReviveSouls.Num(),P);P->ReviveSoul=P->ReviveSouls[0];P->ReviveWindup=PigstyRules::PriestReviveCast;++P->FireAttackSerial;P->ReviveCharge=0;return true;
}
bool APigstyGameMode::CompleteRevival(APigstyInvader* P)
{
    if(!P || !P->IsAlive() || P->HolyDurability<=0 || P->WeakRemaining>0){ReleaseRevival(P);return false;}
    if(P->ReviveSouls.IsEmpty() && P->ReviveSoul!=INDEX_NONE)P->ReviveSouls.Add(P->ReviveSoul);
    const auto Souls=P->ReviveSouls;TArray<int> Waiting;int Raised=0;
    for(int Soul:Souls){
        if(SummonOccupancy(P)>=SummonCapacity()){Waiting.Add(Soul);continue;}
        const auto* Found=Fallen.FindByPredicate([&](const FPigstyFallen& F){return F.Soul==Soul;});
        if(!Found || Found->Expires<BattleTime || ResurrectedSouls.Contains(Soul))continue;
        const FPigstyFallen F=*Found;float Progress=F.Progress;
        for(APigstyDefense* D:Defenses)if(D && D->IsBarricade() && D->Health->IsAlive() && D->Lane==F.Lane && D->RouteDistance<Progress)Progress=FMath::Max(0.f,D->RouteDistance-180);
        if(Invaders.Num()>=96){Waiting.Add(Soul);continue;}
        auto* E=SpawnInvader(F.Kind,F.Lane,F.Tier);if(!E){Waiting.Add(Soul);continue;}
        PlaceArrival(E,Progress,E->Column,5);const FVector Place=E->GetActorLocation();
        E->SoulID=F.Soul;E->bRevived=E->bBossSummon=E->bBossEscort=true;E->EscortBoss=P;E->EscortBossKind=P->Kind;E->RuntimeSpec.CornDrop=0;E->bHolyTriggered=F.HolyUsed;E->HolyDurability=0;E->HealingCharge=0;
        E->Health->Current=E->Health->Maximum*PigstyRules::RevivedHealthFraction;E->RevivalGrace=PigstyRules::RevivedGraceDuration;
        E->SpawnSource=TEXT("REVIVED BY PRIEST");E->SpawnSourceUntil=BattleTime+4;
        if(E->Kind==EInvaderKind::Heavy){E->Shield=0;E->ShieldCooldown=12;}
        P->GrantEscortWard(E);
        ResurrectedSouls.Add(Soul);Fallen.RemoveAll([&](const FPigstyFallen& V){return V.Soul==Soul;});++Raised;
        if(auto* R=PigstyTelemetry::Get(P)){auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("priest"),P->GetUniqueID());O->SetNumberField(TEXT("target"),E->GetUniqueID());O->SetNumberField(TEXT("kind"),int(E->Kind));O->SetNumberField(TEXT("tier"),E->Tier);R->Detail(TEXT("priest_revived"),0,O);}HealingFX(E,E->Health->Current,false,P,1.6f);FX(TEXT("ReviveBeacon"),Place+FVector(0,0,8),FLinearColor(.2f,.95f,.7f,.55f),1.3f,E);
    }
    P->LastRevivedCount=Raised;P->ReviveSouls=Waiting;
    if(Waiting.IsEmpty())ReleaseRevival(P);else {P->ReviveSoul=Waiting[0];P->ReviveWindup=.25f;}
    return Raised>0;
}
void APigstyGameMode::BindBossEscort(APigstyInvader* E,EInvaderKind Kind)
{
    if(!E)return;E->bBossEscort=true;E->EscortBossKind=Kind;
    for(APigstyInvader* B:Invaders)if(B && B->IsAlive() && B->IsBoss() && B->Kind==Kind && B->Lane==E->Lane){E->EscortBoss=B;E->SpawnSource=B->Spec().Name.ToString()+TEXT(" ESCORT");E->SpawnSourceUntil=BattleTime+4;return;}
}
APigstyInvader* APigstyGameMode::SpawnReinforcement(APigstyInvader* Boss,EInvaderKind Kind,int Tier,int LaneOverride,float ProgressOverride)
{
    if(!Boss || !Boss->IsAlive() || !IsPlayable())return nullptr;
    int N=0;for(APigstyInvader* E:Invaders)if(E && E->IsAlive() && E->bBossSummon)++N;if(N>=SummonCapacity() || Invaders.Num()>=96)return nullptr;
    const int Lane=Routes.IsValidIndex(LaneOverride) ? LaneOverride : Boss->Lane;const auto* R=Routes[Lane].Get();float P=ProgressOverride>=0 ? ProgressOverride : FMath::Max(0.f,R->NearestProgress(Boss->GetActorLocation())-550);
    for(APigstyDefense* D:Defenses)if(D && D->IsBarricade() && D->Health->IsAlive() && D->Lane==Lane && D->RouteDistance<P)P=FMath::Max(0.f,D->RouteDistance-220);
    auto* E=SpawnInvader(Kind,Lane,Tier);if(E){PlaceArrival(E,P,ReinforcementSerial%3);E->bBossSummon=E->bBossEscort=true;E->EscortBoss=Boss;E->EscortBossKind=Boss->Kind;E->SpawnSource=Boss->Spec().Name.ToString()+TEXT(" PORTAL");E->SpawnSourceUntil=BattleTime+4;E->PortalGrace=2;E->RuntimeSpec.CornDrop=0;++ReinforcementSerial;FX(TEXT("PortalArrival"),E->GetActorLocation()+FVector(0,0,8),FLinearColor(.6f,.28f,1,.5f),1.3f,E);}
    return E;
}
void APigstyGameMode::QueueBossEscorts(APigstyInvader* B)
{
    if(!B || !B->IsAlive() || !B->IsBoss() || SummonOccupancy()>=SummonCapacity())return;
    if(EscortQueue.ContainsByPredicate([&](const FEscortTicket& T){return T.Boss.Get()==B;}))return;
    TArray<EInvaderKind> Kinds;
    if(B->Kind==EInvaderKind::Farmhand)Kinds={EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Runner,EInvaderKind::Runner};
    else if(B->Kind==EInvaderKind::Heavy)Kinds={EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Saboteur};
    else if(B->Kind==EInvaderKind::Priest)Kinds={EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Saboteur};
    else Kinds={EInvaderKind::Heavy,EInvaderKind::Priest,EInvaderKind::Slinger};
    const int Count=FMath::Min(Kinds.Num(),SummonCapacity()-SummonOccupancy());float P=FMath::Max(0.f,B->Progress-550);
    for(APigstyDefense* D:Defenses)if(D && D->IsBarricade() && D->Health->IsAlive() && D->Lane==B->Lane && D->RouteDistance<P)P=FMath::Max(0.f,D->RouteDistance-220);
    auto* Portal=GetWorld()->SpawnActor<APigstyAbyssPortal>();Portal->Configure(this,B,B->Lane,P,Count);AbyssPortals.Add(Portal);
    B->EscortCallWindup=2.5f;B->EscortCallClock=28;++B->FireAttackSerial;
    for(int I=0;I<Count;++I){FEscortTicket T;T.Boss=B;T.Portal=Portal;T.Kind=Kinds[I];T.Tier=PigstyRules::MaxInvaderTier(T.Kind)>=4 ? 4 : 3;T.Lane=B->Lane;T.Due=BattleTime+2.5f+I*.85f;EscortQueue.Add(T);}
    FX(TEXT("PortalCast"),B->GetActorLocation()+FVector(0,0,12),FLinearColor(.65f,.3f,1,.5f),1.8f,B);PlaySound(TEXT("wave"),.3f);
    if(auto* PC=GetWorld()->GetFirstPlayerController())if(auto* PController=Cast<APigstyController>(PC))PController->Notify(B->Spec().Name.ToString()+TEXT(" BOSS opens an ABYSS PORTAL"));
}
void APigstyGameMode::CancelPortalCall(APigstyInvader* B)
{
    if(!B)return;B->EscortCallWindup=0;
    EscortQueue.RemoveAll([&](const FEscortTicket& T){return T.Boss.Get()==B;});
    for(APigstyAbyssPortal* P:AbyssPortals)if(IsValid(P) && P->Caster.Get()==B){P->Remaining=0;if(P->CloseAge<0)P->CloseAge=0;}
}
FString APigstyGameMode::EscortGateHint(int32 Lane) const
{
    for(APigstyAbyssPortal* P:AbyssPortals)if(IsValid(P) && P->Lane==Lane && P->Remaining>0)return P->SourceName+FString::Printf(TEXT(" PORTAL: %d"),P->Remaining);return TEXT("");
}
void APigstyGameMode::UpdateBossReinforcements(float Delta)
{
    if(GetWorld()->IsPaused() || Delta<=0 || State()->Phase!=EPigstyPhase::WaveActive)return;
    for(APigstyInvader* E:Invaders)if(E && E->IsAlive()){
        if(E->bBossEscort && !E->EscortBoss.IsValid())BindBossEscort(E,E->EscortBossKind);
        // Boss-specific state machines own all reinforcement schedules.

    }
    for(int I=EscortQueue.Num()-1;I>=0;--I){auto& T=EscortQueue[I];auto* B=T.Boss.Get();auto* P=T.Portal.Get();
        if(!B || !B->IsAlive() || !P || P->IsActorBeingDestroyed()){EscortQueue.RemoveAt(I);continue;}
        if(BattleTime<T.Due)continue;
        if(SpawnReinforcement(B,T.Kind,T.Tier,T.Lane,P->Progress)){--P->Remaining;EscortQueue.RemoveAt(I);}else T.Due=BattleTime+.2f;
    }
    AbyssPortals.RemoveAll([](const APigstyAbyssPortal* P){return !IsValid(P) || P->IsActorBeingDestroyed();});
}

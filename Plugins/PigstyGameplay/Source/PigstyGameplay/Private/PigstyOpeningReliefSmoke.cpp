#include "PigstyWorld.h"
#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

bool APigstyGameMode::RunOpeningReliefChecks()
{
    if(SmokeScenario!=TEXT("opening-relief-basic"))return false;
    if(SmokeAge<.5f)return true;
    // Rebuild the exact installed baseline without the final opening transform.
    auto* Before=DuplicateObject<UPigstyBalance>(Balance,this);
    Before->CandidateVersion.Empty();Before->BuildCampaign();
    Before->CandidateVersion=Balance->CandidateVersion;Before->BuildLateCampaign();Before->ApplyStrategyLayouts();
    bool FireFree=true,Counts=true,Ranks=true,Support=true,Later=true,Budgets=true,Metadata=true,Early=true;
    TArray<TSharedPtr<FJsonValue>> Rows;
    for(int L=0;L<Balance->Levels.Num();++L){
        const auto& Level=Balance->Levels[L];const auto& Old=Before->Levels[L];
        Budgets&=Level.StartingCorn==Old.StartingCorn && Level.StyHealth==Old.StyHealth;
        for(int W=0;W<Level.Waves.Num();++W){
            const auto& A=Old.Waves[W];const auto& B=Level.Waves[W];
            int Supports=0,Elites=0,RankTwo=0;float Previous=-1;
            for(const auto& E:B.Spawns){
                if(W<4)FireFree&=E.Kind!=EInvaderKind::Saboteur;
                Supports+=E.Kind==EInvaderKind::Priest || E.Kind==EInvaderKind::Captain;
                Elites+=E.Tier>=3;RankTwo+=E.Tier==2;
                Metadata&=E.AtTime>=Previous && E.AtTime>=0 && B.Formations.IsValidIndex(E.Squad) && E.Delay>0;
                Previous=E.AtTime;
                if(L>=9 && W==4 && E.Kind==EInvaderKind::Saboteur)Ranks&=E.Tier==1;
            }
            for(int F=0;F<B.Formations.Num();++F){int N=0;for(const auto& E:B.Spawns)N+=E.Squad==F;Metadata&=N==B.Formations[F].Count && N>0;}
            Metadata&=B.Total()==B.Spawns.Num();
            if(L>=9){
                if(W==0){Counts&=B.Total()==FMath::Min(10,A.Total());Ranks&=Elites==0 && RankTwo<=2;}
                if(W==1){Counts&=B.Total()==FMath::Min(11,A.Total());Ranks&=Elites==0 && RankTwo<=3;Support&=Supports<=1;}
                if(W==2){Counts&=B.Total()<=14;Ranks&=Elites<=1;}
                if(W==4){Counts&=B.Total()<=28 && B.Saboteurs<=1;Ranks&=Elites<=2;}
                Budgets&=B.ClearRewardBonus==(W==0 ? 20 : W==1 || W==3 ? 30 : 0);
                if(W>=5){Later&=A.Spawns.Num()==B.Spawns.Num();for(int I=0;I<FMath::Min(A.Spawns.Num(),B.Spawns.Num());++I){const auto& X=A.Spawns[I];const auto& Y=B.Spawns[I];Later&=X.Kind==Y.Kind && X.Tier==Y.Tier && X.Lane==Y.Lane && X.AtTime==Y.AtTime && X.AfterBossDefeats==Y.AfterBossDefeats && X.BossEscort==Y.BossEscort;}}
            }else{
                Early&=A.Spawns.Num()==B.Spawns.Num() && B.ClearRewardBonus==0;
                for(int I=0;I<FMath::Min(A.Spawns.Num(),B.Spawns.Num());++I){const auto& X=A.Spawns[I];const auto& Y=B.Spawns[I];Early&=Y.Kind==(W<4 && X.Kind==EInvaderKind::Saboteur ? EInvaderKind::Farmhand : X.Kind) && X.Tier==Y.Tier && X.AtTime==Y.AtTime && X.Lane==Y.Lane;}
            }
            auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("level"),L+1);O->SetNumberField(TEXT("wave"),W+1);
            auto Metrics=[&](const FPigstyWave& Wave){auto M=MakeShared<FJsonObject>();float HP=0,End=0;int Elite=0;
                for(const auto& E:Wave.Spawns){HP+=PigstyRules::Ranked(Balance->Invader(E.Kind),E.Tier).MaxHealth+(E.Kind==EInvaderKind::Heavy ? Balance->GuardShield*PigstyRules::ShieldFactor(E.Tier) : 0);End=FMath::Max(End,E.AtTime);Elite+=E.Tier>=3;}
                M->SetNumberField(TEXT("units"),Wave.Total());M->SetNumberField(TEXT("hp_plus_shared_shield"),HP);M->SetNumberField(TEXT("elite_count"),Elite);M->SetNumberField(TEXT("saboteurs"),Wave.Saboteurs);M->SetNumberField(TEXT("clear_corn"),Balance->WaveReward+Wave.ClearRewardBonus);M->SetNumberField(TEXT("last_spawn"),End);return M;};
            O->SetObjectField(TEXT("before"),Metrics(A));O->SetObjectField(TEXT("after"),Metrics(B));
            auto Detail=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyWave::StaticStruct(),&B,Detail,0,0);O->SetObjectField(TEXT("wave_data"),Detail);Rows.Add(MakeShared<FJsonValueObject>(O));
        }
    }
    SmokeAssert(FireFree,TEXT("all fifteen levels have no fire saboteur in their first four waves"));
    SmokeAssert(Counts && Ranks && Support,TEXT("late openings retain two-front pressure with bounded bodies, ranks and support combinations"));
    SmokeAssert(Later,TEXT("sixth wave onwards, boss payloads and boss escorts remain byte-for-field unchanged"));
    SmokeAssert(Early,TEXT("levels one through nine only substitute early fire throwers; budgets and timing are unchanged"));
    SmokeAssert(Metadata,TEXT("spawn order, lanes, squad indices and displayed formation counts agree"));
    SmokeAssert(Budgets,TEXT("starting budgets are unchanged; fixed early bridge bonuses total eighty corn"));
    // Pay through the real clear-wave path, without farms, kills, or optional objectives.
    State()->CurrentLevel=15;State()->Corn=0;SpawnIndex=SpawnSchedule.Num();Invaders.Empty();
    const int Expected[]={60,70,40,70};bool Payments=true;
    for(int W=1;W<=4;++W){State()->Wave=W;State()->SetPhase(EPigstyPhase::WaveActive);const int Start=State()->Corn;ResolveWave();Payments&=State()->Corn-Start==Expected[W-1] && State()->LastWaveReward==Expected[W-1];ResolveWave();Payments&=State()->Corn-Start==Expected[W-1];}
    SmokeAssert(Payments && State()->Corn==240,TEXT("normal clear settlement pays 60/70/40/70 once each, without any economic towers"));
    auto Report=MakeShared<FJsonObject>();Report->SetStringField(TEXT("version"),Balance->CandidateVersion);Report->SetArrayField(TEXT("waves"),Rows);FString JSON;
    auto Writer=TJsonWriterFactory<>::Create(&JSON);FJsonSerializer::Serialize(Report,Writer);
    FFileHelper::SaveStringToFile(JSON,*(FPaths::ProjectSavedDir()/TEXT("Validation/opening-relief-campaign.json")));
    FinishSmoke();return true;
}

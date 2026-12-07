#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Dom/JsonObject.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

bool APigstyGameMode::RunBoss20Checks()
{
    if(SmokeScenario!=TEXT("boss20-basic"))return false;if(SmokeAge<.5f)return true;
    bTestUnlocks=true;State()->CurrentLevel=15;State()->Corn=100000;State()->SetPhase(EPigstyPhase::WaveActive);
    auto Clear=[&](){for(APigstyInvader* E:TArray<TObjectPtr<APigstyInvader>>(Invaders))if(E)E->Destroy();Invaders.Empty();};
    auto Spawn=[&](EInvaderKind K,int T,FVector P){auto* E=SpawnInvader(K,0,T);E->SetActorTickEnabled(false);E->SetActorLocation(P);return E;};
    auto Build=[&](EDefenseKind K,int T,int B,FVector P){auto* D=GetWorld()->SpawnActor<APigstyDefense>(P,FRotator::ZeroRotator);D->Configure(this,K,{12,8});D->SetActorTickEnabled(false);Defenses.Add(D);State()->TrySpendCorn(D->Spec().Cost);FString Error;bool OK=true;if(T>=2)OK&=D->TryUpgrade(P,Error);if(T>=3)OK&=D->Specialize(B,P,Error);while(D->Level<T && OK)OK&=D->Evolve(P,Error);SmokeAssert(OK,TEXT("mechanism fixtures buy legal paid stages"));return D;};
    bool Shields=true;for(int N:{0,2,4,6}){Clear();auto* G=Spawn(EInvaderKind::Heavy,5,{0,0,0});for(int I=0;I<N;++I)Spawn(EInvaderKind::Farmhand,1,{float(70+I*25),0,0});G->OpenDome();Shields&=G->Shield==6000+1500*N;
        const float Old=G->Shield;Spawn(EInvaderKind::Runner,1,{0,100,0});UpdateProtection();Shields&=G->Shield==Old;G->DomeRemaining=.1f;G->SkillWindup=0;G->UpdateBoss20(.2f);Shields&=!G->DomeActive && G->Shield==0;}
    SmokeAssert(Shields,TEXT("dome scales 6000/9000/12000/15000; entry never refills; twelve-second lifetime expires"));
    Clear();auto* Guard=Spawn(EInvaderKind::Heavy,5,{0,0,0});TArray<FAreaHit> Hits;Hits.Add({Guard,100});
    for(int I=0;I<4;++I)Hits.Add({Spawn(EInvaderKind::Farmhand,1,{float(80+I*30),0,0}),100});Guard->OpenDome();
    ResolveAreaHits(Hits,{},1001,false);SmokeAssert(FMath::IsNearlyEqual(Guard->Shield,11800),TEXT("five simultaneous 100 hits spend 200 dome durability"));
    ResolveAreaHits(Hits,{},1002,true);SmokeAssert(FMath::IsNearlyEqual(Guard->Shield,11200),TEXT("heavy payload spends three times the aggregate dome cost"));
    Guard->Shield=200;const float Before=Hits[1].Target->Health->Current;ResolveAreaHits(Hits,{},1003,true);
    SmokeAssert(FMath::IsNearlyEqual(Before-Hits[1].Target->Health->Current,100.f*2/3,.02f) && !Guard->DomeActive && Guard->WeakRemaining==3,TEXT("broken heavy dome spills proportional original damage and interrupts without tripling life damage"));
    Guard->WeakRemaining=0;Guard->OpenDome();const float Pool=Guard->Shield;
    ResolveAreaHits({{Guard,100}}, {},2000,false);ResolveAreaHits({{Hits[1].Target,50}}, {},2000,false);
    SmokeAssert(FMath::IsNearlyEqual(Pool-Guard->Shield,112.5f),TEXT("one nuclear impact retains its maximum across separate expansion bands"));
    const float Cool=Guard->SkillClock;UGameplayStatics::SetGamePaused(this,true);Guard->Tick(2);SmokeAssert(Guard->SkillClock==Cool,TEXT("pause freezes boss skill and dome clocks"));UGameplayStatics::SetGamePaused(this,false);
    Clear();auto* Priest=Spawn(EInvaderKind::Priest,5,{0,0,0});auto* Other=Spawn(EInvaderKind::Priest,5,{0,50,0});
    auto* Gun=Build(EDefenseKind::CornLauncher,3,2,{100,0,0});Gun->Health->Initialize(600);
    auto* Hive=Build(EDefenseKind::Beehive,4,1,{200,0,0});auto* Queen=Build(EDefenseKind::Beehive,3,2,{300,0,0});
    Gun->ApplyHolyControl(Priest,true);Gun->ApplyHolyControl(Other,false);
    SmokeAssert(Gun->HolyControls.Num()==2 && Gun->HolyControls[0].Remaining==60 && Gun->HolyControls[1].Remaining==90,TEXT("holy paralysis and suppression have sixty/ninety-second sourced durations"));
    Priest->Health->ApplyDamage(1000000);SmokeAssert(!Gun->HasHolyControl(true) && Gun->HasHolyControl(),TEXT("caster death removes only that caster's control immediately"));
    const int Charges=Hive->NectarCharges;const float HP=Gun->Health->Current;TryNectarHealing(Gun);
    SmokeAssert(!Gun->HasHolyControl() && Gun->HolyImmunity==6 && Gun->Health->Current==HP && Hive->NectarCharges==Charges-1,TEXT("full-health emergency nectar consumes a charge, dispels and grants immunity"));
    Hive->ApplyHolyControl(Other,true);Queen->ApplyHolyControl(Other,true);SmokeAssert(!Hive->HasHolyControl() && Queen->HasHolyControl(true),TEXT("healing swarm is immune while queen remains controllable"));
    Gun->HolyImmunity=0;Gun->ApplyHolyControl(Other,true);SmokeAssert(ResolveHiveBottle(Hive,Gun,.36f,100) && !Gun->HasHolyControl(),TEXT("normal healing bottle can cleanse a full-health tower"));
    Gun->Health->Current=60;Hive->NectarCharges=1;Gun->NectarLockUntil=0;TryNectarHealing(Gun,200);
    SmokeAssert(FMath::IsNearlyEqual(Gun->Health->Current,26,.1f),TEXT("flat plus percent nectar rescues lethal damage with the full negative-health debt"));
    Hive->NectarCharges=1;Gun->NectarLockUntil=0;Gun->Health->Current=60;
    SmokeAssert(!TryNectarHealing(Gun,1000) && Hive->NectarCharges==1,TEXT("unrescuable overkill does not waste a nectar charge"));
    bool Healing=true;for(int T:{3,4,5}){Hive->Level=T;Hive->Branch=1;const float Flat=T==3 ? 60 : T==4 ? 100 : 160;const float Fraction=T==3 ? .24f : T==4 ? .36f : .45f;Healing&=FMath::IsNearlyEqual(Hive->HealAmountFor(Gun),Flat+600*Fraction);}
    SmokeAssert(Healing,TEXT("all three healing-swarm tiers use the specified flat plus maximum-health formula"));
    auto* Ally=Spawn(EInvaderKind::Farmhand,4,{0,100,0});Other->GrantEscortWard(Ally);Other->GrantEscortWard(Ally);const int Ward=Ally->WardHits;Ally->MechanicHit(EPigstyDamage::Sting);
    SmokeAssert(Ward==60 && Ally->WardHits==57 && Ally->MechanicResistance()==.3f,TEXT("escort ward is one sixty-hit layer; poison strips three without repeated granting"));
    Queen->UpdateHolyControl(60.01f);SmokeAssert(!Queen->HasHolyControl(),TEXT("long holy control naturally expires in game time"));
    auto* Wall=Build(EDefenseKind::HayBarricade,4,1,{1000,0,0});auto* Charger=Spawn(EInvaderKind::Heavy,5,{1000,200,0});
    Charger->ContactTarget=Wall;Charger->bWallContact=true;Charger->ChargeWall=Wall;Charger->OpenDome();Charger->SkillStage=2;Charger->FinishBoss20();
    const float WallHP=Wall->Health->Current;Charger->UpdateBoss20(.01f);
    SmokeAssert(!Charger->Charging && FMath::IsNearlyEqual(WallHP-Wall->Health->Current,400+Wall->Health->Maximum*.2f,.1f),TEXT("uninterrupted contact charge applies fixed plus maximum-wall-life damage"));
    auto* Session=Cast<UPigstyGameInstance>(GetGameInstance());auto OriginalSave=ProgressSave;const auto OriginalSession=Session->SessionProgress;const int OriginalSlot=Session->ActiveSaveSlot;const FString OriginalScenario=SmokeScenario;
    auto* Legacy=Cast<UPigstyCampaignSave>(UGameplayStatics::CreateSaveGameObject(UPigstyCampaignSave::StaticClass()));Legacy->Version=5;Legacy->HighestUnlocked=15;Legacy->Completed={15};Legacy->BestHealth.Init(0,15);Legacy->BestHealth[14]=321;
    Session->ActiveSaveSlot=0;Session->SessionProgress=Legacy;ProgressSave=nullptr;SmokeScenario=TEXT("save-slots");LoadProgress();
    SmokeAssert(ProgressSave->Version==6 && ProgressSave->HighestUnlocked==16 && ProgressSave->BestHealth.Num()==20 && ProgressSave->BestHealth[14]==321,TEXT("version-five progress migrates to twenty levels preserving completion and best health"));
    Session->SessionProgress=OriginalSession;Session->ActiveSaveSlot=OriginalSlot;ProgressSave=OriginalSave;SmokeScenario=OriginalScenario;
    Clear();auto* Fire=Spawn(EInvaderKind::Saboteur,5,{10000,0,0});Hive->SetActorLocation({10050,0,0});Fire->bBossEngaged=true;Fire->SkillClock=0;NextCriticalSkillAt=0;Fire->UpdateBoss20(.01f);
    SmokeAssert(Fire->SkillTargets.Contains(Hive),TEXT("holy immunity does not make healing hives immune to fire-volley targeting"));
    Fire->FireExtinguished=2;Fire->UpdateElite(1);
    SmokeAssert(FMath::IsNearlyEqual(Fire->FireExtinguished,1),TEXT("boss dousing expires in game time instead of permanently disabling fire attacks"));
    Clear();auto* Farmer=Spawn(EInvaderKind::Farmhand,5,{10000,0,0});auto* Flag=Spawn(EInvaderKind::Farmhand,4,{10000,0,0});Flag->IsBanner=true;Flag->BannerOwner=Farmer;
    TArray<APigstyInvader*> Followers;for(int I=0;I<7;++I)Followers.Add(Spawn(EInvaderKind::Farmhand,1,{10050.f+I*20,0,0}));Flag->UpdateElite(.01f);
    int Buffed=0;for(auto* E:Followers)Buffed+=E->RallyRemaining>0;
    Flag->Health->ApplyDamage(1000000);bool Ended=true;for(auto* E:Followers)Ended&=E->RallyRemaining==0;
    SmokeAssert(Buffed==6 && Ended,TEXT("banner rally affects at most six allies and ends immediately when its flag bearer dies"));
    bool MapsOK=Balance->Maps.Num()==20 && Balance->Levels.Num()==20,Timings=true,Early=true,Middle=true;TSet<FString> Shapes;TArray<TSharedPtr<FJsonValue>> MapRows,LevelRows;
    const int Expected[5][3]={{30,48,64},{30,48,64},{32,50,68},{32,50,68},{32,52,72}};
    const int Fours[5][3]={{1,2,3},{1,2,3},{1,3,4},{2,3,5},{2,4,6}};
    for(int M=0;M<Balance->Maps.Num();++M){const auto& Map=Balance->Maps[M];FString Shape;
        for(const auto& R:Map.Routes){Shape+=FString::FromInt(R.WidthCells);auto* Route=GetWorld()->SpawnActor<APigstyRoute>();Route->Configure(0,200,R.Corners,R.WidthCells);
            for(auto C:R.Corners)Shape+=C.ToString();for(float P=0;P<Route->Length();P+=45)for(int C=0;C<Route->ColumnCount();++C)MapsOK&=Route->RoadCells.Contains(PigstyRules::WorldToCell(Route->ColumnPosition(P,C),200));Route->Destroy();}
        MapsOK&=!Shapes.Contains(Shape) && Map.StrategyZones.Num()==3;Shapes.Add(Shape);
        for(const auto& Z:Map.StrategyZones)MapsOK&=Z.Sites.Num()>=2;
        auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyMapLayout::StaticStruct(),&Map,O,0,0);MapRows.Add(MakeShared<FJsonValueObject>(O));}
    for(int L=0;L<Balance->Levels.Num();++L){const auto& Stage=Balance->Levels[L];for(int W=0;W<Stage.Waves.Num();++W){const auto& Wave=Stage.Waves[W];float Time=-1;int Count4=0;
            for(const auto& E:Wave.Spawns){Timings&=E.AtTime>=Time && E.Lane<Balance->Maps[Stage.MapIndex].Routes.Num();Time=E.AtTime;if(W<4)Early&=E.Kind!=EInvaderKind::Saboteur;Count4+=E.Tier==4;}
            if(L>=15){if(W<4)Early&=Stage.StartingCorn==480 && Wave.ClearRewardBonus==(W==0 ? 20 : W==1 || W==3 ? 30 : 0);if(W>=4 && W<=6)Middle&=Wave.Total()==Expected[L-15][W-4] && Count4==Fours[L-15][W-4];}}
        auto O=MakeShared<FJsonObject>();FJsonObjectConverter::UStructToJsonObject(FPigstyLevel::StaticStruct(),&Stage,O,0,0);LevelRows.Add(MakeShared<FJsonValueObject>(O));}
    SmokeAssert(MapsOK,TEXT("twenty distinct whole-cell layouts have three shared-fire zones and all travel columns remain on roads"));SmokeAssert(Early && Timings && Middle,TEXT("twenty-level campaign preserves fire-free openings and exact new middle-wave body/rank budgets"));
    auto Report=MakeShared<FJsonObject>();Report->SetArrayField(TEXT("maps"),MapRows);Report->SetArrayField(TEXT("levels"),LevelRows);FString JSON;auto Writer=TJsonWriterFactory<>::Create(&JSON);FJsonSerializer::Serialize(Report,Writer);FFileHelper::SaveStringToFile(JSON,*(FPaths::ProjectSavedDir()/TEXT("Validation/boss20-campaign.json")));
    FinishSmoke();return true;
}

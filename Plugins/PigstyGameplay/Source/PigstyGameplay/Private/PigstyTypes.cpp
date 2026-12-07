#include "PigstyTypes.h"

FDefenseStats FDefenseSpec::Stats(int32 Level,int32 Branch) const
{
    if(Level==1 && bTierOneOverride)return TierOne;
    if(Level>=5 && AscensionPrice(Branch)>0)return Branch==1 ? TierFiveA : TierFive;
    if(Level>=4 && EvolutionPrice(Branch)>0)return Branch==1 ? TierFourA : TierFour;
    if(Level>=3)return Branch==2 ? BranchB : BranchA;
    if(Level==2)return TierTwo;
    FDefenseStats S;S.Damage=Damage;S.Interval=FireInterval;S.Range=Range;S.Health=MaxHealth;S.Radius=SplashRadius;
    S.Production=Kind==EDefenseKind::CornPatch ? Production : 0;S.ProductionInterval=ProductionInterval;S.Slow=SlowMultiplier;
    if(Kind==EDefenseKind::Beehive){S.StingDPS=5.5f;S.HealCut=.2f;}
    if(Kind==EDefenseKind::Scarecrow){S.TauntDuration=3;S.BlockChance=.6f;S.ProtectionRange=Range;S.GuardInterval=2.f;S.Targets=4;}
    return S;
}
UPigstyBalance::UPigstyBalance()
{
    const TCHAR* Names[]={TEXT("Corn Patch"),TEXT("Corn Launcher"),TEXT("Hay Barricade"),TEXT("Pumpkin Mortar"),TEXT("Mud Sprinkler"),TEXT("Beehive"),TEXT("Tin Scarecrow")};
    const TCHAR* A[]={TEXT("Healing harvest"),TEXT("Armor piercer"),TEXT("Fortified hay"),TEXT("Heavy shell"),TEXT("Deep mud"),TEXT("Bee swarm"),TEXT("Bulwark lids")};
    const TCHAR* B[]={TEXT("Gathering station"),TEXT("Rapid fire"),TEXT("Bristle fence"),TEXT("Scatter shell"),TEXT("Wide irrigation"),TEXT("Queen sting"),TEXT("Mirror lids")};
    const int Costs[]={40,60,30,125,85,110,90},Upgrades[]={45,45,35,80,65,70,70},Special[]={90,110,65,120,100,110,100};
    const int Unlock[]={1,1,1,2,4,6,7},SpecialUnlock[]={4,3,3,5,7,8,8};
    const FLinearColor Colors[]={FLinearColor(.43f,.66f,.13f),FLinearColor(1,.69f,.08f),FLinearColor(.84f,.58f,.19f),FLinearColor(1,.28f,.07f),FLinearColor(.18f,.64f,.63f),FLinearColor(1,.73f,.15f),FLinearColor(.36f,.7f,.77f)};
    for(int I=0;I<PigstyDefenseCount;++I)
    {
        FDefenseSpec D;D.Kind=static_cast<EDefenseKind>(I);D.Name=FText::FromString(Names[I]);D.Cost=Costs[I];D.UpgradeCost=Upgrades[I];D.SpecialtyCost=Special[I];D.UnlockLevel=Unlock[I];D.SpecialtyUnlockLevel=SpecialUnlock[I];
        D.BranchAName=FText::FromString(A[I]);D.BranchBName=FText::FromString(B[I]);D.Color=Colors[I];D.SlowMultiplier=.65f;D.UpgradedSlowMultiplier=.55f;
        D.MaxHealth=I==6 ? 420 : I==2 ? 300 : 220;D.UpgradedHealth=I==6 ? 620 : I==2 ? 660 : 280;
        D.Range=I==1 ? 700 : I==3 ? 1000 : I==4 ? 520 : I==5 || I==6 ? 600 : 0;
        D.Damage=I==1 ? 30 : I==3 ? 55.f : 0;D.FireInterval=I==3 ? 4.8f : I==5 ? 1.5f : I==6 ? 5 : 1;
        D.SplashRadius=260;D.UpgradedSplashRadius=280;D.TierTwo=D.Stats(1,0);
        D.TierTwo.Health=D.UpgradedHealth;
        if(I==0)D.TierTwo.Production=9;
        if(I==1){D.TierTwo.Damage=32;D.TierTwo.Interval=.65f;}
        if(I==3){D.TierTwo.Damage=66;D.TierTwo.Interval=4.3f;D.TierTwo.Radius=280;D.TierTwo.MidDamage=.6f;D.TierTwo.EdgeDamage=.35f;}
        if(I==4)D.TierTwo.Slow=.55f;
        if(I==5){D.TierTwo.StingDPS=8;D.TierTwo.HealCut=.4f;D.TierTwo.Targets=2;}
        if(I==6){D.TierTwo.Range=D.TierTwo.ProtectionRange=700;D.TierTwo.Targets=6;D.TierTwo.TauntDuration=4;D.TierTwo.BlockChance=.8f;D.TierTwo.ReflectChance=0;D.TierTwo.GuardInterval=1.2f;}
        D.UpgradedFireInterval=D.TierTwo.Interval;D.BranchA=D.BranchB=D.TierTwo;
        if(I==0){D.BranchA.Production=D.BranchB.Production=13;D.BranchA.HealFraction=.10f;D.BranchA.Range=650;D.BranchA.Interval=6;D.BranchB.CollectionRange=D.BranchB.Range=850;}
        if(I==1){D.BranchA.Damage=52;D.BranchA.Interval=.65f;D.BranchA.IgnoreArmor=true;D.BranchB.Damage=17;D.BranchB.Interval=.18f;}
        if(I==2){D.BranchA.Health=1440;D.BranchB.Health=960;D.BranchB.Thorns=.25f;D.BranchA.SelfRepair=D.BranchB.SelfRepair=3;}
        if(I==3){D.BranchA.Damage=110;D.BranchA.Interval=5.6f;D.BranchA.Radius=190;D.BranchA.MidDamage=.6f;D.BranchA.EdgeDamage=.35f;D.BranchB.Damage=50;D.BranchB.Interval=5.f;D.BranchB.Radius=420;D.BranchB.MidDamage=.75f;D.BranchB.EdgeDamage=.5f;}
        if(I==4){D.BranchA.Slow=.25f;D.BranchB.Slow=.65f;D.BranchB.Range=800;D.BranchB.VortexInterval=9;D.BranchB.VortexDuration=3;}
        if(I==5){D.BranchA.StingDPS=6;D.BranchA.Targets=4;D.BranchA.Range=650;D.BranchA.HealCut=.45f;D.BranchA.Vulnerability=.15f;D.BranchB.StingDPS=10.5f;D.BranchB.Targets=1;D.BranchB.HealCut=.65f;D.BranchB.Vulnerability=.3f;D.BranchB.Range=650;D.BranchB.Interval=3.f;}
        if(I==6){D.BranchA.Health=1100;D.BranchA.Range=D.BranchA.ProtectionRange=850;D.BranchA.BlockChance=D.BranchB.BlockChance=1.f;D.BranchA.Targets=8;D.BranchB.Health=800;D.BranchB.ReflectChance=.18f;D.BranchA.GuardInterval=D.BranchB.GuardInterval=.8f;}
        D.TierFour=D.BranchB;D.TierFourA=D.BranchA;if(I==5){D.EvolutionACost=160;D.TierFourA.HealFraction=.36f;D.TierFourA.Health=420;D.EvolutionCost=240;D.TierFour.Targets=2;D.TierFour.StingDPS=22*PigstyRules::RoyalPoisonScale;D.TierFour.Range=800;D.TierFour.Interval=2.2f;D.TierFour.HealCut=.75f;D.TierFour.Health=420;}
        if(I==6){D.EvolutionACost=160;D.EvolutionCost=200;D.TierFourA.Health=1400;D.TierFourA.Range=D.TierFourA.ProtectionRange=1000;D.TierFourA.BlockChance=1.f;D.TierFourA.Targets=10;D.TierFourA.TauntDuration=5;D.TierFour.Health=1000;D.TierFour.Range=D.TierFour.ProtectionRange=800;D.TierFour.BlockChance=1.f;D.TierFour.ReflectChance=.3f;D.TierFour.Targets=8;D.TierFourA.GuardInterval=D.TierFour.GuardInterval=0;}
        if(I==3){D.EvolutionACost=280;D.TierFourA=D.BranchA;D.TierFourA.Damage=165;D.TierFourA.Interval=5.5f;D.TierFourA.Health=420;D.TierFourA.NuclearChance=.25f;D.TierFourA.NuclearDamage=600;D.TierFourA.NuclearRadius=700;D.TierFourA.NuclearDelay=2.5f;}
        if(I==5){D.AscensionCost=600;D.TierFive=D.TierFour;D.TierFive.Range=1600;D.TierFive.Interval=1.8f;D.TierFive.Vulnerability=.4f;D.TierFive.Health=560;}
        if(I==2){D.EvolutionACost=D.EvolutionCost=160;D.AscensionACost=D.AscensionCost=320;D.EvolutionUnlockLevel=7;D.AscensionUnlockLevel=11;
            D.TierFourA=D.BranchA;D.TierFour=D.BranchB;D.TierFourA.Health=2880;D.TierFour.Health=1920;D.TierFourA.SelfRepair=D.TierFour.SelfRepair=4;D.TierFourA.FatigueMaxStacks=D.TierFour.FatigueMaxStacks=1;
            D.TierFourA.RepelDistance=100;D.TierFourA.RepelInterval=8;D.TierFour.Thorns=.35f;D.TierFour.BriarVulnerability=.1f;D.TierFour.BriarDuration=3;
            D.TierFiveA=D.TierFourA;D.TierFive=D.TierFour;D.TierFiveA.Health=5040;D.TierFive.Health=3360;D.TierFiveA.SelfRepair=D.TierFive.SelfRepair=6;D.TierFiveA.FatigueMaxStacks=D.TierFive.FatigueMaxStacks=3;
            D.TierFiveA.RepelDistance=160;D.TierFiveA.RepelInterval=6;D.TierFive.Thorns=.45f;D.TierFive.BriarVulnerability=.2f;D.TierFive.BriarDuration=4;}
        if(I==1){
            D.EvolutionACost=240;D.EvolutionCost=220;D.AscensionACost=620;D.AscensionCost=520;D.EvolutionUnlockLevel=7;D.AscensionUnlockLevel=11;
            D.TierFourA=D.BranchA;D.TierFourA.Health=420;D.TierFourA.Range=900;D.TierFourA.BeamDPS={60,120,210};D.TierFourA.Interval=.2f;
            D.TierFiveA=D.TierFourA;D.TierFiveA.Health=600;D.TierFiveA.Range=1100;D.TierFiveA.BeamDPS={70,140,250,400};
            D.TierFour=D.BranchB;D.TierFour.Health=380;D.TierFour.Range=850;D.TierFour.Damage=24;D.TierFour.BurstCount=2;D.TierFour.Interval=.28f;
            D.TierFive=D.TierFour;D.TierFive.Health=560;D.TierFive.Range=1000;D.TierFive.Damage=30;D.TierFive.BurstCount=3;D.TierFive.Interval=.32f;
        }
        if(I==3){
            D.EvolutionCost=280;D.EvolutionBUnlockLevel=8;D.AscensionACost=650;D.AscensionCost=600;D.AscensionUnlockLevel=12;
            D.TierFour=D.BranchB;D.TierFour.Health=420;D.TierFour.Damage=70;D.TierFour.Interval=4.6f;D.TierFour.Radius=450;D.TierFour.ClusterCount=4;D.TierFour.ClusterDamage=30;
            D.TierFive=D.TierFour;D.TierFive.Health=600;D.TierFive.Range=1200;D.TierFive.Damage=90;D.TierFive.Interval=4.2f;D.TierFive.Radius=480;D.TierFive.ClusterCount=6;D.TierFive.ClusterDamage=45;
            D.TierFiveA=D.TierFourA;D.TierFiveA.Health=600;D.TierFiveA.Range=1300;D.TierFiveA.Damage=220;D.TierFiveA.Interval=5;D.TierFiveA.Radius=220;
            D.TierFiveA.NuclearChance=.45f;D.TierFiveA.NuclearDamage=900;D.TierFiveA.NuclearRadius=800;D.TierFiveA.NuclearDelay=2.3f;
            D.TierFiveA.SuperChance=.05f;D.TierFiveA.SuperDamage=2200;D.TierFiveA.SuperRadius=1000;D.TierFiveA.SuperDelay=3;
        }
        Defenses.Add(D);
    }
    const TCHAR* EnemyNames[]={TEXT("Farmhand"),TEXT("Runner"),TEXT("Iron Guard"),TEXT("Captain"),TEXT("Priest"),TEXT("Slinger"),TEXT("Fire Saboteur")};
    const float HP[]={150,110,520,320,240,210,230},Speeds[]={108,190,72,95,96,85,125},Hits[]={10,18,24,9,5,22,8},Intervals[]={1.2f,.65f,1.45f,1.2f,1.4f,2.8f,1.6f};
    const int Drops[]={4,5,9,8,8,7,8};
    const FLinearColor EColors[]={FLinearColor(.21f,.45f,.75f),FLinearColor(.22f,.68f,.44f),FLinearColor(.69f,.26f,.18f),FLinearColor(.7f,.58f,.96f),FLinearColor(.32f,.86f,.67f),FLinearColor(.8f,.4f,.12f),FLinearColor(1,.32f,.08f)};
    for(int I=0;I<PigstyInvaderCount;++I){FInvaderSpec E;E.Kind=static_cast<EInvaderKind>(I);E.Name=FText::FromString(EnemyNames[I]);E.MaxHealth=HP[I];E.Speed=Speeds[I];E.AttackDamage=Hits[I];E.AttackInterval=Intervals[I];E.CornDrop=Drops[I];E.Color=EColors[I];E.BodyRadius=I==2 ? 65 : 54;E.Armor=I==2 ? 6 : 0;E.SplashMultiplier=I==2 ? .75f : 1;E.AttackRange=I==5 ? 450 : 155;if(E.Kind==EInvaderKind::Saboteur){E.FireRange=550;E.FireWindup=2;E.FireDamage=26;E.BurnDPS=7.5f;}Invaders.Add(E);}
    BuildCampaign();
}
TArray<FPigstyUnlock> UPigstyBalance::UnlocksAfterLevel(int32 Level) const
{
    TArray<FPigstyUnlock> Result;if(Level<1 || Level>=PigstyCampaignLevels)return Result;
    for(const auto& D:Defenses){if(D.UnlockLevel==Level+1)Result.Add({D.Kind,false});if(D.SpecialtyUnlockLevel==Level+1)Result.Add({D.Kind,true,3});if(D.Kind==EDefenseKind::HayBarricade || D.Kind==EDefenseKind::CornLauncher){if(D.StageUnlock(4,1)==Level+1)Result.Add({D.Kind,false,4});if(D.StageUnlock(5,1)==Level+1)Result.Add({D.Kind,false,5});}if(D.Kind==EDefenseKind::PumpkinMortar){if(D.StageUnlock(4,2)==Level+1)Result.Add({D.Kind,false,4,2});if(D.StageUnlock(5,1)==Level+1)Result.Add({D.Kind,false,5});}}
    if(!CandidateVersion.IsEmpty()){const auto& Hive=Defense(EDefenseKind::Beehive);if(Hive.StageUnlock(5,1)==Level+1)Result.Add({EDefenseKind::Beehive,false,5,1});}
    return Result;
}
FString UPigstyBalance::UnlockSummary(int32 Level) const
{
    if(Level>=PigstyCampaignLevels)return TEXT("Campaign complete!");FString Result;
    for(const auto& U:UnlocksAfterLevel(Level)){if(!Result.IsEmpty())Result+=TEXT("\n");Result+=(U.Tier>=4 ? FString::Printf(TEXT("LV.%d evolution: "),U.Tier) : U.bSpecialty ? FString(TEXT("LV.3 specialties: ")) : FString(TEXT("New defense: ")))+Defense(U.Kind).Name.ToString();}
    return Result.IsEmpty() ? TEXT("Next level unlocked. No new equipment this time.") : Result;
}
const FDefenseSpec& UPigstyBalance::Defense(EDefenseKind K) const {const auto* P=Defenses.FindByPredicate([K](const FDefenseSpec& D){return D.Kind==K;});check(P);return *P;}
const FInvaderSpec& UPigstyBalance::Invader(EInvaderKind K) const {const auto* P=Invaders.FindByPredicate([K](const FInvaderSpec& E){return E.Kind==K;});check(P);return *P;}
bool UPigstyBalance::Validate(FString& Error) const
{
    if(Defenses.Num()!=PigstyDefenseCount || Invaders.Num()!=PigstyInvaderCount || Levels.Num()!=PigstyCampaignLevels || CellSize<=0 || BuildRange<=0 || StartingCorn<0 || WaveReward<0){Error=TEXT("Campaign requires seven defenses, seven invaders and fifteen levels.");return false;}
    TSet<uint8> DK,EK;
    for(const auto& D:Defenses){DK.Add(uint8(D.Kind));if(D.Cost<0 || D.UpgradeCost<0 || D.SpecialtyCost<0 || D.UnlockLevel<1 || D.UnlockLevel>PigstyCampaignLevels){Error=TEXT("Invalid defense economy.");return false;}for(int Tier=1;Tier<=D.MaximumTier();++Tier)for(int Branch=1;Branch<=2;++Branch){const auto S=D.Stats(Tier,Branch);if(!FMath::IsFinite(S.Production) || S.Production<0 || !FMath::IsFinite(S.ProductionInterval) || S.ProductionInterval<=0 || S.Health<=0 || S.Interval<=0 || S.Range<0 || S.Damage<0 || S.Slow<=0 || S.Slow>1 || S.HealCut<0 || S.HealCut>1){Error=TEXT("Invalid defense tier.");return false;}}}
    for(const auto& E:Invaders){EK.Add(uint8(E.Kind));if(E.MaxHealth<=0 || E.Speed<=0 || E.AttackInterval<=0 || E.CornDrop<0){Error=TEXT("Invalid invader.");return false;}if(E.Kind==EInvaderKind::Saboteur && (E.FireRange<=0 || E.FireWindup<=0 || E.FireInterval<E.FireWindup || E.FireDamage<0 || E.BurnDPS<0 || E.BurnDuration<=0)){Error=TEXT("Invalid saboteur attack.");return false;}}
    if(DK.Num()!=PigstyDefenseCount || EK.Num()!=PigstyInvaderCount){Error=TEXT("Duplicate roster kinds.");return false;}
    for(const auto& L:Levels){if(!Maps.IsValidIndex(L.MapIndex) || L.Waves.Num()<5 || L.Waves.Num()>8 || L.StartingCorn<0){Error=TEXT("Invalid level.");return false;}for(const auto& W:L.Waves){if(W.Total()!=W.Spawns.Num() || W.Total()<1 || W.ClearRewardBonus<0){Error=TEXT("Invalid formation count or reward.");return false;}for(const auto& S:W.Spawns)if(S.Lane<0 || S.Lane>=Maps[L.MapIndex].Routes.Num() || S.Delay<=0 || S.Tier<1 || S.Tier>PigstyRules::MaxInvaderTier(S.Kind) || int(S.Kind)>=PigstyInvaderCount){Error=TEXT("Invalid formation entry.");return false;}}}
    return true;
}
float PigstyRules::RoyalImpactDamage(float PoisonDPS,int32 Hit)
{
    constexpr float OriginalImpacts[]={30,20,15,8};
    // Poison and burst are independently reduced from the same previous version.
    return PoisonDPS/RoyalPoisonScale*RoyalImpactScale*OriginalImpacts[FMath::Clamp(Hit,0,3)]*(Hit>0 ? .5f : 1.f);
}
FString PigstyRules::RoyalImpactText(float PoisonDPS)
{
    return FString::Printf(TEXT("%g / %g / %g / %g"),RoyalImpactDamage(PoisonDPS,0),RoyalImpactDamage(PoisonDPS,1),RoyalImpactDamage(PoisonDPS,2),RoyalImpactDamage(PoisonDPS,3));
}
FIntPoint PigstyRules::WorldToCell(const FVector& P,float Size){return FIntPoint(FMath::FloorToInt(P.X/Size+12),FMath::FloorToInt(P.Y/Size+10));}
FVector PigstyRules::CellToWorld(FIntPoint C,float Size){return FVector((C.X-11.5f)*Size,(C.Y-9.5f)*Size,0);}
bool PigstyRules::InBounds(FIntPoint C){return C.X>=0 && C.X<24 && C.Y>=0 && C.Y<20;}
bool PigstyRules::IsAffordable(double B,int C){return FMath::IsFinite(B) && C>=0 && B+1.e-8>=C;}
FString PigstyRules::CornText(double V){FNumberFormattingOptions O;O.MinimumFractionalDigits=0;O.MaximumFractionalDigits=2;return FText::AsNumber(V,&O).ToString();}
bool PigstyRules::HasEliteMechanic(EInvaderKind K){return K==EInvaderKind::Farmhand || K==EInvaderKind::Heavy || K==EInvaderKind::Priest || K==EInvaderKind::Saboteur;}
int32 PigstyRules::MaxInvaderTier(EInvaderKind K){return HasEliteMechanic(K) ? 5 : 3;}
float PigstyRules::ResistanceMultiplier(float R){return R<0 ? 1-R*.5f : R<.75f ? 1-R : 1/(4*R+1);}
FInvaderSpec PigstyRules::Ranked(const FInvaderSpec& B,int T)
{
    FInvaderSpec S=B;T=FMath::Clamp(T,1,MaxInvaderTier(B.Kind));
    S.MaxHealth*=T==4 ? 6.f : T==3 ? 2.f : T==2 ? 1.3f : 1;
    const float Damage=T==5 ? 3.f : T==4 ? 1.7f : T==3 ? 1.3f : T==2 ? 1.15f : 1;
    S.AttackDamage*=Damage;S.FireDamage*=Damage;S.BurnDPS*=Damage;
    if(B.Kind==EInvaderKind::Saboteur)S.FireRange=T==5 ? 650 : T>=3 ? 600 : 550;
    if(T==5){S.MaxHealth=B.Kind==EInvaderKind::Heavy ? 48000 : B.Kind==EInvaderKind::Priest ? PriestBossHealth : B.Kind==EInvaderKind::Saboteur ? 17600 : 16000;S.Speed*=.65f;S.AttackDamage*=1.4f;S.FireDamage*=1.4f;S.AttackInterval*=1.4f*.8f;S.FireInterval*=.8f;S.CornDrop=40;}
    else S.CornDrop=FMath::RoundToInt(B.CornDrop*(T==4 ? 1.75f : T==3 ? 1.5f : T==2 ? 1.25f : 1));
    return S;
}
float PigstyRules::ShieldFactor(int T){return T==5 ? 6.25f : T==4 ? 3.5f : T==3 ? 1.5f : T==2 ? 1.2f : 1;}
float PigstyRules::HealFactor(int T){return T>=4 ? 1.5f : T==3 ? 1.3f : T==2 ? 1.15f : 1;}
FString PigstyRules::EliteDescription(EInvaderKind K,int T)
{
    if(T<3 || !HasEliteMechanic(K))return TEXT("");FString S;
    if(K==EInvaderKind::Priest)S=T==5 ? FString::Printf(TEXT("HEAL -> SEAL -> REVIVE: %.0f actual healing grants 5 x 120 seals. While sealed, each %.0f healing revives up to three fallen allies once at 75%% life, with 3 s recovery cover. Last seal broken: 8 s helpless, -10%% RES, then recharge from zero. Hits strip 1; venom hit/second strips 3. Holy rage grants 12 Divine Blessings. Each hit on an ally within 8m consumes one: instant 45%% max life (cap 900), can rescue a lethal hit; target lock 0.8s. Healing reduction applies."),PriestBossSealHealing,PriestBossRevivalHealing) : FString::Printf(TEXT("ONCE PER SOUL: %d actual healing grants %d x %d seals. Hits strip 1; venom hit/second strips 3. Seals grant up to 100%% RES and faster healing (%.1f s). No self/overheal/shield charging; revival cannot reset this skill."),T==4 ? 240 : 120,T==4 ? 3 : 1,T==4 ? 60 : 45,T==4 ? 1.6f : 1.8f);
    if(K==EInvaderKind::Heavy)S=TEXT("SIEGE ESCORT: boss advances at half march speed while engaged. One finite shared pool / 3 allies / 4 m / 12 s break. Charged shield bashes spend the pool. Boss triple strike drops all cover: 160 / 160 / 240. Break the shield during its 5 s warning to interrupt.");
    if(K==EInvaderKind::Farmhand)S=TEXT("MARKET CALL: brief movement speed, converted to attack speed on contact. Same calls and captain speed take the strongest; no Boss acceleration. Boss summons flags and rushers; killing flags ends their lane's rally.");
    if(K==EInvaderKind::Saboteur)S=TEXT("PRECISION ARSON: 5.5 / 6 / 6.5 m throws; +firepower, LV.4 two targets. Advance after each volley. Mud jet reaches 10.5 m: douse or wash oil. Douse: 6 s no throws, 10 s exposed. Boss lays oil, then ignites it; below half life, two ignition rounds.");
    if(T==5){
        if(K==EInvaderKind::Heavy)S=TEXT("DOME CHARGE: every 36s, summon escorts then warn for 4s. Shared 6000 + 1500 per ally (max 6), radius 5m, lasts 12s. Heavy-shell branch deals x3 dome damage. One explosion costs largest hit + 25% of others. Break before impact to interrupt; otherwise wall takes 400 + 20% max life. Tutorial dome is half strength.");
        if(K==EInvaderKind::Priest)S+=TEXT("\nEvery 18s alternates holy rage and holy light. Rage: +25% move / +35% damage, 7s. Holy light: one tower paralyzed 60s or up to three at -50% rate for 90s. Defeat caster or cleanse with Lv4+ healing swarm. Healing swarm Lv3+ is immune. Revived escorts can receive one 60-hit ward for 12s.");
        if(K==EInvaderKind::Farmhand)S=TEXT("BANNER ADVANCE: every 20s summons two elite flag bearers and two runners. Flags give lane allies +35% movement and +30% attack rate within 8m; kill flags to end the rally. Every 8s a forward sweep threatens nearby buildings.");
        if(K==EInvaderKind::Saboteur)S=TEXT("TWIN OIL VOLLEY: 6.5m reach; every 16s marks two buildings. 2.5s warning, 90 impact, oil ignites after 3s for 18 DPS / 6s. Below half life adds a third throw. Guardian interception prevents the oil; mud washes or douses it.");
        S+=TEXT("\nBOSS: faster advance, finite reinforcements, no corn from summoned or revived units.");
    }return S;
}
TArray<EInvaderKind> PigstyRules::MakeWaveSchedule(const FPigstyWave& W)
{
    TArray<EInvaderKind> R;if(!W.Spawns.IsEmpty()){for(const auto& S:W.Spawns)R.Add(S.Kind);return R;}
    int Counts[]={W.Farmhands,W.Runners,W.Heavies,W.Captains,W.Priests,W.Slingers,W.Saboteurs};
    while(R.Num()<W.Total())for(int I:{2,3,4,5,6,0,1})if(Counts[I]>0){R.Add(static_cast<EInvaderKind>(I));--Counts[I];}return R;
}

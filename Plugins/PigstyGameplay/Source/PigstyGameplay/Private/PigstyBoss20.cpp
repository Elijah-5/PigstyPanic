#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

float APigstyInvader::SkillScale() const {return Game->State()->CurrentLevel<15 ? .75f : 1.f;}

void APigstyGameMode::SpawnSkillEscorts(APigstyInvader* Boss,const TArray<EInvaderKind>& Kinds,const TArray<int>& Tiers,bool Split)
{
    if(!Boss || !Boss->IsAlive())return;
    for(int I=0;I<Kinds.Num() && SummonOccupancy()<SummonCapacity();++I){
        const int Lane=Split ? (Boss->Lane+I%2)%Routes.Num() : Boss->Lane;
        if(Split && I<2){bool Has=false;for(APigstyInvader* E:Invaders)Has|=E && E->IsAlive() && E->IsBanner && E->BannerOwner.Get()==Boss && E->Lane==Lane;if(Has)continue;}
        const float P=FMath::Max(0.f,Routes[Lane]->NearestProgress(Boss->GetActorLocation())-300);
        auto* Portal=GetWorld()->SpawnActor<APigstyAbyssPortal>();Portal->Configure(this,Boss,Lane,P,1);AbyssPortals.Add(Portal);
        if(auto* E=SpawnReinforcement(Boss,Kinds[I],Tiers[I],Lane,P)){
            if(Split && I<2){E->IsBanner=true;E->BannerOwner=Boss;
                if(FApp::CanEverRender()){PigstyVisual::Part(E,E->GetRootComponent(),TEXT("Cylinder"),{0,-48,155},{.045f,.045f,1.5f},FLinearColor(.35f,.2f,.06f));PigstyVisual::Part(E,E->GetRootComponent(),TEXT("Cube"),{30,-48,212},{.65f,.06f,.45f},FLinearColor(1,.5f,.12f));}}
            Boss->GrantEscortWard(E);
        }
        Portal->Remaining=0;
    }
}
void APigstyInvader::GrantEscortWard(APigstyInvader* E)
{
    if(!E || Kind!=EInvaderKind::Priest || !IsBoss() || E->IsBoss() || E->Kind==EInvaderKind::Priest || Game->WardedSouls.Contains(E->SoulID))return;
    int N=0;for(APigstyInvader* U:Game->Invaders)N+=U && U->IsAlive() && U->WardRemaining>0 && U->WardHits>0;
    if(N>=3)return;Game->WardedSouls.Add(E->SoulID);E->WardHits=60;E->WardRemaining=12;E->WardUsed=true;
    Game->SkillEvent(TEXT("escort_holy_ward"),this,E,60);Game->FX(TEXT("HolySeal"),E->GetActorLocation(),FLinearColor(1,.8f,.4f,.4f),1.5f,E);
}
void APigstyInvader::OpenDome()
{
    bBossEngaged=true;DomeActive=true;DomeBindingUntil=Game->BattleTime+12;Game->UpdateProtection();MaxShield=(6000+1500*ProtectedCount)*(Game->State()->CurrentLevel<15 ? .5f : 1.f);
    Shield=MaxShield;DomeActive=true;DomeRemaining=12;++DomeGeneration;SkillClock=36;
    SkillWindup=4;SkillStage=2;ShieldCooldown=0;Charging=false;
    if(FApp::CanEverRender() && !DomeVisual){DomeVisual=PigstyVisual::Part(this,RootComponent,TEXT("Sphere"),{0,0,35},{10,10,3.3f},FLinearColor(.3f,.7f,1));
        if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Pigsty/FX/M_BossDome.M_BossDome"))){DomeMaterial=UMaterialInstanceDynamic::Create(Mat,this);DomeVisual->SetMaterial(0,DomeMaterial);}}
    if(DomeVisual){DomeVisual->SetAbsolute(false,false,true);DomeVisual->SetWorldScale3D({10,10,6});DomeVisual->SetVisibility(true);}
    Game->SkillEvent(TEXT("dome_open"),this,nullptr,Shield);Game->SkillEvent(TEXT("charge_warning"),this,ChargeWall.Get(),4);
    if(auto* W=ChargeWall.Get())Game->FX(TEXT("FireMark"),W->GetActorLocation(),FLinearColor(.25f,.7f,1,.5f),2,W);
}
void APigstyInvader::FinishBoss20()
{
    SkillWindup=0;++FireAttackSerial;
    if(Kind==EInvaderKind::Heavy){
        if(SkillStage==1){Game->SpawnSkillEscorts(this,{EInvaderKind::Farmhand,EInvaderKind::Farmhand,EInvaderKind::Slinger,EInvaderKind::Slinger},{4,4,3,3});OpenDome();}
        else if(SkillStage==2 && DomeActive && Shield>0){Charging=true;SkillStage=3;Game->SkillEvent(TEXT("charge_started"),this,ChargeWall.Get());}
    }else if(Kind==EInvaderKind::Farmhand){
        Game->SpawnSkillEscorts(this,{EInvaderKind::Farmhand,EInvaderKind::Farmhand,EInvaderKind::Runner,EInvaderKind::Runner},{4,4,3,3},true);
    }else if(Kind==EInvaderKind::Priest){
        if(SkillStage==1){GrantHolyBlessings();int N=0;
            for(APigstyInvader* E:Game->Invaders)if(E && E!=this && E->IsAlive() && !E->IsBoss() && FVector::DistSquared2D(E->GetActorLocation(),GetActorLocation())<=640000 && N++<6){
                E->RoyalRageRemaining=7;E->RoyalRageDamage=1.35f;
                Game->FX(TEXT("Aura"),E->GetActorLocation(),FLinearColor(1,.3f,.7f,.4f),1,E);}
            Game->SkillEvent(TEXT("holy_rage"),this,nullptr,N);
        }else{for(const auto& W:SkillTargets)if(auto* D=W.Get())D->ApplyHolyControl(this,SkillStage==3);++LightSerial;}

    }else if(Kind==EInvaderKind::Saboteur){FireVolleyIndex=0;SkillStage=Health->Current<Health->Maximum*.5f ? 3 : 2;SkillAuxClock=0;}
}
void APigstyInvader::UpdateBoss20(float Delta)
{
    if(!Game || !IsAlive())return;
    if(WeakRemaining>0){WeakRemaining=FMath::Max(0.f,WeakRemaining-Delta);if(WeakRemaining==0)Game->SkillEvent(TEXT("priest_weak_end"),this);}
    if(Kind==EInvaderKind::Priest){
        if(ReviveWindup>0){ReviveWindup=FMath::Max(0.f,ReviveWindup-Delta);if(ReviveWindup==0)Game->CompleteRevival(this);}
        else if(ReviveCharge>=RevivalThreshold() && HolyDurability>0 && WeakRemaining<=0 && SkillWindup<=0)Game->BeginRevival(this);
    }
    if(!bBossEngaged){for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<1440000){bBossEngaged=true;break;}
        if(FVector::DistSquared2D(Game->Sty->GetActorLocation(),GetActorLocation())<1440000)bBossEngaged=true;}
    if(!bBossEngaged)return;
    SkillClock=FMath::Max(0.f,SkillClock-Delta);
    if(DomeActive){DomeRemaining=FMath::Max(0.f,DomeRemaining-Delta);if(DomeRemaining==0){DomeActive=Charging=false;Shield=0;Game->SkillEvent(TEXT("dome_expired"),this);}}
    if(DomeVisual){DomeVisual->SetVisibility(DomeActive && Shield>0);if(DomeMaterial){DomeMaterial->SetScalarParameterValue(TEXT("Shield"),MaxShield>0 ? Shield/MaxShield : 0);DomeMaterial->SetScalarParameterValue(TEXT("Hit"),ShieldFlash>0 ? 1 : 0);}}
    if(Charging){auto* W=ChargeWall.Get();if(!W || !W->Health->IsAlive()){Charging=false;Game->SkillEvent(TEXT("charge_target_lost"),this);}
        else if(CanStrike(W)){
            const FVector P=W->GetActorLocation();W->ReceiveMeleeHit(this,(400+W->Health->Maximum*.2f)*SkillScale(),false);
            for(APigstyDefense* D:TArray<TObjectPtr<APigstyDefense>>(Game->Defenses))if(D && D!=W && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),P)<=40000)D->Health->ApplyDamage(120*SkillScale());
            Charging=false;BossPause=1;Game->SkillEvent(TEXT("charge_hit"),this,W);Game->FX(TEXT("Ring"),P,FLinearColor(.3f,.7f,1),3);}
        return;
    }
    if(Kind==EInvaderKind::Saboteur && SkillWindup<=0 && !SkillTargets.IsEmpty() && FireVolleyIndex<SkillStage && FireExtinguished<=0){
        SkillAuxClock-=Delta;if(SkillAuxClock<=0){auto* D=SkillTargets[FireVolleyIndex%SkillTargets.Num()].Get();
            if(D && D->Health->IsAlive())if(auto* Can=GetWorld()->SpawnActor<APigstyFireCan>(ThrowOrigin(),FRotator::ZeroRotator)){Can->BossOil=true;Can->Configure(Game,D,90*SkillScale(),0,0,this);}
            ++FireVolleyIndex;SkillAuxClock=FireVolleyIndex==1 ? .6f : 3.4f;
            if(FireVolleyIndex>=SkillStage)SkillTargets.Empty();}
    }
    if(WeakRemaining>0)return;
    if(Kind==EInvaderKind::Priest){SkillAuxClock-=Delta;if(SkillAuxClock<=0 && ReviveWindup<=0){SkillAuxClock=28;Game->SpawnSkillEscorts(this,{EInvaderKind::Heavy,EInvaderKind::Farmhand,EInvaderKind::Slinger},{4,4,3});}}
    if(Kind==EInvaderKind::Farmhand){
        SweepClock-=Delta;auto* W=Game->FirstBlocker(Lane,Progress,Column);
        if(SweepWindup>0){SweepWindup=FMath::Max(0.f,SweepWindup-Delta);if(SweepWindup==0 && W && CanStrike(W)){
            int N=0;for(APigstyDefense* D:TArray<TObjectPtr<APigstyDefense>>(Game->Defenses))if(D && D!=W && D->Health->IsAlive() && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<=90000 && FVector::DotProduct((D->GetActorLocation()-GetActorLocation()).GetSafeNormal2D(),GetActorForwardVector())>=0 && N++<3)D->Health->ApplyDamage(90*SkillScale());
            Game->SkillEvent(TEXT("farmer_sweep"),this,W,FMath::Min(N,3));Game->FX(TEXT("Ring"),W->GetActorLocation()+FVector(0,0,12),FLinearColor(1,.62f,.18f,.5f),1.5f);}}
        else if(SweepClock<=0 && W && CanStrike(W)){SweepClock=8;SweepWindup=.9f;++FireAttackSerial;Game->SkillEvent(TEXT("farmer_sweep_warning"),this,W,.9f);Game->FX(TEXT("FireMark"),W->GetActorLocation(),FLinearColor(1,.64f,.2f,.4f),1.5f,W);}
    }
    if(SkillWindup>0){SkillWindup=FMath::Max(0.f,SkillWindup-Delta);if(SkillWindup==0)FinishBoss20();return;}
    if(SkillClock>0 || ReviveWindup>0 || FireExtinguished>0)return;
    SkillTargets.Empty();
    if(Kind==EInvaderKind::Heavy){auto* W=Game->FirstBlocker(Lane,Progress,Column);if(!W || FVector::DistSquared2D(W->GetActorLocation(),GetActorLocation())>1000000)return;if(!Game->ReserveCriticalSkill(this))return;ChargeWall=W;SkillStage=1;SkillWindup=1.5f;Game->SkillEvent(TEXT("charge_summon_warning"),this,W,1.5f);Game->FX(TEXT("PortalCast"),GetActorLocation(),FLinearColor(.4f,.6f,1,.4f),2,this);}
    else if(Kind==EInvaderKind::Farmhand){SkillWindup=3;SkillClock=20;Game->SkillEvent(TEXT("banner_warning"),this,nullptr,3);Game->FX(TEXT("PortalCast"),GetActorLocation(),FLinearColor(1,.65f,.2f,.4f),2,this);}
    else{
        const bool Rage=Kind==EInvaderKind::Priest && SkillSerial%2==0;
        TArray<APigstyDefense*> Targets;for(APigstyDefense* D:Game->Defenses)if(D && D->Health->IsAlive() && (Kind==EInvaderKind::Saboteur || (D->IsAttackTower() && !D->HolyImmune() && D->HolyImmunity<=0)) && FVector::DistSquared2D(D->GetActorLocation(),GetActorLocation())<=FMath::Square(Kind==EInvaderKind::Saboteur ? 650.f : 1000.f))Targets.Add(D);
        Targets.Sort([](const APigstyDefense& A,const APigstyDefense& B){const float X=A.RecentDPS(),Y=B.RecentDPS();return X==Y ? A.Cell.X*100+A.Cell.Y<B.Cell.X*100+B.Cell.Y : X>Y;});
        if(!Rage && Targets.IsEmpty())return;if(!Rage && !Game->ReserveCriticalSkill(this))return;
        SkillStage=Rage ? 1 : LightSerial%2==0 ? 3 : 4;
        const int Count=Kind==EInvaderKind::Saboteur ? 2 : SkillStage==3 ? 1 : 3;
        for(auto* D:Targets)if(SkillTargets.Num()<Count && (Kind==EInvaderKind::Saboteur || SkillTargets.IsEmpty() || FVector::DistSquared2D(D->GetActorLocation(),SkillTargets[0]->GetActorLocation())<=90000)){SkillTargets.Add(D);Game->FX(TEXT("HolySeal"),D->GetActorLocation(),Kind==EInvaderKind::Saboteur ? FLinearColor(1,.35f,.1f,.5f) : FLinearColor(1,.85f,.4f,.45f),1.8f,D);}
        SkillWindup=2.5f;SkillClock=Kind==EInvaderKind::Saboteur ? 16 : 18;++SkillSerial;Game->SkillEvent(Rage ? TEXT("holy_rage_warning") : Kind==EInvaderKind::Saboteur ? TEXT("oil_volley_warning") : TEXT("holy_light_warning"),this,SkillTargets.IsEmpty() ? nullptr : SkillTargets[0].Get(),2.5f);
    }
}

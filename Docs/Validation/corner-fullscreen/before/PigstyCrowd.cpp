#include "PigstyWorld.h"
#include "Engine/World.h"

namespace {
float SurfaceDistance(FVector P,AActor* A){const FVector E=Cast<APigstyDefense>(A) ? FVector(90,90,0) : A->GetComponentsBoundingBox(true).GetExtent();const FVector D=P-A->GetActorLocation();return FVector2D(FMath::Max(0.f,FMath::Abs(D.X)-E.X),FMath::Max(0.f,FMath::Abs(D.Y)-E.Y)).Size();}
FVector ContactPoint(AActor* Target,FVector Approach,float Angle,float Gap){const FVector Ext=Cast<APigstyDefense>(Target) ? FVector(90,90,0) : Target->GetComponentsBoundingBox(true).GetExtent();const FVector D=Approach.RotateAngleAxis(Angle,FVector::UpVector).GetSafeNormal2D();const float R=FMath::Min(Ext.X/FMath::Max(.001f,FMath::Abs(D.X)),Ext.Y/FMath::Max(.001f,FMath::Abs(D.Y)));return Target->GetActorLocation()+D*(R+Gap);}
}
void APigstyGameMode::AdvanceQueues(float Delta)
{
    if(Delta<=0)return;TArray<APigstyInvader*> Ordered;for(APigstyInvader* E:Invaders)if(E && E->IsAlive())Ordered.Add(E);
    Ordered.Sort([](const APigstyInvader& A,const APigstyInvader& B){return A.Progress==B.Progress ? A.SpawnOrder<B.SpawnOrder : A.Progress>B.Progress;});
    for(APigstyDefense* D:Defenses)D->SiegeCount=0;
    TMap<AActor*,TArray<APigstyInvader*>> Groups;
    for(auto* E:Ordered){AActor* Target=FirstBlocker(E->Lane,E->Progress);if(!Target)Target=Sty;const float Dist=FVector::Dist2D(E->GetActorLocation(),Target->GetActorLocation());
        const bool Near=Dist<650 && (Target!=Sty || E->Progress>Routes[E->Lane]->Length()-600);
        // Contact slots can lie beside or beyond a wall. Rejoin from the real position after it breaks.
        if(E->bInContact && !Near)E->Progress=FMath::Max(E->Progress,Routes[E->Lane]->NearestProgress(E->GetActorLocation()));
        E->bInContact=Near;
        E->bWallContact=Near && Target!=Sty;
        const float RadiusScale=E->bWallContact ? .4f : Near ? .7f : APigstyInvader::WalkAvoidanceScale;
        // Packing can shrink immediately; expanding bodies must not jam each other after a wall breaks.
        E->CurrentAvoidanceScale=RadiusScale<E->CurrentAvoidanceScale ? RadiusScale : FMath::Min(RadiusScale,E->CurrentAvoidanceScale+Delta*.12f);
        if(!Near || E->ContactTarget.Get()!=Target){E->ContactSlot=INDEX_NONE;E->ContactTarget=Near ? Target : nullptr;}
        if(Near)Groups.FindOrAdd(Target).Add(E);
    }
    for(auto& Pair:Groups){auto* Target=Pair.Key;auto& Units=Pair.Value;const bool Core=Target==Sty;const int Slots=Core ? 12 : 10;TSet<int> Taken;
        if(!Core){
            auto* Wall=CastChecked<APigstyDefense>(Target);int Rows[3]={0,0,0};
            // Soft packed ranks. Attack range, not a four-unit slot cap, gates attacks.
            for(auto* E:Units){
                const int Side=E->ContactSlot!=INDEX_NONE ? E->ContactSlot%3 : E->Column;
                const int Row=Rows[Side]++;E->ContactSlot=Row*3+Side;
                const float PackedBack=Row<3 ? 146.f+Row*44 : 310.f+(Row-3)*78;
                const float Back=E->Kind==EInvaderKind::Slinger ? FMath::Max(360.f,PackedBack) : PackedBack;
                E->ContactProgress=FMath::Max(0.f,Wall->RouteDistance-Back);
                const auto* R=Routes[E->Lane].Get();const FVector Center=R->Position(E->ContactProgress);
                E->ContactGoal=Center+(R->ColumnPosition(E->ContactProgress,Side)-Center)*(48.f/34);
                ++Wall->SiegeCount;
            }
            continue;
        }
        for(auto* E:Units)if(E->ContactSlot>=0 && E->ContactSlot<Slots && !Taken.Contains(E->ContactSlot))Taken.Add(E->ContactSlot);else E->ContactSlot=INDEX_NONE;
        Units.StableSort([](const APigstyInvader& A,const APigstyInvader& B){const bool AS=A.Kind==EInvaderKind::Slinger || A.Kind==EInvaderKind::Priest || A.Kind==EInvaderKind::Captain,BS=B.Kind==EInvaderKind::Slinger || B.Kind==EInvaderKind::Priest || B.Kind==EInvaderKind::Captain;return AS!=BS ? !AS : A.SpawnOrder<B.SpawnOrder;});
        for(auto* E:Units){const auto* R=Routes[E->Lane].Get();const float D=Core ? R->Length() : CastChecked<APigstyDefense>(Target)->RouteDistance;FVector Approach=(R->Position(D-100)-R->Position(D)).GetSafeNormal2D();if(Core)Approach=FVector(0,1,0);
            if(E->Kind==EInvaderKind::Slinger){E->ContactSlot=INDEX_NONE;E->ContactGoal=ContactPoint(Target,Approach,(E->SpawnOrder%3-1)*25,360);continue;}
            if(E->ContactSlot==INDEX_NONE){float Best=MAX_flt;int Slot=INDEX_NONE;FVector Goal;
                for(int I=0;I<Slots;++I)if(!Taken.Contains(I)){const float Span=Core ? 270.f : 240.f;const float A=-Span*.5f+Span*I/(Slots-1);const FVector P=ContactPoint(Target,Approach,A,140);bool Free=true;
                    for(APigstyDefense* Other:Defenses)if(Other!=Target && Other->Health->IsAlive() && SurfaceDistance(P,Other)<E->CollisionRadius()+8){Free=false;break;}
                    for(auto* Other:Units)if(Other!=E && Other->ContactSlot!=INDEX_NONE && FVector::DistSquared2D(P,Other->ContactGoal)<FMath::Square(E->CollisionRadius()+Other->CollisionRadius()+4)){Free=false;break;}
                    const float Score=FVector::DistSquared2D(P,E->GetActorLocation());if(Free && Score<Best){Best=Score;Slot=I;Goal=P;}}
                if(Slot!=INDEX_NONE){E->ContactSlot=Slot;E->ContactGoal=Goal;Taken.Add(Slot);}
            }
            if(E->ContactSlot==INDEX_NONE)E->ContactGoal=ContactPoint(Target,Approach,(E->SpawnOrder%5-2)*17,310+(E->SpawnOrder%3)*95);
            if(auto* Wall=Cast<APigstyDefense>(Target))++Wall->SiegeCount;
        }
    }
    TArray<TArray<APigstyInvader*>> Front;Front.SetNum(Routes.Num());for(auto& Lane:Front)Lane.Init(nullptr,3);
    for(auto* E:Ordered){if(!E->IsActorTickEnabled())continue;E->AvoidanceHold=FMath::Max(0.f,E->AvoidanceHold-Delta);auto* R=Routes[E->Lane].Get();const FVector Old=E->GetActorLocation();FVector Goal,PathStep=FVector::ZeroVector;float GoalProgress=E->Progress;const float Speed=E->RootRemaining>0 ? 0 : E->Spec().Speed*E->SpeedMultiplier*E->SlowMultiplier;
        const bool WallContact=E->bWallContact;const bool RouteMove=!E->bInContact || WallContact;
        if(!RouteMove)Goal=E->ContactGoal;
        else {float Limit=R->Length()-80;if(auto* B=FirstBlocker(E->Lane,E->Progress))Limit=FMath::Min(Limit,B->RouteDistance-150);
            if(WallContact)Limit=E->ContactProgress;
            else{
                if(E->Kind==EInvaderKind::Captain || E->Kind==EInvaderKind::Priest || E->Kind==EInvaderKind::Slinger){APigstyInvader* Guard=nullptr;float Best=550;for(auto* Other:Ordered)if(Other->Lane==E->Lane && Other->Kind==EInvaderKind::Heavy && Other->Progress>=E->Progress){const float Gap=Other->Progress-E->Progress;if(Gap<Best){Best=Gap;Guard=Other;}}if(Guard)Limit=FMath::Min(Limit,FMath::Max(E->Progress,Guard->Progress-110));}
                if(auto* F=Front[E->Lane][E->Column])Limit=FMath::Min(Limit,F->Progress-(F->CollisionRadius()+E->CollisionRadius()+12)*(R->IsBend(E->Progress) ? 1.42f : 1.f));
            }
            GoalProgress=FMath::Min(E->Progress+Speed*Delta,FMath::Max(E->Progress,Limit));
            auto ColumnPoint=[&](float P){if(!WallContact)return R->ColumnPosition(P,E->Column);const FVector Center=R->Position(P);return Center+(R->ColumnPosition(P,E->ContactSlot%3)-Center)*(48.f/34);};
            const FVector Nominal=ColumnPoint(E->Progress);PathStep=ColumnPoint(GoalProgress)-Nominal;
            FVector Tangent=PathStep.GetSafeNormal2D();if(Tangent.IsNearlyZero())Tangent=(R->Position(E->Progress+35)-R->Position(E->Progress-35)).GetSafeNormal2D();
            FVector Correction=Nominal-Old;Correction-=Tangent*FVector::DotProduct(Correction,Tangent);
            Correction=(Correction*FMath::Min(1.f,Delta*5)).GetClampedToMaxSize(Speed*Delta*.6f);
            // Rejoin a column gradually while continuing forward, instead of darting sideways then back.
            Goal=Old+PathStep+Correction;if(!WallContact)Front[E->Lane][E->Column]=E;
        }
        FVector Wanted=(Goal-Old).GetSafeNormal2D();const float Step=FMath::Min(Speed*Delta,FVector::Dist2D(Goal,Old));FVector Next=Old;float Best=MAX_flt,BestTurn=0;
        const float RoadBefore=!RouteMove ? 0 : FVector::DistSquared2D(Old,R->Position(R->NearestProgress(Old)));
        // Do not discard a frame's travel merely because it is below 5 cm.
        if(Step>.001f)for(float A:{0.f,25.f,-25.f,50.f,-50.f,75.f,-75.f,100.f,-100.f}){
            if(RouteMove && FMath::Abs(A)>75)continue;
            FVector Trial=Old+Wanted.RotateAngleAxis(A,FVector::UpVector)*Step;Trial.Z=Old.Z;bool Free=FMath::Abs(Trial.X)<2300 && Trial.Y>-1900 && Trial.Y<1900;
            if(Free && RouteMove){const FVector Center=R->Position(R->NearestProgress(Trial));const float HalfWidth=Balance->CellSize*.5f+(WallContact ? 12.f : 0.f)-FMath::Max(E->CollisionRadius(),E->Spec().BodyRadius*APigstyInvader::WalkAvoidanceScale)-1;const float RoadAfter=FVector::DistSquared2D(Trial,Center);
                // A former siege slot may be outside the road. Permit gradual re-entry, not a one-frame jump.
                Free=RoadAfter<=FMath::Square(FMath::Max(0.f,HalfWidth)) || RoadAfter<RoadBefore-.001f;}
            if(!Free)continue;
            for(auto* Other:Ordered)if(Other!=E){
                const bool Priority=!E->bInContact && Other->Lane==E->Lane && (E->Progress>Other->Progress+1 || (FMath::Abs(E->Progress-Other->Progress)<=1 && E->SpawnOrder<Other->SpawnOrder));
                // Let the leading body pivot past a small shoulder overlap; following bodies still yield.
                const bool SameWall=WallContact && Other->ContactTarget==E->ContactTarget;
                const float Min=(E->CollisionRadius()+Other->CollisionRadius())*(SameWall ? .75f : Priority ? .85f : 1.f)+4,Before=FVector::DistSquared2D(Old,Other->GetActorLocation()),After=FVector::DistSquared2D(Trial,Other->GetActorLocation());if(After<FMath::Square(Min) && After<=Before+.001f){Free=false;break;}}
            if(Free)for(APigstyDefense* D:Defenses)if(D->Health->IsAlive()){const float Before=SurfaceDistance(Old,D),After=SurfaceDistance(Trial,D);if(After<E->CollisionRadius()+5 && After<=Before){Free=false;break;}}
            const float SwitchCost=E->AvoidanceHold>0 && E->AvoidanceSide!=0 && A!=0 && FMath::Sign(A)!=E->AvoidanceSide ? Step*6 : 0;
            const float Score=FVector::DistSquared2D(Trial,Goal)+FMath::Abs(A)*.05f+SwitchCost;if(Free && Score<Best){Best=Score;Next=Trial;BestTurn=A;if(A==0)break;}}
        if(BestTurn!=0){E->AvoidanceSide=BestTurn>0 ? 1 : -1;E->AvoidanceHold=.25f;}
        E->SetActorLocation(Next);E->MoveVelocity=(Next-Old)/FMath::Max(.001f,Delta);
        if(RouteMove){
            // Integrate actual travel along the offset path, independently of lateral re-entry.
            // Center-spline projection pins outside columns to corners and merging bodies to a broken wall.
            const double GoalSquare=PathStep.SizeSquared2D();
            const float Fraction=GoalSquare>.000001 ? FMath::Clamp(float(FVector::DotProduct(Next-Old,PathStep)/GoalSquare),0.f,1.f) : 0;
            E->Progress=FMath::Lerp(E->Progress,GoalProgress,Fraction);
        }else if(auto* Wall=Cast<APigstyDefense>(E->ContactTarget.Get()))E->Progress=FMath::Min(Wall->RouteDistance-25,FMath::Max(E->Progress,R->NearestProgress(Next)));
        const FVector Face=E->bInContact && E->ContactTarget.IsValid() ? E->ContactTarget->GetActorLocation()-Next : R->Position(E->Progress+90)-R->Position(E->Progress-90);
        if(!Face.IsNearlyZero())E->SetActorRotation(FMath::RInterpTo(E->GetActorRotation(),FRotator(0,Face.Rotation().Yaw,0),Delta,10));
    }
}

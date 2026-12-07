#include "PigstyStatusPresentation.h"
#include "PigstyWorld.h"
#include "Engine/World.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Engine/Texture2D.h"
namespace PigstyStatusUI
{
FList Collect(const APigstyInvader* A)
{
    FList R;if(!A || !A->IsAlive())return R;
    auto Add=[&](EIcon I,int N=INDEX_NONE,float F=1.f){R.Add({I,N,F});};
    if(A->HolyDurability>0)Add(EIcon::Seal,A->HolyLayers(),float((A->HolyDurability-1)%FMath::Max(1,A->HolyCapacity)+1)/FMath::Max(1,A->HolyCapacity));
    if(A->HolyBlessings>0)Add(EIcon::Blessing,A->HolyBlessings);
    if(A->WeakRemaining>0)Add(EIcon::Weak);
    if(A->ReviveWindup>0)Add(EIcon::Revive,FMath::Max(1,A->ReviveSouls.Num()));
    if(A->EscortCallWindup>0)Add(EIcon::Portal);
    if(A->Kind==EInvaderKind::Heavy){if(A->Shield>0)Add(EIcon::Shield,FMath::CeilToInt(A->Shield));else if(A->ShieldCooldown>0)Add(EIcon::ShieldEmpty);}
    else if(A->IsProtected())Add(EIcon::Protected);
    if(A->RevivalGrace>0 || A->PortalGrace>0)Add(EIcon::Cover,50);
    if(A->bRevived && A->ReviveWindup<=0)Add(EIcon::Revive);
    if(A->StingRemaining>0 && A->StingDPS>0)Add(EIcon::Poison);
    if(A->Vulnerability>0)Add(EIcon::Vulnerable,FMath::RoundToInt(A->Vulnerability*100));
    if(A->BriarRemaining>0 && A->BriarVulnerability>0)Add(EIcon::Briar,FMath::RoundToInt(A->BriarVulnerability*100));
    if(A->HealCut>0)Add(EIcon::AntiHeal,FMath::RoundToInt(A->HealCut*100));
    if(A->RootRemaining>0)Add(EIcon::Root);
    else if(A->SlowRemaining>0 && A->SlowMultiplier<.999f)Add(EIcon::Slow,FMath::RoundToInt((1-A->SlowMultiplier)*100));
    if(A->RallyRemaining>0 || A->RoyalRageRemaining>0)Add(EIcon::Rally,FMath::RoundToInt(FMath::Max(A->RallyRemaining>0 ? A->RallyMove : 0.f,A->RoyalRageRemaining>0 ? .25f : 0.f)*100));
    if(FMath::Max(A->DamageMultiplier,A->RoyalRageDamage)>1.001f)Add(EIcon::Attack,FMath::RoundToInt((FMath::Max(A->DamageMultiplier,A->RoyalRageDamage)-1)*100));
    if(!A->FatigueStacks.IsEmpty())Add(EIcon::Fatigue,A->FatigueStacks.Num());
    if(A->TauntTarget())Add(EIcon::Taunt);
    if(A->FireExtinguished>0)Add(EIcon::Doused);
    else if(A->MudExposure>0)Add(EIcon::Dousing,FMath::RoundToInt(100*A->MudExposure/A->DouseThreshold()));
    if(A->BossWindup>0 || A->BossChannel>0 || A->GuardWindup>0 || A->FireWindupRemaining>0)Add(EIcon::Cast);
    if(A->WardHits>0 && A->WardRemaining>0)Add(EIcon::EscortWard,A->WardHits);
    if(A->SkillWindup>0 || A->Charging)Add(A->Kind==EInvaderKind::Heavy ? EIcon::Charge : EIcon::Cast);
    return R;
}
FList Collect(const APigstyDefense* D)
{
    FList R;if(!D || !D->Health->IsAlive())return R;
    auto Add=[&](EIcon I,int N=INDEX_NONE){R.Add({I,N,1});};
    if(D->HasHolyControl(true))Add(EIcon::Paralyzed);else if(D->HasHolyControl())Add(EIcon::Suppressed,50);
    if(D->HolyImmunity>0)Add(EIcon::DispelImmune);
    if(D->IsBeam() && D->BeamLayer()>0)Add(EIcon::Beam,D->BeamLayer());
    if(D->GuardFeedbackRemaining>0)Add(D->GuardFeedback==2 ? EIcon::Reflect : EIcon::Shield);
    if(D->Kind!=EDefenseKind::Scarecrow && D->Health->GuardedUntil>D->GetWorld()->GetTimeSeconds())Add(EIcon::Protected);
    if(D->MudActionUntil>D->GetWorld()->GetTimeSeconds())Add(EIcon::Dousing);
    if(D->HiveRegenRemaining>0)Add(EIcon::Regen);
    if(D->BurnRemaining>0)Add(EIcon::Burn);
    if(D->MudCoatRemaining>0)Add(EIcon::MudCoat);
    if(D->RageRemaining>0)Add(EIcon::Rage,FMath::RoundToInt(D->RageRateBonus*100));
    if(D->RoyalChargeRemaining>0)Add(EIcon::Enchant,1);
    if(D->Kind==EDefenseKind::Beehive && D->Level>=3 && D->Branch==1 && D->Stats().HealFraction>0)Add(EIcon::Bottle,D->HealingCharges);
    if(D->Stats().NectarCapacity>0)Add(EIcon::Nectar,D->NectarCharges);
    if(D->RepairCooldown>0)Add(EIcon::Repair);
    return R;
}
FShieldMeter ShieldMeter(const APigstyInvader* A)
{
    FShieldMeter M;if(!A)return M;
    if(A->WardHits>0 && A->WardRemaining>0){M.Visible=true;M.Fraction=A->WardHits/60.f;M.Tint={1,.82f,.4f};}
    else if(A->HolyDurability>0){M.Visible=true;M.Fraction=float((A->HolyDurability-1)%FMath::Max(1,A->HolyCapacity)+1)/FMath::Max(1,A->HolyCapacity);M.Tint={1,.73f,.12f};}
    else if(A->Kind==EInvaderKind::Heavy && A->MaxShield>0){M.Visible=true;M.Fraction=FMath::Clamp(A->Shield/A->MaxShield,0.f,1.f);M.Tint={.25f,.68f,1};}
    return M;
}
FLinearColor Color(EIcon I)
{
    switch(I){
    case EIcon::Paralyzed:return {1,.57f,.26f};case EIcon::Suppressed:return {.77f,.48f,1};case EIcon::DispelImmune:return {.25f,.93f,.7f};case EIcon::EscortWard:return {1,.82f,.4f};case EIcon::Charge:return {.3f,.73f,1};
    case EIcon::MudCoat:return {.32f,.76f,.66f};
    case EIcon::Nectar:return {1,.78f,.23f};
    case EIcon::Seal:return {1,.73f,.12f};case EIcon::Blessing:return {1,.55f,.76f};
    case EIcon::Shield:case EIcon::ShieldEmpty:case EIcon::Protected:return {.35f,.76f,1};case EIcon::Weak:return {.25f,.62f,1};
    case EIcon::Revive:case EIcon::Cover:case EIcon::Regen:case EIcon::Bottle:return {.28f,.95f,.65f};
    case EIcon::Vulnerable:case EIcon::Poison:case EIcon::Portal:case EIcon::Enchant:return {.77f,.39f,1};
    case EIcon::AntiHeal:return {1,.38f,.51f};case EIcon::Burn:case EIcon::Rage:case EIcon::Cast:return {1,.53f,.17f};
    case EIcon::Doused:case EIcon::Dousing:case EIcon::Slow:case EIcon::Root:return {.24f,.86f,.87f};
    case EIcon::Fatigue:return {.66f,.82f,.38f};case EIcon::Briar:return {.66f,.82f,.38f};case EIcon::Repair:return {.73f,.77f,.73f};case EIcon::Reflect:return {.58f,.69f,1};default:return {1,.81f,.28f};}
}
FString Description(const FBadge& B)
{
    const TCHAR* Names[]={TEXT("Holy seals"),TEXT("Divine blessings"),TEXT("Shared shield"),TEXT("Shield recharging"),TEXT("Guard protected"),TEXT("Weakened"),TEXT("Revival"),TEXT("Abyss portal"),TEXT("Recovery cover"),TEXT("Venom"),TEXT("Damage taken"),TEXT("Healing reduced"),TEXT("Slowed"),TEXT("Rooted"),TEXT("Rally haste"),TEXT("Attack bonus"),TEXT("Taunted"),TEXT("Doused"),TEXT("Dousing"),TEXT("Regeneration"),TEXT("Burning"),TEXT("Attack rate bonus"),TEXT("Next attack enchanted"),TEXT("Healing charges"),TEXT("Reflected"),TEXT("Repair cooling down"),TEXT("Casting"),TEXT("Briar damage taken"),TEXT("Fatigue (-10% attack rate per stack)"),TEXT("Focused beam layer"),TEXT("Emergency nectar"),TEXT("Mud shell: burn damage -50%"),TEXT("Forward harvest"),TEXT("Hold E to harvest")};
    const TCHAR* Extra[]={TEXT("Paralyzed: cleanse or defeat caster"),TEXT("Holy attack-rate suppression"),TEXT("Holy control immunity"),TEXT("Escort holy ward"),TEXT("Shielded charge")};
    FString S=int(B.Icon)<UE_ARRAY_COUNT(Names) ? Names[int(B.Icon)] : Extra[int(B.Icon)-UE_ARRAY_COUNT(Names)];if(B.Number!=INDEX_NONE)S+=FString::Printf(TEXT(" %d%s"),B.Number,B.Icon==EIcon::Briar || B.Icon==EIcon::Vulnerable || B.Icon==EIcon::AntiHeal || B.Icon==EIcon::Slow || B.Icon==EIcon::Rally || B.Icon==EIcon::Attack || B.Icon==EIcon::Rage || B.Icon==EIcon::Cover || B.Icon==EIcon::Dousing ? TEXT("%") : TEXT(""));return S;
}
float Height(int Count,int Columns,float Side){return Count>0 ? FMath::DivideAndRoundUp(Count,FMath::Max(1,Columns))*(Side+5) : 0;}
static void Box(FSlateWindowElementList& E,int L,const FGeometry& G,FVector2D P,FVector2D S,FLinearColor C,float Radius=3)
{FSlateRoundedBoxBrush B(FLinearColor::White,Radius);FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(S,FSlateLayoutTransform(P)),&B,ESlateDrawEffect::None,C);}
static void Glyph(FSlateWindowElementList& E,int L,const FGeometry& G,FVector2D P,float Side,const FBadge& B,UTexture2D* Core,UTexture2D* Support,UTexture2D* Growth,UTexture2D* Cooperation)
{
    int Index=INDEX_NONE;UTexture2D* Atlas=nullptr;
    switch(B.Icon){
    case EIcon::MudCoat:Atlas=Cooperation;Index=0;break;case EIcon::ForwardHarvest:Atlas=Cooperation;Index=2;break;case EIcon::TimedHarvest:Atlas=Cooperation;Index=3;break;case EIcon::Nectar:Atlas=B.Number==0 ? Growth : Cooperation;Index=B.Number==0 ? 1 : 1;break;case EIcon::Beam:Atlas=Growth;Index=2;break;case EIcon::Fatigue:Atlas=Growth;Index=3;break;case EIcon::Briar:Atlas=Growth;Index=4;break;case EIcon::Rage:Atlas=Growth;Index=5;break;
    case EIcon::Seal:Atlas=Core;Index=0;break;case EIcon::Blessing:Atlas=Core;Index=1;break;case EIcon::Vulnerable:Atlas=Core;Index=2;break;case EIcon::AntiHeal:Atlas=Core;Index=3;break;case EIcon::Slow:Atlas=Core;Index=4;break;case EIcon::Burn:Atlas=Core;Index=5;break;case EIcon::Regen:Atlas=Core;Index=6;break;case EIcon::Bottle:Atlas=Core;Index=8;break;
    case EIcon::Shield:case EIcon::Protected:case EIcon::Cover:Atlas=Support;Index=0;break;case EIcon::ShieldEmpty:case EIcon::Weak:Atlas=Support;Index=1;break;case EIcon::Portal:Atlas=Support;Index=2;break;case EIcon::Revive:Atlas=Support;Index=3;break;case EIcon::Taunt:Atlas=Support;Index=4;break;case EIcon::Enchant:Atlas=Support;Index=5;break;case EIcon::Reflect:Atlas=Support;Index=6;break;case EIcon::Rally:Atlas=Support;Index=7;break;case EIcon::Root:Atlas=Support;Index=8;break;default:break;}
    if(Atlas && Index!=INDEX_NONE){FSlateBrush Brush;Brush.SetResourceObject(Atlas);const int Grid=Atlas==Cooperation ? 2 : 3;Brush.ImageSize=FVector2D(Atlas->GetSizeX()/float(Grid),Atlas->GetSizeY()/float(Grid));Brush.SetUVRegion(FBox2D(FVector2D((Index%Grid)/float(Grid),(Index/Grid)/float(Grid)),FVector2D((Index%Grid+1)/float(Grid),(Index/Grid+1)/float(Grid))));const float DrawSide=Side*1.15f;FLinearColor Tint=FLinearColor::White;if(B.Icon==EIcon::ShieldEmpty || ((B.Icon==EIcon::Bottle || B.Icon==EIcon::Nectar) && B.Number==0))Tint={.55f,.55f,.55f,.55f};FSlateDrawElement::MakeBox(E,L,G.ToPaintGeometry(FVector2D(DrawSide),FSlateLayoutTransform(P-FVector2D((DrawSide-Side)*.5f))),&Brush,ESlateDrawEffect::None,Tint);return;}
    auto Ink=Color(B.Icon);if(B.Icon==EIcon::ShieldEmpty || ((B.Icon==EIcon::Bottle || B.Icon==EIcon::Nectar) && B.Number==0))Ink*=.48f;
    auto Stroke=[&](const TArray<FVector2D>& V){FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),V,ESlateDrawEffect::None,FLinearColor(.055f,.09f,.1f,.9f),true,3.7f);FSlateDrawElement::MakeLines(E,L+1,G.ToPaintGeometry(),V,ESlateDrawEffect::None,Ink,true,2.1f);};
    auto Path=[&](std::initializer_list<FVector2D> Points){TArray<FVector2D> V;for(auto Q:Points)V.Add(P+Q*Side);Stroke(V);};
    auto Ring=[&](FVector2D C,float RX,float RY){TArray<FVector2D> V;for(int I=0;I<=16;++I){const float A=I*2*PI/16;V.Add(P+(C+FVector2D(FMath::Cos(A)*RX,FMath::Sin(A)*RY))*Side);}Stroke(V);};
    switch(B.Icon){
    case EIcon::Paralyzed:Ring({.5f,.45f},.32f,.32f);Path({{.2f,.75f},{.8f,.15f}});Path({{.42f,.2f},{.42f,.63f}});Path({{.59f,.2f},{.59f,.63f}});break;
    case EIcon::Suppressed:Ring({.5f,.45f},.32f,.32f);Path({{.5f,.17f},{.5f,.65f},{.3f,.46f},{.5f,.65f},{.7f,.46f}});break;
    case EIcon::DispelImmune:Ring({.5f,.45f},.34f,.34f);Path({{.5f,.2f},{.5f,.7f}});Path({{.25f,.45f},{.75f,.45f}});break;
    case EIcon::EscortWard:Path({{.2f,.2f},{.5f,.08f},{.8f,.2f},{.7f,.65f},{.5f,.84f},{.3f,.65f},{.2f,.2f}});break;
    case EIcon::Charge:Path({{.1f,.2f},{.5f,.45f},{.1f,.7f}});Path({{.45f,.2f},{.85f,.45f},{.45f,.7f}});break;
    case EIcon::Seal:case EIcon::Shield:case EIcon::ShieldEmpty:case EIcon::Protected:case EIcon::Cover:case EIcon::Weak:case EIcon::Reflect:
        Path({{.2f,.16f},{.5f,.06f},{.8f,.16f},{.76f,.58f},{.5f,.84f},{.24f,.58f},{.2f,.16f}});
        if(B.Icon==EIcon::Weak || B.Icon==EIcon::ShieldEmpty)Path({{.58f,.13f},{.4f,.38f},{.6f,.48f},{.43f,.72f}});
        else if(B.Icon==EIcon::Reflect)Path({{.28f,.47f},{.7f,.47f},{.56f,.32f},{.7f,.47f},{.56f,.62f}});
        else if(B.Icon==EIcon::Cover){Path({{.5f,.28f},{.5f,.62f}});Path({{.33f,.45f},{.67f,.45f}});}
        else if(B.Icon==EIcon::Seal){Box(E,L,G,P+FVector2D(.31f,.48f)*Side,FVector2D(.38f*FMath::Clamp(B.Fill,0.f,1.f),.12f)*Side,Ink,1);}
        else Path({{.34f,.44f},{.45f,.57f},{.66f,.31f}});break;
    case EIcon::Blessing:
        Path({{.18f,.83f},{.42f,.55f},{.67f,.25f}});Path({{.34f,.65f},{.31f,.35f},{.56f,.12f},{.79f,.2f},{.73f,.48f},{.5f,.68f},{.34f,.65f}});Path({{.4f,.45f},{.59f,.45f}});break;
    case EIcon::Vulnerable:
        Path({{.25f,.18f},{.65f,.18f},{.86f,.5f},{.65f,.82f},{.25f,.82f},{.06f,.5f},{.25f,.18f}});Path({{.58f,.15f},{.38f,.45f},{.59f,.53f},{.39f,.84f}});break;
    case EIcon::AntiHeal:
        Path({{.34f,.13f},{.64f,.13f},{.64f,.34f},{.84f,.34f},{.84f,.63f},{.64f,.63f},{.64f,.84f},{.34f,.84f},{.34f,.63f},{.14f,.63f},{.14f,.34f},{.34f,.34f},{.34f,.13f}});Path({{.12f,.86f},{.87f,.1f}});break;
    case EIcon::Burn:case EIcon::Poison:case EIcon::Doused:case EIcon::Dousing:case EIcon::Slow:
        Path({{.48f,.08f},{.72f,.4f},{.79f,.63f},{.66f,.81f},{.33f,.81f},{.18f,.64f},{.25f,.4f},{.48f,.08f}});
        if(B.Icon==EIcon::Burn)Path({{.43f,.68f},{.5f,.38f},{.63f,.68f}});
        if(B.Icon==EIcon::Doused)Path({{.13f,.86f},{.85f,.14f}});
        if(B.Icon==EIcon::Slow){Path({{.31f,.49f},{.5f,.67f},{.69f,.49f}});}break;
    case EIcon::Root:Path({{.2f,.15f},{.2f,.82f},{.8f,.82f},{.8f,.15f}});Path({{.4f,.15f},{.4f,.82f}});Path({{.6f,.15f},{.6f,.82f}});Path({{.15f,.4f},{.85f,.4f}});break;
    case EIcon::Revive:Path({{.25f,.43f},{.5f,.16f},{.75f,.43f}});Path({{.5f,.16f},{.5f,.74f}});Path({{.17f,.62f},{.17f,.86f},{.83f,.86f},{.83f,.62f}});break;
    case EIcon::Portal:{TArray<FVector2D> V;for(int I=0;I<30;++I){float A=I*.3f,R=.35f*(1-I/36.f);V.Add(P+(FVector2D(.48f)+FVector2D(FMath::Cos(A),FMath::Sin(A))*R)*Side);}FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),V,ESlateDrawEffect::None,Ink,true,1.7f);break;}
    case EIcon::Rally:Path({{.15f,.2f},{.48f,.49f},{.15f,.78f}});Path({{.49f,.2f},{.82f,.49f},{.49f,.78f}});break;
    case EIcon::Beam:Path({{.12f,.78f},{.88f,.2f}});Path({{.22f,.9f},{.98f,.32f}});break;
    case EIcon::Fatigue:case EIcon::Briar:Path({{.2f,.18f},{.75f,.85f},{.75f,.52f}});Path({{.75f,.85f},{.42f,.85f}});Path({{.22f,.44f},{.46f,.21f}});break;
    case EIcon::Attack:Path({{.2f,.82f},{.75f,.15f},{.75f,.48f}});Path({{.75f,.15f},{.42f,.15f}});Path({{.22f,.56f},{.46f,.79f}});break;
    case EIcon::Taunt:Ring({.48f,.47f},.38f,.22f);Ring({.48f,.47f},.09f,.09f);break;
    case EIcon::Nectar:Path({{.48f,.07f},{.82f,.35f},{.82f,.68f},{.48f,.9f},{.15f,.68f},{.15f,.35f},{.48f,.07f}});Path({{.48f,.3f},{.48f,.67f}});Path({{.3f,.48f},{.67f,.48f}});break;
    case EIcon::Regen:Ring({.48f,.47f},.37f,.37f);Path({{.48f,.24f},{.48f,.7f}});Path({{.25f,.47f},{.71f,.47f}});break;
    case EIcon::Rage:Path({{.57f,.07f},{.22f,.52f},{.5f,.52f},{.38f,.88f},{.83f,.38f},{.55f,.38f},{.57f,.07f}});break;
    case EIcon::Bottle:Path({{.35f,.12f},{.65f,.12f},{.65f,.31f},{.78f,.45f},{.78f,.83f},{.23f,.83f},{.23f,.45f},{.35f,.31f},{.35f,.12f}});Path({{.26f,.57f},{.75f,.57f}});break;
    case EIcon::Repair:Path({{.16f,.81f},{.61f,.36f},{.6f,.17f},{.81f,.14f},{.72f,.32f},{.86f,.44f},{.69f,.5f},{.56f,.43f},{.22f,.86f},{.16f,.81f}});break;
    default:{TArray<FVector2D> V;for(int I=0;I<=8;++I){float A=I*PI/4,R=I%2 ? .14f : .41f;V.Add(P+(FVector2D(.48f)+FVector2D(FMath::Cos(A),FMath::Sin(A))*R)*Side);}FSlateDrawElement::MakeLines(E,L,G.ToPaintGeometry(),V,ESlateDrawEffect::None,Ink,true,1.7f);break;}
    }
}
void Paint(FSlateWindowElementList& E,int L,const FGeometry& G,const FList& Badges,FVector2D Center,int Columns,float Side,FVector2D Pointer,UTexture2D* Core,UTexture2D* Support,UTexture2D* Growth,UTexture2D* Cooperation)
{
    const float Cell=Side+5;const FLinearColor Dark(.045f,.055f,.085f,.94f),White(1,.98f,.91f);int Hover=INDEX_NONE;FVector2D HoverP;
    for(int I=0;I<Badges.Num();++I){const int Row=I/Columns,Count=FMath::Min(Columns,Badges.Num()-Row*Columns);const FVector2D P=Center+FVector2D((I%Columns-(Count-1)*.5f)*Cell-Side*.5f,Row*Cell);
        Glyph(E,L+1,G,P,Side,Badges[I],Core,Support,Growth,Cooperation);
        if(Badges[I].Number!=INDEX_NONE && Badges[I].Icon!=EIcon::Shield){const int N=Badges[I].Number;const FString Text=N>=1000 ? FString::Printf(TEXT("%.1fk"),N/1000.f) : FString::FromInt(N);const int Font=Text.Len()>2 ? 8 : 9;const float Width=FMath::Max(10,Text.Len()*5+4);const FVector2D Q=P+FVector2D(Side-Width+4,Side-7);
            const auto Face=FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),Font);const FVector2D At=Q+FVector2D(2,-1);
            for(const FVector2D Offset:{FVector2D(-1,0),FVector2D(1,0),FVector2D(0,-1),FVector2D(0,1)})FSlateDrawElement::MakeText(E,L+3,G.ToPaintGeometry(FVector2D(Width,12),FSlateLayoutTransform(At+Offset)),Text,Face,ESlateDrawEffect::None,FLinearColor(.025f,.03f,.04f,.95f));
            FSlateDrawElement::MakeText(E,L+4,G.ToPaintGeometry(FVector2D(Width,12),FSlateLayoutTransform(At)),Text,Face,ESlateDrawEffect::None,White);}
        if(Pointer.X>=P.X && Pointer.X<=P.X+Cell && Pointer.Y>=P.Y && Pointer.Y<=P.Y+Cell){Hover=I;HoverP=P;}
    }
    if(Hover!=INDEX_NONE){const FString Text=Description(Badges[Hover]);const float Width=FMath::Min(220.f,Text.Len()*6.f+16);const FVector2D P=HoverP+FVector2D(0,Side+10);Box(E,L+10,G,P,FVector2D(Width,22),Dark,4);FSlateDrawElement::MakeText(E,L+11,G.ToPaintGeometry(FVector2D(Width,22),FSlateLayoutTransform(P+FVector2D(7,3))),Text,FCoreStyle::GetDefaultFontStyle(TEXT("Bold"),10),ESlateDrawEffect::None,White);}
}
}

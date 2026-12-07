#include "PigstyWorld.h"
#include "Dom/JsonObject.h"

void APigstyGameMode::DamageSty(APigstyInvader* Source,float Amount,FName Style)
{
    if(!Sty || !Sty->Health->IsAlive() || Amount<=0 || !FMath::IsFinite(Amount))return;
    if(Recorder){auto O=MakeShared<FJsonObject>();O->SetNumberField(TEXT("requested"),Amount);O->SetNumberField(TEXT("actual"),FMath::Min(Amount,Sty->Health->Current));O->SetStringField(TEXT("style"),Style.ToString());O->SetNumberField(TEXT("enemy_kind"),Source ? int(Source->Kind) : -1);O->SetNumberField(TEXT("enemy_tier"),Source ? Source->Tier : 0);O->SetNumberField(TEXT("lane"),Source ? Source->Lane : -1);O->SetNumberField(TEXT("enemy"),Source ? Source->GetUniqueID() : 0);const FVector P=Source ? Source->GetActorLocation() : Sty->GetActorLocation();O->SetNumberField(TEXT("x"),P.X);O->SetNumberField(TEXT("y"),P.Y);Recorder->Detail(TEXT("core_hit"),0,O);}
    Sty->Health->ApplyDamage(Amount);
}

#include "PigstyTelemetry.h"
#include "PigstyWorld.h"
#include "PigstyPlayer.h"
#include "Engine/World.h"
#include "Dom/JsonObject.h"

void FPigstyCombatRecorder::Rejected(FName Action,const FString& Reason,FIntPoint Cell,APigstyDefense* Target)
{
    if(!Started || !Enabled)return;const double Now=Game->GetWorld()->GetTimeSeconds();
    const FString Key=Action.ToString()+Reason+Cell.ToString();if(const auto* Previous=LastRejected.Find(Key))if(Now-*Previous<1)return;LastRejected.Add(Key,Now);
    const TCHAR* Code=Reason.Contains(TEXT("closer")) ? TEXT("range") : Reason.Contains(TEXT("corn")) ? TEXT("corn") : Reason.Contains(TEXT("footprint")) ? TEXT("reserved") : Reason.Contains(TEXT("boundary")) ? TEXT("boundary") : Reason.Contains(TEXT("occupied")) || Reason.Contains(TEXT("pass")) ? TEXT("occupied") : Reason.Contains(TEXT("Unlock")) || Reason.Contains(TEXT("locked")) ? TEXT("unlock") : Reason.Contains(TEXT("ready")) ? TEXT("cooldown") : TEXT("rule");
    auto O=MakeShared<FJsonObject>();O->SetStringField(TEXT("action"),Action.ToString());O->SetStringField(TEXT("reason"),Code);O->SetStringField(TEXT("message"),Reason);O->SetNumberField(TEXT("cell_x"),Cell.X);O->SetNumberField(TEXT("cell_y"),Cell.Y);O->SetNumberField(TEXT("corn"),Game->State()->Corn);O->SetNumberField(TEXT("distance_m"),Game->Pig ? FVector::Dist2D(Game->Pig->GetActorLocation(),PigstyRules::CellToWorld(Cell,Game->Balance->CellSize))/100 : 0);Detail(TEXT("action_rejected"),Target ? Register(Target) : 0,O);
}

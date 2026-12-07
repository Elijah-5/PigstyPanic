#pragma once
#include "CoreMinimal.h"
#include "PigstyTypes.h"

class APigstyInvader;
class APigstyDefense;
class UPigstyHealth;

// Passive counters are disabled unless the isolated balance-audit fixture is running.
namespace PigstyAudit
{
    bool Enabled();
    bool VisualSupportTiming();
    void Damage(APigstyInvader* Target,float Requested,float Shield,float Life,EPigstyDamage Type,bool Periodic);
    void Healing(UPigstyHealth* Target,float Requested,float Restored);
    void DefenseDamage(UPigstyHealth* Target,float Lost);
    bool QueenCritical(APigstyDefense* Source);
    void Harvest(APigstyDefense* Source,int Amount);
}

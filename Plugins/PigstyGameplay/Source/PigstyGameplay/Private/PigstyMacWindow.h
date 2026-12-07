#pragma once
#include "CoreMinimal.h"
#if PLATFORM_MAC
class SWindow;
bool PigstyReadMacContentGeometry(void* Handle,FVector2D& Origin,FVector2D& Size);
void PigstySyncMacWindowGeometry(const TSharedPtr<SWindow>& Window);
#endif

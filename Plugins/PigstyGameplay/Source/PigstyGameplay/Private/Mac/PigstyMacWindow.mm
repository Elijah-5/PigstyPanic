#include "PigstyMacWindow.h"
#include "Mac/MacApplication.h"
#include "Mac/MacPlatformApplicationMisc.h"
#include "Widgets/SWindow.h"
#include "GenericPlatform/GenericWindow.h"
#import <Cocoa/Cocoa.h>

bool PigstyReadMacContentGeometry(void* Handle,FVector2D& Origin,FVector2D& Size)
{
    NSWindow* Window=static_cast<NSWindow*>(Handle);if(!Window)return false;
    NSView* View=[Window contentView];if(!View)return false;
    const NSRect Frame=[Window convertRectToScreen:[View convertRect:[View bounds] toView:nil]];
    const double Scale=FPlatformApplicationMisc::IsHighDPIModeEnabled() ? [Window backingScaleFactor] : 1;
    Origin=FMacApplication::ConvertCocoaPositionToSlate(Frame.origin.x,NSMaxY(Frame));
    Size=FVector2D(Frame.size.width*Scale,Frame.size.height*Scale);
    return Size.X>0 && Size.Y>0;
}

void PigstySyncMacWindowGeometry(const TSharedPtr<SWindow>& Window)
{
    if(GIsEditor || !Window.IsValid() || Window->GetWindowMode()==EWindowMode::Windowed || !Window->GetNativeWindow().IsValid())return;
    FVector2D Origin,Size;if(!PigstyReadMacContentGeometry(Window->GetNativeWindow()->GetOSWindowHandle(),Origin,Size))return;
    // UE 5.2's fullscreen resize notification substitutes the monitor's visible
    // frame origin. On notched Retina screens that differs from the content view.
    // Update Slate's coordinate origin, without moving or resizing the OS window.
    if(!Origin.Equals(Window->GetPositionInScreen(),.75)){
        Window->SetCachedScreenPosition(Origin);
        UE_LOG(LogTemp,Display,TEXT("PIGSTY_MAC_CONTENT_ORIGIN %s"),*Origin.ToString());
    }
}

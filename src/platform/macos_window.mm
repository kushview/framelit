#include "macos_window.hpp"

#import <AppKit/AppKit.h>
#import <ApplicationServices/ApplicationServices.h>
#import <AVFoundation/AVFoundation.h>
#import <CoreGraphics/CoreGraphics.h>

bool hasScreenRecordingPermission()
{
    return CGPreflightScreenCaptureAccess();
}

bool hasAccessibilityPermission()
{
    return AXIsProcessTrusted();
}

bool hasMicrophonePermission()
{
    return [AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio]
        == AVAuthorizationStatusAuthorized;
}

bool canPromptForMicrophone()
{
    return [AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio]
        == AVAuthorizationStatusNotDetermined;
}

bool requestScreenRecordingPermission()
{
    if (hasScreenRecordingPermission())
        return true;
    // Shows the "record your screen" prompt (first time only) and adds the app
    // to the Screen Recording list in System Settings. Returns before the user
    // answers; the grant normally takes effect after a relaunch.
    CGRequestScreenCaptureAccess();
    return false;
}

bool requestAccessibilityPermission()
{
    if (hasAccessibilityPermission())
        return true;
    // Passing kAXTrustedCheckOptionPrompt: true opens System Settings >
    // Privacy & Security > Accessibility so the user can add the app.
    NSDictionary* opts = @{ (__bridge id)kAXTrustedCheckOptionPrompt: @YES };
    AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)opts);
    return false;
}

bool requestMicrophonePermission()
{
    if (hasMicrophonePermission())
        return true;
    if (canPromptForMicrophone())
        [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL) {}];
    return false;
}

unsigned int cgWindowIdForNativeHandle(void* nativeWindowHandle)
{
    if (!nativeWindowHandle) return 0;
    NSView*   view = reinterpret_cast<NSView*>(nativeWindowHandle);
    NSWindow* win  = [view window];
    return win ? (unsigned int)[win windowNumber] : 0;
}

void excludeWindowFromScreenCapture(void* nativeWindowHandle)
{
    if (!nativeWindowHandle)
        return;

    NSView*   view   = reinterpret_cast<NSView*>(nativeWindowHandle);
    NSWindow* window = [view window];
    if (!window)
        return;

    // NSWindowSharingNone = 0 — the window content is excluded from all
    // screen-sharing and screen-recording APIs, including QScreenCapture
    // and the macOS screenshot capture pipeline.
    window.sharingType = NSWindowSharingNone;
}

void setWindowCaptureExcluded(void* nativeWindowHandle, bool excluded)
{
    if (!nativeWindowHandle)
        return;
    NSView*   view   = reinterpret_cast<NSView*>(nativeWindowHandle);
    NSWindow* window = [view window];
    if (!window)
        return;
    window.sharingType = excluded ? NSWindowSharingNone : NSWindowSharingReadOnly;
}

void setNSWindowLevel(void* nativeWindowHandle, int level)
{
    if (!nativeWindowHandle)
        return;
    NSView*   view   = reinterpret_cast<NSView*>(nativeWindowHandle);
    NSWindow* window = [view window];
    if (!window)
        return;
    window.level = level;
    // NSWindowCollectionBehaviorStationary prevents macOS from hiding the
    // window when another app activates, which is essential for the control bar.
    const bool stationary = (level > NSFloatingWindowLevel);
    NSWindowCollectionBehavior behavior = NSWindowCollectionBehaviorCanJoinAllSpaces
                                        | NSWindowCollectionBehaviorIgnoresCycle;
    if (stationary)
        behavior |= NSWindowCollectionBehaviorStationary;
    window.collectionBehavior = behavior;
    [window orderFrontRegardless];
}

void setWindowHidesOnDeactivate(void* nativeWindowHandle, bool hides)
{
    if (!nativeWindowHandle)
        return;
    NSView*   view   = reinterpret_cast<NSView*>(nativeWindowHandle);
    NSWindow* window = [view window];
    if (!window)
        return;
    if ([window isKindOfClass:[NSPanel class]])
        ((NSPanel*)window).hidesOnDeactivate = hides ? YES : NO;
}

void setWindowClickThrough(void* nativeWindowHandle, bool enabled)
{
    if (!nativeWindowHandle)
        return;
    NSView*   view   = reinterpret_cast<NSView*>(nativeWindowHandle);
    NSWindow* window = [view window];
    if (!window)
        return;
    window.ignoresMouseEvents = enabled ? YES : NO;
    if (enabled) {
        // NSStatusWindowLevel keeps us above all normal/floating windows.
        // NSWindowCollectionBehaviorStationary prevents macOS from hiding or
        // moving the window when another app activates — this is the key flag
        // that stops the window from disappearing on app switches.
        window.level = NSStatusWindowLevel;
        window.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces
                                  | NSWindowCollectionBehaviorStationary
                                  | NSWindowCollectionBehaviorIgnoresCycle;
        [window orderFrontRegardless];
    } else {
        // Restore normal floating behaviour.
        window.level = NSFloatingWindowLevel;
        window.collectionBehavior = NSWindowCollectionBehaviorCanJoinAllSpaces
                                  | NSWindowCollectionBehaviorIgnoresCycle;
    }
}

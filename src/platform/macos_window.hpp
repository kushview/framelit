#pragma once

// Excludes a window from being captured by screen-recording APIs.
// On macOS this sets NSWindow.sharingType = NSWindowSharingNone.
// On other platforms this is a no-op.
//
// Call once, deferred via QTimer::singleShot(0,...) from showEvent — the
// NSWindow handle is not valid until after the first paint cycle.
void excludeWindowFromScreenCapture(void* nativeWindowHandle);
void setWindowCaptureExcluded(void* nativeWindowHandle, bool excluded);

// Sets the NSWindowLevel. Use NSFloatingWindowLevel (3) normally and
// NSStatusWindowLevel (25) to stay above all apps while click-through is active.
void setNSWindowLevel(void* nativeWindowHandle, int level);

// Prevents an NSPanel (Qt::Tool window) from auto-hiding when the app deactivates.
// Call this once after the window is shown.
void setWindowHidesOnDeactivate(void* nativeWindowHandle, bool hides);

// Permission status — never prompts. Safe to call any time on the main thread.
// Note: screen recording usually only reads as granted after a relaunch.
bool hasScreenRecordingPermission();
bool hasAccessibilityPermission();
bool hasMicrophonePermission();

// True while the microphone prompt has never been answered, i.e. requesting
// will show the system dialog. False once granted or denied.
bool canPromptForMicrophone();

// Permission requests — only call these from an explicit user action (the
// Permissions dialog), one at a time: macOS shows a single TCC dialog at once.
// Each returns true if the permission is already granted.

// Shows the screen recording consent prompt. macOS only shows it the first
// time; after that the user must enable the app in System Settings.
bool requestScreenRecordingPermission();

// Shows the Accessibility prompt, which offers to open System Settings
// (required for CGEventTap global hotkeys).
bool requestAccessibilityPermission();

// Shows the microphone prompt if it has never been answered.
bool requestMicrophonePermission();

// Returns the CGWindowID (window server ID) for a native macOS window handle.
// nativeWindowHandle is QWidget::winId() cast to void* — i.e. an NSView*.
// Must be called on the main thread.
unsigned int cgWindowIdForNativeHandle(void* nativeWindowHandle);

// Makes the window ignore all mouse events (click-through) when enabled is true,
// or restores normal hit-testing when false.
// Uses NSWindow.ignoresMouseEvents — unlike WA_TransparentForMouseEvents this
// is enforced at the window server level, so clicks pass through to whatever
// is behind the window regardless of Qt's own event filtering.
void setWindowClickThrough(void* nativeWindowHandle, bool enabled);

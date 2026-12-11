#pragma once

#include "../appcontroller.hpp"

#include <QObject>

class QAction;
class QActionGroup;

namespace sc {

// Central action registry — owns every QAction in the application.
//
// Insert the same QAction* into any number of menus or toolbars.
// Qt propagates setEnabled / setChecked / setText to all of them
// automatically, so no per-surface sync loop is ever needed.
//
// Usage pattern:
//   1. AppController creates Actions and connects its signals to slots.
//   2. AppController calls sync() after any state or settings change.
//   3. UI surfaces (SystemTray, future toolbars) receive Actions* in
//      their constructor and add the shared pointers to their menus.
class Actions : public QObject {
    Q_OBJECT

public:
    explicit Actions(QObject* parent = nullptr);

    // Push current application state into all actions in one call.
    // Qt propagates the property changes to every menu/toolbar that holds them.
    void sync(AppState state,
              const RecordingSettings& settings,
              bool hasPreviewMedia,
              bool followEnabled,
              bool uiVisible);

    // ---------------------------------------------------------------------------
    // Shared action pointers — add to any menu or toolbar directly.
    // ---------------------------------------------------------------------------

    // Recording lifecycle
    QAction* record      = nullptr;   // start a recording
    QAction* pauseResume = nullptr;   // context-sensitive: "Pause" or "Resume"
    QAction* stop        = nullptr;   // stop and encode

    // Output format — mutually exclusive (backed by QActionGroup)
    QAction* formatGif   = nullptr;   // checkable
    QAction* formatMp4   = nullptr;   // checkable

    // Toggle settings — checkable
    QAction* audio       = nullptr;   // mic audio capture
    QAction* hiDpi       = nullptr;   // 2× output resolution
    QAction* followMouse = nullptr;   // pan capture region after cursor

    // One-shot actions
    QAction* snapAspect  = nullptr;   // snap region to nearest 16:9 / 9:16
    QAction* openPreview = nullptr;   // open preview/edit window
    QAction* openOutputDir = nullptr; // open the configured output directory
    QAction* preferences = nullptr;   // open the Preferences dialog
    QAction* permissions = nullptr;   // open the Permissions dialog (macOS only; hidden elsewhere)
    QAction* showHide    = nullptr;   // toggle capture UI window visibility
    QAction* quit        = nullptr;   // quit the application

signals:
    void recordRequested();
    void pauseResumeRequested();
    void stopRequested();
    void toggleUiRequested();
    void formatChangeRequested(sc::OutputFormat format);
    void audioChangeRequested(bool on);
    void hiDpiChangeRequested(bool on);
    void followMouseChangeRequested(bool on);
    void snapAspectRequested();
    void openPreviewRequested();
    void openOutputDirRequested();
    void preferencesRequested();
    void permissionsRequested();
    void quitRequested();

private:
    QActionGroup* m_formatGroup = nullptr;
};

} // namespace sc

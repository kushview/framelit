#pragma once

#include <QFileInfo>
#include <QObject>
#include <QPointer>
#include <QRect>
#include <QScreen>
#include <QSettings>
#include <QSize>
#include <QStandardPaths>
#include <QString>
#include <QTimer>

#ifdef Q_OS_MACOS
#include "globalhotkeys.hpp"
#include "ui/permissionsdialog.hpp"
#endif

// Forward-declare Qt class outside namespace sc to avoid sc::QThread ambiguity
class QThread;

namespace sc {

// ---------------------------------------------------------------------------
// Core types
// ---------------------------------------------------------------------------

enum class AppState {
  Idle,
  Recording,
  Paused,
  Processing,
  Preview
};

enum class OutputFormat { Gif, Mp4, WebM };
enum class QualityPreset { Low, Medium, High };

struct CaptureRegion {
  QScreen *screen = nullptr;
  QRect rect;

  QString dimensionsString() const {
    return QString("%1×%2").arg(rect.width()).arg(rect.height());
  }

  bool isValid() const { return screen != nullptr && !rect.isEmpty(); }

  // Returns a new CaptureRegion whose rect is fully contained within
  // screenBounds. If rect is larger than bounds it is shrunk to fit.
  // The screen pointer is preserved.
  CaptureRegion clampedTo(const QRect &screenBounds) const {
    int w = qMin(rect.width(), screenBounds.width());
    int h = qMin(rect.height(), screenBounds.height());
    // Use x()+width() not right() — QRect::right() is left+width-1 (off-by-one)
    int x = qBound(screenBounds.x(), rect.left(),
                   screenBounds.x() + screenBounds.width() - w);
    int y = qBound(screenBounds.y(), rect.top(),
                   screenBounds.y() + screenBounds.height() - h);
    return CaptureRegion{screen, QRect(x, y, w, h)};
  }
};

struct RecordingSettings {
  int fps = 30;
  OutputFormat format = OutputFormat::Gif;
  QualityPreset quality = QualityPreset::Medium;
  QualityPreset gifQuality = QualityPreset::Medium;
  bool captureAudio = false; // mic audio muxed into MP4; no effect on GIF
  bool hiDpi = false; // 2× output resolution — multiplies outputSize by 2
  bool letterbox =
      true; // letterbox/pillarbox to preserve aspect; false = stretch to fill
  bool demoMode =
      false; // when true, app windows are visible to external screen recorders
  QSize outputSize = {800, 450}; // base output size; doubled when hiDpi is on
  QSize gifOutputSize = {800, 450}; // GIF-only output size; doubled when hiDpi is on
  bool gifUseFrameSize = false;     // GIF-only: encode at current frame size
  QString audioDeviceId;         // empty = system default (input)
  QString audioOutputDeviceId;   // empty = system default (output)
  QString outputDir;
  int growStep = 10; // px added/removed per grow/shrink hotkey press

  // Populate from QSettings. Any key not present keeps its default value.
  static RecordingSettings load(QSettings &qs) {
    RecordingSettings s;
    s.fps = qs.value("fps", s.fps).toInt();
    s.format = static_cast<OutputFormat>(
        qs.value("format", static_cast<int>(s.format)).toInt());
    s.quality = static_cast<QualityPreset>(
        qs.value("quality", static_cast<int>(s.quality)).toInt());
    s.gifQuality = static_cast<QualityPreset>(
      qs.value("gifQuality", static_cast<int>(s.gifQuality)).toInt());
    s.captureAudio = qs.value("captureAudio", s.captureAudio).toBool();
    s.hiDpi = qs.value("hiDpi", s.hiDpi).toBool();
    s.outputSize =
        QSize(qs.value("outputSizeW", s.outputSize.width()).toInt(),
              qs.value("outputSizeH", s.outputSize.height()).toInt());
    s.gifOutputSize = QSize(qs.value("gifOutputSizeW", s.outputSize.width()).toInt(),
                qs.value("gifOutputSizeH", s.outputSize.height()).toInt());
    s.gifUseFrameSize = qs.value("gifUseFrameSize", s.gifUseFrameSize).toBool();
    s.audioDeviceId = qs.value("audioDeviceId", s.audioDeviceId).toString();
    s.audioOutputDeviceId =
        qs.value("audioOutputDeviceId", s.audioOutputDeviceId).toString();
    s.letterbox = qs.value("letterbox", s.letterbox).toBool();
    s.demoMode = qs.value("demoMode", s.demoMode).toBool();
    s.outputDir = qs.value("outputDir", QStandardPaths::writableLocation(
                                            QStandardPaths::MoviesLocation))
                      .toString();
    // Fall back to Movies if the stored dir is gone or unwritable (deleted,
    // unmounted, permissions changed) — not only when the key is absent.
    // Otherwise recording fails later with a cryptic encoder error.
    {
      const QFileInfo info(s.outputDir);
      if (s.outputDir.isEmpty() || !info.isDir() || !info.isWritable())
        s.outputDir = QStandardPaths::writableLocation(
            QStandardPaths::MoviesLocation);
    }
    s.growStep = qs.value("growStep", s.growStep).toInt();
    return s;
  }

  void save(QSettings &qs) const {
    qs.setValue("fps", fps);
    qs.setValue("format", static_cast<int>(format));
    qs.setValue("quality", static_cast<int>(quality));
    qs.setValue("gifQuality", static_cast<int>(gifQuality));
    qs.setValue("captureAudio", captureAudio);
    qs.setValue("hiDpi", hiDpi);
    qs.setValue("outputSizeW", outputSize.width());
    qs.setValue("outputSizeH", outputSize.height());
    qs.setValue("gifOutputSizeW", gifOutputSize.width());
    qs.setValue("gifOutputSizeH", gifOutputSize.height());
    qs.setValue("gifUseFrameSize", gifUseFrameSize);
    qs.setValue("audioDeviceId", audioDeviceId);
    qs.setValue("audioOutputDeviceId", audioOutputDeviceId);
    qs.setValue("letterbox", letterbox);
    qs.setValue("demoMode", demoMode);
    qs.setValue("outputDir", outputDir);
    qs.setValue("growStep", growStep);
  }
};

// ---------------------------------------------------------------------------
// AppController
// ---------------------------------------------------------------------------

class CaptureWindow;
class CenterHandle;
class CloseButton;
class ControlBar;
class EditWindow;
class MainMenu;
class WorkerManager;
class SystemTray;
class Actions;

class AppController : public QObject {
  Q_OBJECT

public:
  explicit AppController(QObject *parent = nullptr);
  ~AppController() override;

  void start();

  AppState state() const { return m_state; }
  const CaptureRegion &captureRegion() const { return m_region; }
  const RecordingSettings &settings() const { return m_settings; }

public slots:
  void onStartRequested();
  void onStopRequested();
  void onPauseRequested();
  void onResumeRequested();
  void onRegionChanged(const QRect &rect);
  void onProgressUpdated(qint64 elapsedMs);
  void onCaptureError(const QString &message);
  void onEncodingProgress(float fraction);
  void onEncodingFinished(const QString &filePath);
  void onEncodingFailed(const QString &reason);
  void onFormatChangeRequested(sc::OutputFormat format);
  void onAudioChangeRequested(bool captureAudio);
  void onHiDpiChangeRequested(bool hiDpi);
  void onDemoModeChangeRequested(bool on);
  void onAudioDeviceChangeRequested(const QString &deviceId);
  void onAudioOutputDeviceChangeRequested(const QString &deviceId);
  void onOutputDirChangeRequested(const QString &dir);
  void onGifOutputSizeChangeRequested(QSize size);
  void onGifUseFrameSizeChangeRequested(bool on);
  void onOutputSizeChangeRequested(QSize size);
  void onQualityChangeRequested(QualityPreset quality);
  void onGifQualityChangeRequested(QualityPreset quality);
  void onGrowStepChangeRequested(int step);
  void onFollowMouseChangeRequested(bool enabled);
  void onFollowMouseToggleRequested();
  void onLetterboxChangeRequested(bool letterbox);
  void onRecordToggleRequested();
  void onFollowMouseTick();
  void onSnapAspectRequested();
  void onPreferencesRequested();
  void onOpenOutputDirRequested();
  void onGrowRequested();
  void onShrinkRequested();
  void onScreenshotRequested();
  void onPreviewClosed();
  void onOpenPreviewRequested();
  void onPreviewToggleRequested(bool show);

signals:
  void stateChanged(sc::AppState newState);
  void regionChanged(const sc::CaptureRegion &region);
  // Relayed from the worker; control bar uses this to update its timer label.
  void recordingProgress(qint64 elapsedMs);

private:
  void setState(AppState s);
  void loadSettings();
  void saveSettings();
  void applyDemoMode();
  void applySettingsToUI();
  void applyResizeDelta(int delta);
  // GIF with a fixed output size: the region keeps the preset's shape so the
  // GIF is never letterboxed or stretched. 0 = no lock.
  double lockedRegionAspect() const;
  QRect withLockedAspect(QRect rect, const QRect &bounds) const;
  void reapplyRegionAspect();
  void updateFollowTimer(); // start/stop m_followTimer based on state + flag
  void syncCenterHandleVisibility();
  void centerCaptureRegionAroundCursor();
  void setUiVisible(bool visible);
  void toggleUiVisible();
  void syncActions();           // calls m_actions->sync() with current state
  void openPreferencesDialog(); // create, connect, and exec PreferencesDialog

  AppState m_state = AppState::Idle;
  CaptureRegion m_region;
  RecordingSettings m_settings;

  double m_resizeAspect = 0.0; // latched on first hotkey resize; 0 = unset
  bool m_applyingResize =
      false; // true while applyResizeDelta is calling onRegionChanged
  bool m_followMouse = false; // follow-mouse pan mode
  bool m_previewVisible = false; // canonical preview visibility for UI sync

  CaptureWindow *m_captureWindow = nullptr;
  CenterHandle *m_centerHandle = nullptr;
  CloseButton *m_closeButton = nullptr;
  ControlBar *m_controlBar = nullptr;
  EditWindow *m_editWindow = nullptr;
  MainMenu *m_mainMenu = nullptr;
  WorkerManager *m_workerManager = nullptr; // owns recording worker + strategy
  QTimer *m_followTimer = nullptr;
  SystemTray *m_tray = nullptr;
  Actions *m_actions = nullptr;
  QString m_lastOutputPath;

#ifdef Q_OS_MACOS
  // Permissions — nothing prompts at launch; the user grants each one from
  // PermissionsDialog. Status is re-checked whenever the app becomes active.
  void refreshPermissions();     // install hotkeys if newly trusted; sync dialog
  void showPermissionsDialog();
  void grantPermission(Permission permission);
  void relaunch();
  void installHotkeys();

  GlobalHotkeys *m_hotkeyManager = nullptr; // created once Accessibility is granted
  QPointer<PermissionsDialog> m_permissionsDialog;
#endif
};

} // namespace sc

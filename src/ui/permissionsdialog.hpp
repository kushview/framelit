#pragma once

#include <QDialog>

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace sc {

enum class Permission { ScreenRecording, Accessibility, Microphone };

// Snapshot pushed into PermissionsDialog::sync() by AppController.
struct PermissionStatus {
    bool screenRecording = false;
    bool accessibility   = false;
    bool microphone      = false;
    // Screen recording was requested before but is not yet granted: the grant
    // may already be enabled in System Settings and just need a relaunch.
    bool screenRecordingRequested = false;
};

// Lists each macOS permission with its status, why Framelit needs it, and a
// Grant button. Holds no permission logic: it emits intent signals and shows
// whatever state the controller pushes via sync().
class PermissionsDialog : public QDialog {
    Q_OBJECT

public:
    explicit PermissionsDialog(QWidget* parent = nullptr);

    void sync(const PermissionStatus& status);

signals:
    void grantRequested(sc::Permission permission);
    void relaunchRequested();

private:
    struct Row {
        QLabel*      status = nullptr;
        QPushButton* grant  = nullptr;
    };

    Row addRow(QVBoxLayout* layout, Permission permission,
               const QString& title, const QString& description);
    static void syncRow(const Row& row, bool granted);

    Row m_screenRecording;
    Row m_accessibility;
    Row m_microphone;
    QLabel*      m_relaunchHint = nullptr;
    QPushButton* m_relaunch     = nullptr;
};

} // namespace sc

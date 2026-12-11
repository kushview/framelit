#include "permissionsdialog.hpp"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace sc {

PermissionsDialog::PermissionsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("Framelit - Permissions"));
    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);

    auto* vlay = new QVBoxLayout(this);
    vlay->setSpacing(14);

    auto* intro = new QLabel(
        QStringLiteral("Framelit needs Screen Recording to capture. "
                       "The others are optional."), this);
    intro->setWordWrap(true);
    vlay->addWidget(intro);

    m_screenRecording = addRow(vlay, Permission::ScreenRecording,
        QStringLiteral("Screen Recording"),
        QStringLiteral("Required. Lets Framelit capture the region you select."));
    m_accessibility = addRow(vlay, Permission::Accessibility,
        QStringLiteral("Accessibility"),
        QStringLiteral("Optional. Enables global hotkeys (Cmd+Shift+= / - / F)."));
    m_microphone = addRow(vlay, Permission::Microphone,
        QStringLiteral("Microphone"),
        QStringLiteral("Optional. Records mic audio into MP4 when Mic is on."));

    m_relaunchHint = new QLabel(
        QStringLiteral("Enabled Framelit under Screen Recording in System Settings? "
                       "macOS applies it after a relaunch."), this);
    m_relaunchHint->setWordWrap(true);
    m_relaunch = new QPushButton(QStringLiteral("Relaunch Framelit"), this);
    connect(m_relaunch, &QPushButton::clicked, this, &PermissionsDialog::relaunchRequested);
    vlay->addWidget(m_relaunchHint);
    vlay->addWidget(m_relaunch, 0, Qt::AlignLeft);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    vlay->addWidget(buttons);

    setMinimumWidth(420);
}

PermissionsDialog::Row PermissionsDialog::addRow(QVBoxLayout* layout, Permission permission,
                                                 const QString& title, const QString& description)
{
    auto* row  = new QWidget(this);
    auto* hlay = new QHBoxLayout(row);
    hlay->setContentsMargins(0, 0, 0, 0);
    hlay->setSpacing(10);

    auto* text = new QLabel(QStringLiteral("<b>%1</b><br>%2").arg(title, description), row);
    text->setWordWrap(true);

    Row r;
    r.status = new QLabel(row);
    r.status->setFixedWidth(90);
    r.grant = new QPushButton(QStringLiteral("Grant…"), row);
    connect(r.grant, &QPushButton::clicked, this,
            [this, permission]() { emit grantRequested(permission); });

    hlay->addWidget(text, 1);
    hlay->addWidget(r.status);
    hlay->addWidget(r.grant);
    layout->addWidget(row);
    return r;
}

void PermissionsDialog::syncRow(const Row& row, bool granted)
{
    // Green dot when granted, slate (the idle border color) when missing.
    row.status->setText(granted
        ? QStringLiteral("<span style='color:#22C55E'>●</span> Granted")
        : QStringLiteral("<span style='color:#94A3B8'>●</span> Not granted"));
    row.grant->setVisible(!granted);
}

void PermissionsDialog::sync(const PermissionStatus& status)
{
    syncRow(m_screenRecording, status.screenRecording);
    syncRow(m_accessibility,   status.accessibility);
    syncRow(m_microphone,      status.microphone);

    const bool showRelaunch = !status.screenRecording && status.screenRecordingRequested;
    m_relaunchHint->setVisible(showRelaunch);
    m_relaunch->setVisible(showRelaunch);
}

} // namespace sc

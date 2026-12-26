// SPDX-License-Identifier: GPL-3.0-only
#include "LaunchScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <limits>

#include "Application.h"
#include "BaseInstance.h"
#include "icons/IconList.h"
#include "launch/LaunchTask.h"
#include "launch/LogModel.h"
#include "settings/SettingsObject.h"
#include "ui/widgets/LoadingIndicator.h"
#include "ui/widgets/WavyProgressBar.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
// never leave the screen stuck if the game gives no sign of its window
constexpr qint64 kGiveUpMs = 180000;

QString launchText(const char* source, const char* spanish)
{
    if (APPLICATION->settings()->get("Language").toString().startsWith("es", Qt::CaseInsensitive))
        return QString::fromUtf8(spanish);
    return QCoreApplication::translate("LaunchScreen", source);
}

#ifdef Q_OS_WIN
struct WindowSearch {
    DWORD pid;
    bool found;
};

BOOL CALLBACK findGameWindow(HWND window, LPARAM param)
{
    auto* search = reinterpret_cast<WindowSearch*>(param);
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    RECT area{};
    if (pid == search->pid && IsWindowVisible(window) && !GetWindow(window, GW_OWNER) && GetWindowRect(window, &area) &&
        area.right - area.left > 200) {
        search->found = true;
        return FALSE;
    }
    return TRUE;
}
#endif

// log lines that Minecraft only prints once its window is up
bool saysGameIsOpen(const QString& line)
{
    if (line.contains("Sound engine started") || line.contains("OpenAL initialized"))
        return true;
#ifndef Q_OS_WIN
    // on Windows the window itself is detected, which is more accurate than these
    if (line.contains("Backend library: LWJGL") || line.contains("LWJGL Version: "))
        return true;
#endif
    return false;
}
}  // namespace

LaunchScreen::LaunchScreen(const QString& instanceName, LaunchTask* launcher, QWidget* parent) : QDialog(parent), m_launcher(launcher)
{
    setWindowTitle(launchText("Starting Minecraft", "Iniciando Minecraft"));
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setAttribute(Qt::WA_QuitOnClose, false);
    setMinimumWidth(500);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 20);
    layout->setSpacing(10);

    auto* indicator = new LoadingIndicator(this);
    indicator->setFixedSize(112, 112);
    if (launcher && launcher->instance()) {
        indicator->setIcon(APPLICATION->icons()->getIcon(launcher->instance()->iconKey()));
    }
    layout->addWidget(indicator, 0, Qt::AlignHCenter);

    auto* name = new QLabel(instanceName, this);
    name->setTextFormat(Qt::PlainText);
    name->setAlignment(Qt::AlignCenter);
    name->setWordWrap(true);
    layout->addWidget(name);

    m_status = new QLabel(this);
    m_status->setObjectName("globalStatusLabel");
    m_status->setAlignment(Qt::AlignCenter);
    QFont big = m_status->font();
    big.setPointSizeF(big.pointSizeF() * 1.6);
    big.setBold(true);
    m_status->setFont(big);
    layout->addWidget(m_status);

    m_bar = new WavyProgressBar(this);
    m_bar->setObjectName("globalProgressBar");
    m_bar->setTextVisible(false);
    m_bar->setMinimumHeight(24);
    layout->addWidget(m_bar);

    m_details = new QLabel(this);
    m_details->setTextFormat(Qt::PlainText);
    m_details->setAlignment(Qt::AlignCenter);
    m_details->setWordWrap(true);
    m_details->setMinimumHeight(fontMetrics().height() * 2);
    layout->addWidget(m_details);

    auto* steps = new QHBoxLayout;
    for (auto& label : m_phases) {
        label = new QLabel(this);
        label->setAlignment(Qt::AlignCenter);
        steps->addWidget(label);
    }
    layout->addLayout(steps);

    auto* buttons = new QHBoxLayout;
    auto* hideButton = new QPushButton(launchText("Hide", "Ocultar"), this);
    m_cancel = new QPushButton(launchText("Cancel", "Cancelar"), this);
    hideButton->setAutoDefault(false);
    m_cancel->setAutoDefault(false);
    buttons->addStretch();
    buttons->addWidget(hideButton);
    buttons->addWidget(m_cancel);
    layout->addLayout(buttons);
    connect(hideButton, &QPushButton::clicked, this, &QWidget::hide);
    connect(m_cancel, &QPushButton::clicked, this, &LaunchScreen::cancelRequested);

    setPhase(0, launchText("Preparing files", "Preparando archivos"));

    connect(launcher, &LaunchTask::stepStarted, this, &LaunchScreen::watch);
    connect(launcher, &LaunchTask::readyForLaunch, this, &LaunchScreen::waitForGame);
    connect(launcher, &Task::finished, this, [this] { finish(false); });

    connect(&m_poll, &QTimer::timeout, this, &LaunchScreen::checkGame);
    m_poll.start(400);
}

void LaunchScreen::watch(Task* step)
{
    for (const auto& connection : m_stepConnections)
        disconnect(connection);
    m_stepConnections.clear();
    m_step = step;
    if (m_done)
        return;

    const QString type = step->metaObject()->className();
    if (type == "AutoInstallJava" || type == "CheckJava" || type == "VerifyJavaInstall")
        setPhase(1, launchText("Loading Java", "Cargando Java"));
    else if (type == "ModMinecraftJar" || type == "ScanModFolders")
        setPhase(2, launchText("Loading mods", "Cargando mods"));
    else if (type == "ExtractNatives" || type == "ReconstructAssets")
        setPhase(2, launchText("Loading resources", "Cargando recursos"));
    else if (type == "LauncherPartLaunch")
        setPhase(3, launchText("Starting Minecraft", "Iniciando Minecraft"));
    else if (type == "TaskStepWrapper")
        m_status->setText(launchText("Checking game files", "Comprobando archivos del juego"));

    m_bar->setRange(0, 0);
    m_details->clear();

    m_stepConnections << connect(step, &Task::status, this, [this](const QString& text) { m_details->setText(text); });
    m_stepConnections << connect(step, &Task::details, this, [this](const QString& text) { m_details->setText(text); });
    m_stepConnections << connect(step, &Task::progress, this, [this](qint64 current, qint64 total) {
        if (total <= 0 || current <= 0) {
            m_bar->setRange(0, 0);
            return;
        }
        // byte counts may not fit in an int
        constexpr int steps = 10000;
        m_bar->setRange(0, steps);
        m_bar->setValue(static_cast<int>(steps * qBound(0.0, double(current) / double(total), 1.0)));
    });
    m_stepConnections << connect(step, &Task::stepProgress, this, [this](const TaskStepProgress& progress) {
        if (!progress.status.isEmpty())
            m_details->setText(progress.status);
    });
}

void LaunchScreen::setPhase(int phase, const QString& title)
{
    // later library or asset checks must not move the steps backwards
    m_phase = qMax(m_phase, phase);
    m_status->setText(title);
    const QString names[] = { launchText("Files", "Archivos"), "Java", "Mods", "Minecraft" };
    for (int i = 0; i < 4; ++i) {
        const QString mark = i < m_phase ? QStringLiteral("✓ ") : (i == m_phase ? QStringLiteral("● ") : QStringLiteral("○ "));
        m_phases[i]->setText(mark + names[i]);
        m_phases[i]->setEnabled(i <= m_phase);
    }
}

void LaunchScreen::waitForGame()
{
    if (m_done || !m_launcher || m_waiting.isValid())
        return;
    // a profiler pauses here before the game process exists
    if (m_launcher->pid() <= 0)
        return;
    m_waiting.start();
    setPhase(3, launchText("Opening Minecraft…", "Abriendo Minecraft…"));
    m_bar->setRange(0, 0);
    m_details->setText(launchText("Waiting for the game window", "Esperando la ventana del juego"));

    auto model = m_launcher->getLogModel();
    connect(model.get(), &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex&, int first, int last) {
        if (m_done || !m_launcher)
            return;
        auto log = m_launcher->getLogModel();
        for (int row = first; row <= last; ++row) {
            if (saysGameIsOpen(log->index(row, 0).data().toString())) {
                finish(true);
                return;
            }
        }
    });
}

void LaunchScreen::checkGame()
{
    if (!m_launcher) {
        finish(false);
        return;
    }
    if (!m_waiting.isValid()) {
        m_cancel->setEnabled(m_launcher->canAbort());
        return;
    }
    m_cancel->setEnabled(true);
#ifdef Q_OS_WIN
    WindowSearch search{ static_cast<DWORD>(m_launcher->pid()), false };
    EnumWindows(findGameWindow, reinterpret_cast<LPARAM>(&search));
    if (search.found) {
        finish(true);
        return;
    }
#endif
    if (m_waiting.elapsed() > kGiveUpMs)
        finish(true);
}

void LaunchScreen::finish(bool opened)
{
    if (m_done)
        return;
    m_done = true;
    m_poll.stop();
    hide();
    if (opened)
        emit gameOpened();
}

void LaunchScreen::reject()
{
    // Esc only hides the screen, the launch goes on
    hide();
}

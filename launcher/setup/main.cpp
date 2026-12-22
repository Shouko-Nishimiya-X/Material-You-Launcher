// SPDX-License-Identifier: GPL-3.0-only
// Material 3 Expressive front end of the Windows installer. The files are copied by the silent NSIS installer.
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QWidget>
#include <QtMath>

class SetupWindow : public QWidget {
   public:
    // args: inner installer, common name, display name, executable name
    explicit SetupWindow(const QStringList& args) : m_inner(args[0]), m_common(args[1]), m_display(args[2]), m_exe(args[3])
    {
        setWindowTitle(tr_("Instalar %1", "Install %1").arg(m_display));
        setWindowIcon(QIcon(":/setup/icon.png"));
        setFixedSize(540, 360);
        setMouseTracking(true);
        const QSettings personalize("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                                    QSettings::NativeFormat);
        m_light = personalize.value("AppsUseLightTheme", 0).toInt() == 1;
        const QSettings previous("HKEY_CURRENT_USER\\Software\\" + m_common, QSettings::NativeFormat);
        m_dir = previous.value("InstallDir").toString();
        if (m_dir.isEmpty())
            m_dir = QDir::toNativeSeparators(qEnvironmentVariable("LOCALAPPDATA") + "/Programs/" + m_common);
        connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            finish(status == QProcess::NormalExit && code == 0);
        });
        connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
                finish(false);
        });
        m_clock.start();
        auto* frame = new QTimer(this);
        connect(frame, &QTimer::timeout, this, [this] { update(); });
        frame->start(16);
    }

   protected:
    enum Step { Welcome, Options, Installing, Done, Failed };
    enum Hit { None, Theme, Back, Next, StartMenu, Desktop, Folder };

    void closeEvent(QCloseEvent* event) override
    {
        if (m_step == Installing)
            event->ignore();  // never leave a half copied installation
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        m_hover = hit(event->position());
        setCursor(m_hover == None ? Qt::ArrowCursor : Qt::PointingHandCursor);
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if (event->button() != Qt::LeftButton)
            return;
        switch (hit(event->position())) {
            case Theme:
                m_light = !m_light;
                break;
            case Back:
                go(Welcome);
                break;
            case StartMenu:
                m_startMenu = !m_startMenu;
                break;
            case Desktop:
                m_desktop = !m_desktop;
                break;
            case Folder: {
                const QString chosen = QFileDialog::getExistingDirectory(this, tr_("Carpeta de instalación", "Install folder"), m_dir);
                if (!chosen.isEmpty()) {
                    // keep a folder of our own, the uninstaller deletes subfolders
                    const bool own = QDir(chosen).dirName() == m_common;
                    m_dir = QDir::toNativeSeparators(own ? chosen : chosen + "/" + m_common);
                }
                break;
            }
            case Next:
                next();
                break;
            default:
                break;
        }
    }

    void paintEvent(QPaintEvent*) override
    {
        const QColor bg(m_light ? "#fef7ff" : "#141218"), side(m_light ? "#eaddff" : "#211f26"), ink(m_light ? "#1d1b20" : "#e6e0e9"),
            tonal(m_light ? "#e8def8" : "#36343b"), accent(m_light ? "#6750a4" : "#d0bcff"), onAccent(m_light ? "#ffffff" : "#381e72");
        const double time = m_clock.elapsed() / 1000.0;
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        p.fillRect(rect(), bg);
        p.fillRect(QRect(0, 0, 168, height()), side);

        // shape that turns and morphs between Material figures
        const int lobes[] = { 9, 4, 6, 12 };
        const double phase = std::fmod(time / 2.0, 4.0);
        const int from = int(phase);
        const double mix = 0.5 - 0.5 * qCos(M_PI * (phase - from));
        QPolygonF shape;
        for (int i = 0; i < 120; ++i) {
            const double a = 2 * M_PI * i / 120;
            const double r = 66 * (1 + 0.12 * ((1 - mix) * qCos(lobes[from] * a) + mix * qCos(lobes[(from + 1) % 4] * a))) / 1.12;
            shape << QPointF(84 + r * qCos(a + time * 0.3), 180 + r * qSin(a + time * 0.3));
        }
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#d0bcff"));
        p.drawPolygon(shape);
        p.drawPixmap(QRect(46, 142, 76, 76), QPixmap(":/setup/icon.png"));

        const auto text = [&](const QRectF& r, const QString& value, int size, const QColor& color, int flags, bool bold = false) {
            QFont f = font();
            f.setPixelSize(size);
            f.setBold(bold);
            p.setFont(f);
            p.setPen(color);
            p.drawText(r, flags, value);
        };
        // hovered buttons rise and cast a shadow
        const auto button = [&](Hit id, const QString& label, const QColor& fill, const QColor& color, double radius) {
            QRectF r = area(id);
            p.setPen(Qt::NoPen);
            if (m_hover == id) {
                p.setBrush(QColor(0, 0, 0, 70));
                p.drawRoundedRect(r.translated(0, 2), radius, radius);
                r.translate(0, -2);
            }
            p.setBrush(fill);
            p.drawRoundedRect(r, radius, radius);
            text(r, label, 14, color, Qt::AlignCenter, true);
        };

        button(Theme, m_light ? tr_("Modo oscuro", "Dark mode") : tr_("Modo claro", "Light mode"), tonal, ink, 17);

        const double enter = qMin(1.0, (m_clock.elapsed() - m_since) / 320.0);
        const double eased = 1 - qPow(1 - enter, 3);
        p.save();
        p.setOpacity(eased);
        p.translate(0, 16 * (1 - eased));
        const QString titles[] = { tr_("Te damos la bienvenida", "Welcome"), tr_("Opciones", "Options"),
                                   tr_("Instalando…", "Installing…"), tr_("Todo listo", "All set"),
                                   tr_("No se pudo instalar", "Installation failed") };
        text({ 188, 62, 336, 34 }, titles[m_step], 22, ink, Qt::AlignLeft | Qt::AlignVCenter, true);
        const QRectF body(188, 106, 332, 80);
        const int wrap = Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop;
        if (m_step == Welcome)
            text(body, tr_("Vamos a instalar %1 en tu equipo.", "Let’s install %1 on your computer.").arg(m_display), 14, ink, wrap);
        else if (m_step == Done)
            text(body, tr_("Ya puedes abrir el launcher y jugar.", "You can now open the launcher and play."), 14, ink, wrap);
        else if (m_step == Failed)
            text(body, tr_("Cierra el launcher si está abierto y vuelve a intentarlo.", "Close the launcher and try again."), 14, ink, wrap);
        else if (m_step == Options) {
            const auto option = [&](Hit id, const QString& label, bool on) {
                button(id, {}, tonal, ink, on ? 20 : 12);
                const QRectF r = area(id).translated(0, m_hover == id ? -2 : 0);
                text(r.adjusted(16, 0, -60, 0), label, 14, ink, Qt::AlignLeft | Qt::AlignVCenter);
                p.setPen(Qt::NoPen);
                p.setBrush(on ? accent : bg);
                p.drawRoundedRect(QRectF(r.right() - 54, r.center().y() - 11, 40, 22), 11, 11);
                p.setBrush(on ? onAccent : ink);
                p.drawEllipse(QPointF(r.right() - (on ? 25 : 43), r.center().y()), 8, 8);
            };
            option(StartMenu, tr_("Acceso en el menú Inicio", "Start menu shortcut"), m_startMenu);
            option(Desktop, tr_("Acceso en el escritorio", "Desktop shortcut"), m_desktop);
            button(Folder, {}, tonal, ink, 12);
            const QRectF r = area(Folder).translated(0, m_hover == Folder ? -2 : 0).adjusted(16, 0, -16, 0);
            QFont f = font();
            f.setPixelSize(12);
            text(r, QFontMetrics(f).elidedText(m_dir, Qt::ElideMiddle, int(r.width())), 12, ink, Qt::AlignLeft | Qt::AlignVCenter);
        } else {
            // wavy progress bar; the silent installer reports no percentage, so it eases towards 90 %
            const double done = 0.9 * (1 - qExp(-(m_clock.elapsed() - m_since) / 9000.0));
            const double end = 192 + 324 * qMax(0.03, done);
            QPainterPath wave(QPointF(192, 140));
            for (double x = 192; x <= end; x += 2)
                wave.lineTo(x, 140 + 3.5 * qSin((x / 36.0 - time * 1.4) * 2 * M_PI));
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(tonal, 5, Qt::SolidLine, Qt::RoundCap));
            if (end + 10 < 516)
                p.drawLine(QPointF(end + 10, 140), QPointF(516, 140));
            p.setPen(QPen(accent, 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.drawPath(wave);
            text({ 188, 160, 332, 24 }, tr_("Copiando archivos", "Copying files"), 14, ink, wrap);
        }
        p.restore();

        if (m_step == Options)
            button(Back, tr_("Atrás", "Back"), tonal, ink, 20);
        if (m_step != Installing) {
            const QString labels[] = { tr_("Siguiente", "Next"), tr_("Instalar", "Install"), {},
                                       tr_("Abrir launcher", "Open launcher"), tr_("Reintentar", "Retry") };
            button(Next, labels[m_step], accent, onAccent, 20);
        }
    }

   private:
    static QString tr_(const char* es, const char* en)
    {
        return QString::fromUtf8(QLocale::system().language() == QLocale::Spanish ? es : en);
    }

    QRectF area(Hit id) const
    {
        switch (id) {
            case Theme:
                return { 410, 14, 114, 34 };
            case Back:
                return { 268, 304, 100, 40 };
            case Next:
                return { 376, 304, 148, 40 };
            case StartMenu:
                return { 188, 110, 336, 44 };
            case Desktop:
                return { 188, 162, 336, 44 };
            case Folder:
                return { 188, 214, 336, 40 };
            default:
                return {};
        }
    }

    Hit hit(const QPointF& pos) const
    {
        for (Hit id : { Theme, Back, Next, StartMenu, Desktop, Folder }) {
            const bool shown = id == Theme || (id == Next && m_step != Installing) || (id >= Back && id != Next && m_step == Options);
            if (shown && area(id).contains(pos))
                return id;
        }
        return None;
    }

    void go(Step step)
    {
        m_step = step;
        m_since = m_clock.elapsed();
        m_hover = None;
    }

    void next()
    {
        if (m_step == Welcome) {
            go(Options);
        } else if (m_step == Options || m_step == Failed) {
            go(Installing);
            m_process.setProgram(m_inner);
#ifdef Q_OS_WIN
            // NSIS wants /D= last and without quotes
            m_process.setNativeArguments("/S /NoShortcuts /D=" + m_dir);
#endif
            m_process.start();
        } else if (m_step == Done) {
            QProcess::startDetached(m_dir + "\\" + m_exe + ".exe", {}, m_dir);
            close();
        }
    }

    void finish(bool ok)
    {
        if (ok) {
            const auto shortcut = [this](QStandardPaths::StandardLocation location) {
                const QString link = QStandardPaths::writableLocation(location) + "/" + m_display + ".lnk";
                QFile::remove(link);
                QFile::link(m_dir + "\\" + m_exe + ".exe", link);
            };
            if (m_startMenu)
                shortcut(QStandardPaths::ApplicationsLocation);
            if (m_desktop)
                shortcut(QStandardPaths::DesktopLocation);
        }
        go(ok ? Done : Failed);
    }

    QString m_inner, m_common, m_display, m_exe, m_dir;
    QProcess m_process;
    QElapsedTimer m_clock;
    qint64 m_since = 0;
    Step m_step = Welcome;
    Hit m_hover = None;
    bool m_light = false;
    bool m_startMenu = true;
    bool m_desktop = true;
};

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    const QStringList args = app.arguments().mid(1);
    if (args.size() < 4)
        return 2;
    SetupWindow window(args);
    window.show();
    return app.exec();
}

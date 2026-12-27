#include "kwinbridge.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTextStream>
#include <QTimer>

namespace {

constexpr const char *kServiceName = "org.adockchimas.dock";
constexpr const char *kObjectPath = "/Bridge";
constexpr const char *kPluginName = "adockchimas-toolbar-bridge";

const char *kKWinScript = R"JS(
    const SERVICE = "org.adockchimas.dock";
    const PATH = "/Bridge";
    const IFACE = "org.adockchimas.dock.Bridge";

    // KWin scripting API farkları:
    //   Plasma 6: workspace.windowList(), workspace.windowAdded/Removed/Activated,
    //             win.internalId (UUID), win.windowId (X11 ID veya undefined)
    //   Plasma 5: workspace.clientList(), workspace.clientAdded/Removed/Activated,
    //             win.windowId (X11 ID, internal id görevi de görür), no internalId
    // Runtime'da hangi API mevcutsa onu kullan. windowKey() tek tip ID döner.
    var isPlasma6 = (typeof workspace.windowList === "function");
    function listWindows() {
        return isPlasma6 ? workspace.windowList() : workspace.clientList();
    }
    function onAdded(cb)    { (isPlasma6 ? workspace.windowAdded    : workspace.clientAdded).connect(cb); }
    function onRemoved(cb)  { (isPlasma6 ? workspace.windowRemoved  : workspace.clientRemoved).connect(cb); }
    function onActivated(cb){ (isPlasma6 ? workspace.windowActivated : workspace.clientActivated).connect(cb); }
    function activeWindow() { return isPlasma6 ? workspace.activeWindow : workspace.activeClient; }
    function windowKey(w) {
        if (!w) return "";
        // P6 internalId varsa onu kullan, P5'te windowId fallback'i.
        if (w.internalId !== undefined && w.internalId !== null) {
            try { return w.internalId.toString(); } catch (_) {}
        }
        if (typeof w.windowId === "number") return String(w.windowId);
        return "";
    }
    function windowX11Id(w) {
        return (w && typeof w.windowId === "number") ? w.windowId : 0;
    }

    function safeStr(x) {
        if (x === null || x === undefined) return "";
        try { return x.toString(); } catch (e) { return ""; }
    }

    function emitWin(event, win) {
        if (!win) return;
        try {
            // desktopFileName ve pid hem P5 hem P6'da var. windowId X11 native
            // ID — Wayland-native pencerelerde 0 olur. internalId P5'te yoksa
            // windowKey() windowId'yi string olarak kullanır.
            callDBus(SERVICE, PATH, IFACE, "notifyWindow",
                event,
                windowKey(win),
                safeStr(win.resourceClass),
                win.caption ? win.caption : "",
                !!win.normalWindow,
                safeStr(win.desktopFileName),
                (typeof win.pid === "number") ? win.pid : 0,
                windowX11Id(win));
        } catch (e) {
            try {
                callDBus(SERVICE, PATH, IFACE, "notifyError",
                    "emitWin " + event + ": " + e.toString());
            } catch (_) {}
        }
    }

    function emitActive() {
        try {
            var aw = activeWindow();
            callDBus(SERVICE, PATH, IFACE, "notifyActive",
                aw ? windowKey(aw) : "");
        } catch (e) {
            try {
                callDBus(SERVICE, PATH, IFACE, "notifyError",
                    "emitActive: " + e.toString());
            } catch (_) {}
        }
    }

    // Reserva de topo: tentada via layer-shell exclusive zone (correto no protocolo).

    function attach(win) {
        if (!win) return;
        try {
            win.captionChanged.connect(function() { emitWin("update", win); });
        } catch (e) {}
        try {
            // Minimize state değişimi — buton pulse cue için bildir.
            win.minimizedChanged.connect(function() {
                try {
                    callDBus(SERVICE, PATH, IFACE, "notifyWindowMinimized",
                        windowKey(win), !!win.minimized);
                } catch (_) {}
            });
        } catch (e) {}

    }

    try {
        onAdded(function(win) {
            attach(win);
            emitWin("added", win);
        });
        onRemoved(function(win) {
            emitWin("removed", win);
        });
        onActivated(function(_win) {
            emitActive();
        });

        var initial = listWindows();
        for (var i = 0; i < initial.length; i++) {
            attach(initial[i]);
            emitWin("added", initial[i]);
        }
        emitActive();

        // Global shortcut — Meta tuşu ile launcher'ı aç. Tek başına Meta
        // KDE'de modifier-tap olarak yakalanır; KWin script registerShortcut
        // bunu kabul ederse default'ta çalışır, etmezse System Settings →
        // Shortcuts'tan "adockchimas Dock — Launcher" satırını elle rebind et.
        registerShortcut("ADockChimasLauncher",
            "%SHORTCUT_LABEL%",
            "Meta",
            function() {
                callDBus(SERVICE, PATH, IFACE, "notifyLauncherShortcut");
            });

        callDBus(SERVICE, PATH, IFACE, "notifyReady");
    } catch (e) {
        callDBus(SERVICE, PATH, IFACE, "notifyError",
            "init: " + e.toString());
    }
)JS";

QString writeScriptToTemp()
{
    // i18n: %SHORTCUT_LABEL% placeholder'ını runtime'da çevirili metinle değiştir
    // (KWin Settings → Shortcuts'ta gözüken etiket bu).
    QString script = QString::fromLatin1(kKWinScript);
    const QString shortcutLabel = QCoreApplication::translate(
        "dock", "ADockChimas — Abrir lançador");
    script.replace("%SHORTCUT_LABEL%", shortcutLabel);

    // /tmp pode ter usrquota/cota estourada; tenta locais seguros em ordem.
    const QStringList bases = {
        QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation),
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation),
        QDir::homePath() + "/.cache",
        QStandardPaths::writableLocation(QStandardPaths::TempLocation),
    };
    for (const QString &base : bases) {
        if (base.isEmpty()) continue;
        QDir().mkpath(base);
        const QString path = base + "/adockchimas-kwin-bridge.js";
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            qWarning() << "[KWinBridge] cannot write script to" << path << ":" << file.errorString();
            continue;
        }
        QTextStream out(&file);
        out << script;
        out.flush();
        file.close();
        if (file.error() != QFileDevice::NoError || QFileInfo(path).size() < 256) {
            qWarning() << "[KWinBridge] failed/incomplete script write to" << path << ":" << file.errorString();
            QFile::remove(path);
            continue;
        }
        return path;
    }
    qWarning() << "[KWinBridge] could not write bridge script to any location";
    return {};
}

KWinBridge *s_instance = nullptr;
int s_installAttempts = 0;

} // namespace

KWinBridge::KWinBridge(QObject *parent) : QObject(parent)
{
    s_instance = this;

    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qWarning() << "[KWinBridge] session bus not connected";
        return;
    }
    if (!bus.registerService(kServiceName)) {
        qWarning() << "[KWinBridge] could not register service" << kServiceName
                   << ":" << bus.lastError().message();
    }
    if (!bus.registerObject(kObjectPath, this,
                            QDBusConnection::ExportScriptableSlots
                                | QDBusConnection::ExportScriptableSignals)) {
        qWarning() << "[KWinBridge] could not register object" << kObjectPath
                   << ":" << bus.lastError().message();
    }

    installScript();
}

KWinBridge *KWinBridge::instance()
{
    return s_instance;
}

void KWinBridge::installScript()
{
    if (ready_) {
        s_installAttempts = 0;
        return;
    }
    if (s_installAttempts >= 5) {
        qWarning() << "[KWinBridge] giving up after" << s_installAttempts << "attempts";
        return;
    }
    ++s_installAttempts;
    const QString scriptPath = writeScriptToTemp();
    if (scriptPath.isEmpty()) {
        QTimer::singleShot(2000, this, [this]() { if (!ready_) installScript(); });
        return;
    }

    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusInterface iface("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", bus);
    if (!iface.isValid()) {
        qWarning() << "[KWinBridge] org.kde.KWin/Scripting not reachable:"
                   << iface.lastError().message();
        return;
    }

    iface.call("unloadScript", kPluginName);

    auto tryLoad = [&]() -> int {
        QDBusReply<int> reply = iface.call("loadScript", scriptPath, QString(kPluginName));
        if (!reply.isValid()) {
            qWarning() << "[KWinBridge] loadScript failed:" << reply.error().message();
            return -1;
        }
        return reply.value();
    };

    int scriptId = tryLoad();
    if (scriptId < 0) {
        // KWin/Wayland pode estar instável logo após login/crash; tenta de novo.
        QTimer::singleShot(1500, this, [this, scriptPath]() {
            QDBusConnection bus = QDBusConnection::sessionBus();
            QDBusInterface iface("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", bus);
            if (!iface.isValid()) return;
            iface.call("unloadScript", QString(kPluginName));
            QDBusReply<int> reply = iface.call("loadScript", scriptPath, QString(kPluginName));
            if (!reply.isValid() || reply.value() < 0) {
                qWarning() << "[KWinBridge] loadScript retry failed";
                return;
            }
            qDebug() << "[KWinBridge] loadScript ok (retry), id=" << reply.value();
            QDBusReply<void> startReply = iface.call("start");
            if (!startReply.isValid())
                qWarning() << "[KWinBridge] start() failed:" << startReply.error().message();
            else
                qDebug() << "[KWinBridge] Scripting.start() ok";
        });
        qWarning() << "[KWinBridge] loadScript returned -1; will retry";
        return;
    }
    qDebug() << "[KWinBridge] loadScript ok, id=" << scriptId;

    QDBusReply<void> startReply = iface.call("start");
    if (!startReply.isValid()) {
        qWarning() << "[KWinBridge] start() failed:" << startReply.error().message();
        QTimer::singleShot(2000, this, [this]() { if (!ready_) installScript(); });
    } else {
        qDebug() << "[KWinBridge] Scripting.start() ok";
        // Se o script parsear mas notifyReady não chegar (ou KWin engolir), tenta de novo.
        QTimer::singleShot(3000, this, [this]() {
            if (!ready_) {
                qWarning() << "[KWinBridge] bridge not ready after start, retrying";
                installScript();
            }
        });
    }
}

void KWinBridge::runLoadedScript(int /*scriptId*/)
{
}

void KWinBridge::notifyWindow(const QString &event, const QString &id,
                              const QString &cls, const QString &title, bool normal,
                              const QString &desktopFileName, int pid, int x11WindowId)
{
    if (event == QLatin1String("added")) {
        emit windowAdded(id, cls, title, normal, desktopFileName, pid, x11WindowId);
    } else if (event == QLatin1String("removed")) {
        emit windowRemoved(id);
    } else if (event == QLatin1String("update")) {
        emit windowUpdated(id, title);
    }
}

void KWinBridge::notifyActive(const QString &id)
{
    emit activeWindowChanged(id);
}

void KWinBridge::notifyReady()
{
    ready_ = true;
    s_installAttempts = 0;
    emit bridgeReady();
}

void KWinBridge::notifyError(const QString &error)
{
    qWarning() << "[KWinBridge] script error:" << error;
}

void KWinBridge::notifyLauncherShortcut()
{
    emit launcherShortcutTriggered();
}

void KWinBridge::notifyWindowMinimized(const QString &id, bool minimized)
{
    emit windowMinimizedChanged(id, minimized);
}

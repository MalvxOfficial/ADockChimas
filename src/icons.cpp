// SPDX-License-Identifier: GPL-3.0-or-later
#include "icons.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>

// ============================================================================
// Icons:: namespace implementation
// ============================================================================

QString Icons::readKdeIconTheme()
{
    QFile f(QDir::homePath() + "/.config/kdeglobals");
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return QString();
    bool inIcons = false;
    while (!f.atEnd()) {
        const QString line = QString::fromUtf8(f.readLine()).trimmed();
        if (line.startsWith('[')) {
            inIcons = (line == QLatin1String("[Icons]"));
            continue;
        }
        if (inIcons && line.startsWith(QLatin1String("Theme="))) {
            return line.mid(6).trimmed();
        }
    }
    return QString();
}

void Icons::configureGlobalTheme()
{
    // KDE'nin ayarladığı tema adını manuel olarak Qt'ye söyle (platform
    // plugin'i pickleyememiş olabilir). Boşsa breeze'e düş.
    const QString kdeTheme = readKdeIconTheme();
    if (!kdeTheme.isEmpty()) {
        QIcon::setThemeName(kdeTheme);
    } else if (QIcon::themeName().isEmpty()) {
        QIcon::setThemeName(QStringLiteral("breeze"));
    }
    QIcon::setFallbackThemeName(QStringLiteral("breeze"));

    // Theme search paths: TEMA klasörlerinin kökleri — Qt buradan hicolor,
    // breeze, vs. tema dizinlerini gezer. Flatpak/snap/AppImage gibi dış
    // kaynaklı app'ler icon'larını /var/lib/flatpak/exports/share/icons
    // gibi yerlere export ediyor; Qt default olarak buralara bakmıyor.
    QStringList themePaths = QIcon::themeSearchPaths();
    const QStringList themeExtras{
        QDir::homePath() + "/.local/share/icons",
        QDir::homePath() + "/.local/share/flatpak/exports/share/icons",
        "/var/lib/flatpak/exports/share/icons",
        "/usr/share/icons",
        "/usr/share/pixmaps",
    };
    for (const QString &p : themeExtras) {
        if (!themePaths.contains(p) && QDir(p).exists()) themePaths << p;
    }
    QIcon::setThemeSearchPaths(themePaths);

    // Fallback search paths: tema lookup fail ederse buralarda doğrudan
    // <name>.<ext> dosya araması (subdir gezmez). Yine de pixmaps gibi
    // flat yapıları için faydalı.
    QStringList paths = QIcon::fallbackSearchPaths();
    const QStringList extras{
        QCoreApplication::applicationDirPath() + "/icons",
        QDir::homePath() + "/.local/share/icons",
        "/usr/share/pixmaps",
    };
    for (const QString &p : extras) {
        if (!paths.contains(p) && QDir(p).exists()) paths << p;
    }
    QIcon::setFallbackSearchPaths(paths);
}

static QIcon tryIconFile(const QString &path)
{
    return QFile::exists(path) ? QIcon(path) : QIcon();
}

static QIcon findHicolorIcon(const QString &root, const QString &name)
{
    if (name.isEmpty()) return QIcon();
    static const char *sizes[] = {"scalable", "512x512", "256x256", "128x128",
                                  "96x96", "64x64", "48x48", "32x32", "24x24", "22x22", "16x16", "0x0"};
    static const char *exts[] = {".svg", ".png"};
    for (const char *size : sizes) {
        for (const char *ext : exts) {
            const QString p = root + "/" + size + "/apps/" + name + ext;
            if (QFile::exists(p)) return QIcon(p);
        }
    }
    return QIcon();
}

QIcon Icons::trySingle(const QString &name)
{
    if (name.isEmpty()) return QIcon();
    // Slash içeren bir name "file path" demek — ya gerçek dosya olmalı, ya da
    // tema lookup'ı denemek anlamsız (Qt 6.4 ile 6.11 burada farklı davranıyor,
    // 6.4 path-like string'i theme name kabul ediyor). Mevcut değilse erken çık.
    if (name.contains('/')) {
        return QFile::exists(name) ? QIcon(name) : QIcon();
    }
    QIcon ic = QIcon::fromTheme(name);
    if (!ic.isNull()) return ic;
    const QString lower = name.toLower();
    if (lower != name) {
        ic = QIcon::fromTheme(lower);
        if (!ic.isNull()) return ic;
    }
    if (name.contains('.')) {
        const QString tail = name.section('.', -1).toLower();
        if (!tail.isEmpty() && tail != lower) {
            ic = QIcon::fromTheme(tail);
            if (!ic.isNull()) return ic;
        }
    }
    if (name.endsWith(QLatin1String("-symbolic"))) {
        ic = QIcon::fromTheme(name.chopped(9));
        if (!ic.isNull()) return ic;
    }
    if (name.contains(' ')) {
        ic = QIcon::fromTheme(QString(lower).replace(' ', '-'));
        if (!ic.isNull()) return ic;
    }
    for (const char *ext : {".svg", ".png", ".xpm"}) {
        const QString p = "/usr/share/pixmaps/" + lower + ext;
        if (QFile::exists(p)) return QIcon(p);
    }
    // hicolor doğrudan dosya araması — fromTheme bazen stale icon-theme.cache
    // veya inheritance pickup hatalarından dolayı bunları kaçırıyor. Flatpak,
    // system ve user-local kök dizinlerinin hicolor'larına da bakılır.
    const QStringList hicolorRoots{
        QStringLiteral("/usr/share/icons/hicolor"),
        QStringLiteral("/var/lib/flatpak/exports/share/icons/hicolor"),
        QDir::homePath() + "/.local/share/flatpak/exports/share/icons/hicolor",
        QDir::homePath() + "/.local/share/icons/hicolor",
        QStringLiteral("/usr/local/share/icons/hicolor"),
    };
    for (const QString &root : hicolorRoots) {
        ic = findHicolorIcon(root, lower);
        if (!ic.isNull()) return ic;
        if (name != lower) {
            ic = findHicolorIcon(root, name);
            if (!ic.isNull()) return ic;
        }
    }

    // Flatpak: ícone pode estar dentro do export do próprio app (não só no exports global)
    // Ex.: /var/lib/flatpak/app/<id>/current/active/export/share/icons/hicolor/scalable/apps/<id>.svg
    if (name.contains('.')) {
        const QStringList appRoots{
            QStringLiteral("/var/lib/flatpak/app/") + name + "/current/active/export/share/icons/hicolor",
            QDir::homePath() + "/.local/share/flatpak/app/" + name + "/current/active/export/share/icons/hicolor",
        };
        for (const QString &root : appRoots) {
            ic = findHicolorIcon(root, name);
            if (!ic.isNull()) return ic;
            ic = findHicolorIcon(root, lower);
            if (!ic.isNull()) return ic;
        }
    }
    // Pixmaps flatpak exports
    for (const QString &pixRoot : {QStringLiteral("/var/lib/flatpak/exports/share/pixmaps"),
                                   QDir::homePath() + "/.local/share/flatpak/exports/share/pixmaps"}) {
        for (const char *ext : {".svg", ".png", ".xpm"}) {
            const QString p = pixRoot + "/" + name + ext;
            ic = tryIconFile(p);
            if (!ic.isNull()) return ic;
            if (name != lower) { ic = tryIconFile(pixRoot + "/" + lower + ext); if (!ic.isNull()) return ic; }
        }
    }
    return QIcon();
}

QIcon Icons::resolve(const QStringList &hints, const QString &fallback)
{
    for (const QString &raw : hints) {
        if (raw.isEmpty()) continue;
        QIcon hit = trySingle(raw);
        if (!hit.isNull()) return hit;
        // .desktop dosyalarındaki StartupWMClass / Name / binary üzerinden
        // gerçek icon adını çek ve dene.
        const QString resolved =
            DesktopIconResolver::findIconName(raw.toLower());
        if (!resolved.isEmpty()) {
            hit = trySingle(resolved);
            if (!hit.isNull()) return hit;
        }
    }
    // Token-fuzzy match: hint'lerden hiçbiri direct/keyed cache'te yakalamadıysa
    // .desktop key'leriyle token intersection bazlı en yakın eşleşmeyi dene.
    for (const QString &raw : hints) {
        if (raw.isEmpty()) continue;
        const auto e = DesktopIconResolver::findByTokens(raw);
        if (!e.icon.isEmpty()) {
            QIcon hit = trySingle(e.icon);
            if (!hit.isNull()) return hit;
        }
    }
    if (!fallback.isEmpty()) {
        QIcon ic = trySingle(fallback);
        if (!ic.isNull()) return ic;
    }
    // Hard generic fallback chain.
    static const QStringList genericChain{
        QStringLiteral("application-x-executable"),
        QStringLiteral("applications-other"),
        QStringLiteral("system-run"),
        QStringLiteral("package-x-generic"),
        QStringLiteral("unknown"),
    };
    for (const QString &g : genericChain) {
        QIcon ic = QIcon::fromTheme(g);
        if (!ic.isNull() && !ic.availableSizes().isEmpty()) return ic;
    }
    return QIcon();
}


// ============================================================================
// DesktopIconResolver
// ============================================================================

namespace {

using Action = DesktopIconResolver::Action;
using Entry  = DesktopIconResolver::Entry;

// Tek .desktop dosyasını parse edip launcher için uygun Entry döner.
// Application tipinde değilse, NoDisplay/Hidden ise boş Entry.
static QString localizedDesktopName(const QString &name, const QString &namePt, const QString &namePtBr,
                                     const QString &genericPtBr = QString(), const QString &genericPt = QString())
{
    // Preferir nome real do app (pt_BR -> pt -> original). GenericName só se Name faltar.
    if (!namePtBr.isEmpty()) return namePtBr;
    if (!namePt.isEmpty()) return namePt;
    if (!name.isEmpty()) return name;
    if (!genericPtBr.isEmpty()) return genericPtBr;
    if (!genericPt.isEmpty()) return genericPt;
    return {};
}

static QString fallbackAppNamePt(const QString &name)
{
    static const QMap<QString, QString> m = {
        {"System Monitor", "Monitor do Sistema"},
        {"Settings", "Configurações"},
        {"Files", "Arquivos"},
        {"File Manager", "Gerenciador de Arquivos"},
        {"Terminal", "Terminal"},
        {"Text Editor", "Editor de Texto"},
        {"Calculator", "Calculadora"},
        {"Software", "Programas"},
        {"Discover", "Discover"},
        {"Web Browser", "Navegador Web"},
        {"Browser", "Navegador"},
        {"Image Viewer", "Visualizador de Imagens"},
        {"Video Player", "Reprodutor de Vídeo"},
        {"Music", "Música"},
        {"Photos", "Fotos"},
        {"Documents", "Documentos"},
        {"Downloads", "Downloads"},
        {"Trash", "Lixeira"},
        {"Software Manager", "Gerenciador de Programas"},
        {"Screenshot", "Captura de Tela"},
        {"Screen Recorder", "Gravador de Tela"},
        {"Clock", "Relógio"},
        {"Calendar", "Calendário"},
        {"Weather", "Clima"},
        {"Contacts", "Contatos"},
        {"Mail", "E-mail"},
        {"Passwords", "Senhas"},
        {"Disk Usage Analyzer", "Analisador de Uso de Disco"},
        {"Logs", "Registros"},
        {"Fonts", "Fontes"},
        {"Characters", "Caracteres"},
        {"Archive Manager", "Gerenciador de Arquivos Compactados"},
            {"System Settings", "Configurações do Sistema"},
        {"Additional Drivers", "Drivers Adicionais"},
        {"Manage Software", "Gerenciar Software"},
        {"Report a problem...", "Relatar um problema..."},
        {"Report a Problem", "Relatar um problema"},
        {"Software & Updates", "Programas e Atualizações"},
        {"Software Updater", "Atualizador de Programas"},
        {"About This System", "Sobre este Sistema"},
};
    return m.value(name, name);
}

static QString prettyNameFromId(const QString &id)
{
    QString s = id;
    if (s.contains('.')) s = s.section('.', -1);
    s.replace('-', ' ');
    s.replace('_', ' ');
    s = s.trimmed();
    if (s.isEmpty()) return id;
    // Capitalize words lightly
    bool newWord = true;
    for (int i = 0; i < s.size(); ++i) {
        if (s[i].isSpace()) { newWord = true; continue; }
        if (newWord) { s[i] = s[i].toUpper(); newWord = false; }
    }
    return s;
}

Entry parseSingleApp(const QString &path)
{
    Entry e;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return e;
    e.desktopPath = path;
    e.desktopId = QFileInfo(path).completeBaseName();
    bool inEntry = false, hidden = false, noDisplay = false;
    QString type, name, namePt, namePtBr, genericPt, genericPtBr;
    while (!f.atEnd()) {
        const QString line = QString::fromUtf8(f.readLine()).trimmed();
        if (line.startsWith('[')) {
            inEntry = (line == QLatin1String("[Desktop Entry]"));
            continue;
        }
        if (!inEntry || line.isEmpty() || line.startsWith('#')) continue;
        const int eq = line.indexOf('=');
        if (eq < 0) continue;
        const QString k = line.left(eq).trimmed();
        const QString v = line.mid(eq + 1).trimmed();
        if (k == QLatin1String("Name")) name = v;
        else if (k.startsWith(QLatin1String("Name[pt_BR"))) { if (namePtBr.isEmpty()) namePtBr = v; }
        else if (k.startsWith(QLatin1String("Name[pt"))) { if (namePt.isEmpty()) namePt = v; }
        else if (k.startsWith(QLatin1String("GenericName[pt_BR"))) { if (genericPtBr.isEmpty()) genericPtBr = v; }
        else if (k.startsWith(QLatin1String("GenericName[pt"))) { if (genericPt.isEmpty()) genericPt = v; }
        else if (k == QLatin1String("Icon")) e.icon = v;
        else if (k == QLatin1String("Exec")) e.exec = v;
        else if (k == QLatin1String("Type")) type = v;
        else if (k == QLatin1String("Hidden") && v.toLower() == "true") hidden = true;
        else if (k == QLatin1String("NoDisplay") && v.toLower() == "true") noDisplay = true;
    }
    e.name = fallbackAppNamePt(localizedDesktopName(name, namePt, namePtBr, genericPtBr, genericPt));
    if (e.name.isEmpty()) e.name = prettyNameFromId(e.desktopId);
    if (hidden || noDisplay || type != QLatin1String("Application")) return Entry();
    static const QRegularExpression placeholders("\\s*%[fFuUickdDnNvm]");
    e.exec.remove(placeholders);
    e.exec = e.exec.trimmed();
    const QString execLower = e.exec.toLower();
    const QString nameLower = e.name.toLower();
    if (execLower.contains("adockchimas") || execLower.contains("adockchimas")
        || nameLower == "ADockChimas" || nameLower == "adockchimas"
        || nameLower == "adockchimas") return Entry();
    // Fallback de ícone: desktopId (flatpak/app id) ou basename do Exec
    if (e.icon.isEmpty()) {
        if (!e.desktopId.isEmpty()) e.icon = e.desktopId;
        else if (!e.exec.isEmpty()) e.icon = QFileInfo(e.exec.section(' ', 0, 0).remove('"')).fileName();
    }
    return e;
}

static QStringList launcherDesktopDirs()
{
    return {
        "/usr/share/applications",
        "/usr/local/share/applications",
        QDir::homePath() + "/.local/share/applications",
        "/var/lib/flatpak/exports/share/applications",
        QDir::homePath() + "/.local/share/flatpak/exports/share/applications",
    };
}

static QString launcherCachePath()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    const QString root = (base.isEmpty() ? QDir::homePath() + "/.cache" : base);
    return root + "/ADockChimas/launcher-cache.json";
}

static QList<Entry> loadInstalledAppsFromDiskCache(const QMap<QString, QPair<qint64,qint64>> &current,
                                                   bool &complete)
{
    complete = false;
    QList<Entry> out;
    QFile f(launcherCachePath());
    if (!f.open(QIODevice::ReadOnly)) return out;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) return out;
    const QJsonObject root = doc.object();
    if (root.value("version").toInt() != 2) return out;
    const QJsonArray arr = root.value("apps").toArray();
    QSet<QString> seen;
    for (const auto &v : arr) {
        const QJsonObject o = v.toObject();
        const QString path = o.value("desktopPath").toString();
        if (path.isEmpty() || !current.contains(path)) continue;
        const auto meta = current.value(path);
        if (meta.first != (qint64)o.value("mtime").toDouble() || meta.second != (qint64)o.value("size").toDouble()) continue;
        Entry e;
        e.desktopPath = path;
        e.desktopId = o.value("desktopId").toString();
        e.name = o.value("name").toString();
        e.exec = o.value("exec").toString();
        e.icon = o.value("icon").toString();
        if (e.exec.isEmpty() || e.name.isEmpty()) continue;
        // não duplicar por desktopId (mesma precedência do scan: primeiro dir ganha)
        const QString dedupe = e.desktopId.isEmpty() ? path : e.desktopId;
        if (seen.contains(dedupe)) continue;
        seen.insert(dedupe);
        out.append(e);
    }
    // completo se todos os atuais foram resolvidos pelo cache
    complete = (seen.size() == current.size());
    return out;
}

static void saveInstalledAppsDiskCache(const QList<Entry> &apps,
                                       const QMap<QString, QPair<qint64,qint64>> &current)
{
    QJsonArray arr;
    for (const auto &e : apps) {
        QJsonObject o;
        o.insert("desktopPath", e.desktopPath);
        o.insert("desktopId", e.desktopId);
        o.insert("name", e.name);
        o.insert("exec", e.exec);
        o.insert("icon", e.icon);
        const auto meta = current.value(e.desktopPath);
        o.insert("mtime", (double)meta.first);
        o.insert("size", (double)meta.second);
        arr.append(o);
    }
    QJsonObject root;
    root.insert("version", 2);
    root.insert("apps", arr);
    const QString path = launcherCachePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    }
}

QList<Entry> buildInstalledAppsList()
{
    // 1) varredura leve: listar .desktop atuais + mtime/size
    QMap<QString, QPair<qint64,qint64>> current; // path -> (mtime,size)
    QList<QString> orderedPaths;
    QSet<QString> seenIds;
    for (const QString &d : launcherDesktopDirs()) {
        QDir dir(d);
        if (!dir.exists()) continue;
        const auto files = dir.entryList(QStringList{"*.desktop"}, QDir::Files);
        for (const QString &file : files) {
            if (seenIds.contains(file)) continue; // mesma precedência antiga (basename)
            seenIds.insert(file);
            const QString path = dir.absoluteFilePath(file);
            const QFileInfo fi(path);
            current.insert(path, {fi.lastModified().toMSecsSinceEpoch(), fi.size()});
            orderedPaths.append(path);
        }
    }

    // 2) tenta cache persistente
    bool cacheComplete = false;
    QList<Entry> cached = loadInstalledAppsFromDiskCache(current, cacheComplete);
    if (cacheComplete && !cached.isEmpty()) {
        std::sort(cached.begin(), cached.end(), [](const Entry &a, const Entry &b) {
            return a.name.localeAwareCompare(b.name) < 0;
        });
        return cached;
    }

    // 3) revalidar/parse só o necessário (cache parcial ou ausente)
    QMap<QString, Entry> cachedByPath;
    for (const auto &e : cached) cachedByPath.insert(e.desktopPath, e);

    QList<Entry> apps;
    QSet<QString> seenExec;
    QSet<QString> seenName;
    auto normExec = [](const QString &exec) {
        QString s = exec.trimmed().toLower();
        // normaliza wrappers comuns para comparar melhor
        s.replace(QRegularExpression("\\s+"), " ");
        return s;
    };
    for (const QString &path : orderedPaths) {
        Entry e;
        auto it = cachedByPath.find(path);
        if (it != cachedByPath.end()) {
            e = it.value();
        } else {
            e = parseSingleApp(path);
        }
        if (e.exec.isEmpty() || e.name.isEmpty()) continue;
        const QString ek = normExec(e.exec);
        const QString nk = e.name.trimmed().toLower();
        // dedupe: mesmo exec ou mesmo desktopId já tratado; evita duplicados (ex.: chrome em 2 locais/ids)
        if (!ek.isEmpty() && seenExec.contains(ek)) continue;
        // mesmo nome + exec base parecido (evita "Google Chrome (beta)" duplicado por caminhos diferentes)
        if (!nk.isEmpty() && seenName.contains(nk + "|" + QFileInfo(e.exec.section(' ',0,0).remove('"')).fileName().toLower())) continue;
        if (!ek.isEmpty()) seenExec.insert(ek);
        if (!nk.isEmpty()) seenName.insert(nk + "|" + QFileInfo(e.exec.section(' ',0,0).remove('"')).fileName().toLower());
        apps.append(e);
    }
    std::sort(apps.begin(), apps.end(), [](const Entry &a, const Entry &b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });
    saveInstalledAppsDiskCache(apps, current);
    return apps;
}

void parseFile(const QString &path, QMap<QString, Entry> &map)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QString iconName;
    QString wmClass;
    QString appName;
    QString appNamePt;
    QString appNamePtBr;
    QString execLine;
    QStringList declaredActions;
    bool isHidden = false;
    bool noDisplay = false;

    // Action section'ları: [Desktop Action xxx] header'ından sonra gelen
    // Name/Exec/Icon satırları. Section adına göre bir map'te biriktirip
    // sonunda Actions= deklarasyonuyla sırasına göre listeye dönüştürürüz.
    QMap<QString, Action> actionMap;

    enum Section { None, MainEntry, ActionEntry };
    Section section = None;
    QString currentActionId;

    while (!f.atEnd()) {
        const QString line = QString::fromUtf8(f.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        if (line.startsWith('[')) {
            if (line == QLatin1String("[Desktop Entry]")) {
                section = MainEntry;
                currentActionId.clear();
            } else if (line.startsWith(QLatin1String("[Desktop Action "))
                       && line.endsWith(QLatin1Char(']'))) {
                section = ActionEntry;
                currentActionId = line.mid(16, line.length() - 17).trimmed();
                if (!actionMap.contains(currentActionId)) {
                    actionMap.insert(currentActionId, Action{});
                }
            } else {
                section = None;
                currentActionId.clear();
            }
            continue;
        }

        const int eq = line.indexOf('=');
        if (eq < 0) continue;
        const QString key = line.left(eq).trimmed();
        const QString val = line.mid(eq + 1).trimmed();

        if (section == MainEntry) {
            if (key == QLatin1String("Icon")) {
                iconName = val;
            } else if (key == QLatin1String("StartupWMClass")) {
                wmClass = val;
            } else if (key == QLatin1String("Name")) {
                appName = val;
            } else if (key.startsWith(QLatin1String("Name[pt_BR"))) {
                if (appNamePtBr.isEmpty()) appNamePtBr = val;
            } else if (key.startsWith(QLatin1String("Name[pt"))) {
                if (appNamePt.isEmpty()) appNamePt = val;
            } else if (key == QLatin1String("Exec")) {
                execLine = val;
            } else if (key == QLatin1String("Hidden")
                       && val.toLower() == QLatin1String("true")) {
                isHidden = true;
            } else if (key == QLatin1String("NoDisplay")
                       && val.toLower() == QLatin1String("true")) {
                noDisplay = true;
            } else if (key == QLatin1String("Actions")) {
                declaredActions = val.split(';', Qt::SkipEmptyParts);
            }
        } else if (section == ActionEntry && !currentActionId.isEmpty()) {
            Action &a = actionMap[currentActionId];
            if (key == QLatin1String("Name")) {
                a.name = val;
            } else if (key == QLatin1String("Exec")) {
                a.exec = val;
            } else if (key == QLatin1String("Icon")) {
                a.icon = val;
            }
        }
    }

    if (iconName.isEmpty() || isHidden) {
        return;
    }
    // NoDisplay=true olan .desktop dosyaları URL handler, daemon, vs.
    // gerçek uygulama değil — bunlar key cache'i kapatıp asıl uygulama
    // .desktop dosyasının action'larını ekarte ediyordu (örn. VS Code
    // için code-url-handler.desktop alfabetik olarak code.desktop'tan önce
    // geliyor ve "code" key'ini kapıyordu).
    if (noDisplay) {
        return;
    }

    auto cleanExec = [](QString s) {
        static const QRegularExpression placeholders("\\s*%[fFuUickdDnNvm]");
        s.remove(placeholders);
        return s.trimmed();
    };

    // Declared actions sırasına göre, exec ve isim sahip olanları seç.
    QList<Action> actions;
    for (const QString &id : declaredActions) {
        const QString trimmed = id.trimmed();
        if (trimmed.isEmpty()) continue;
        auto it = actionMap.constFind(trimmed);
        if (it == actionMap.constEnd()) continue;
        if (it->name.isEmpty() || it->exec.isEmpty()) continue;
        Action a = *it;
        a.exec = cleanExec(a.exec);
        actions.append(a);
    }

    const QString resolvedName = fallbackAppNamePt(localizedDesktopName(appName, appNamePt, appNamePtBr));
    Entry entry{iconName, cleanExec(execLine), resolvedName, actions};

    auto insertKey = [&](const QString &k) {
        const QString lower = k.toLower();
        if (lower.isEmpty()) {
            return;
        }
        if (!map.contains(lower)) {
            map.insert(lower, entry);
        }
    };

    insertKey(wmClass);
    insertKey(appName);
    insertKey(QFileInfo(path).completeBaseName());

    if (!execLine.isEmpty()) {
        QString firstArg = execLine.section(' ', 0, 0);
        firstArg.remove('"');
        insertKey(QFileInfo(firstArg).baseName());
    }
}

QMap<QString, Entry> buildCache()
{
    QMap<QString, Entry> map;
    const QStringList dirs = {
        "/usr/share/applications",
        "/usr/local/share/applications",
        QDir::homePath() + "/.local/share/applications",
        "/var/lib/flatpak/exports/share/applications",
        QDir::homePath() + "/.local/share/flatpak/exports/share/applications",
        "/var/lib/snapd/desktop/applications",
        QDir::homePath() + "/Applications",  // AppImageLauncher
    };
    for (const QString &d : dirs) {
        QDir dir(d);
        if (!dir.exists()) {
            continue;
        }
        const auto files = dir.entryList(QStringList() << "*.desktop", QDir::Files);
        for (const QString &file : files) {
            parseFile(dir.absoluteFilePath(file), map);
        }
    }
    return map;
}

QMap<QString, DesktopIconResolver::Entry> s_cache;
QList<DesktopIconResolver::Entry> s_installed;
bool s_cacheLoaded = false;
bool s_installedLoaded = false;

const QMap<QString, Entry> &mapInstance()
{
    if (!s_cacheLoaded) {
        s_cache = buildCache();
        s_cacheLoaded = true;
    }
    return s_cache;
}

} // namespace

DesktopIconResolver::Entry DesktopIconResolver::entry(const QString &key)
{
    if (key.isEmpty()) {
        return {};
    }
    const auto &cache = mapInstance();
    const QString k = key.toLower();
    const Entry direct = cache.value(k);
    if (!direct.name.isEmpty() || !direct.icon.isEmpty() || !direct.exec.isEmpty()) return direct;
    // Try desktop-id-like variants
    const QString base = QFileInfo(k).completeBaseName();
    if (!base.isEmpty() && base != k) {
        const Entry byBase = cache.value(base);
        if (!byBase.name.isEmpty() || !byBase.icon.isEmpty()) return byBase;
    }
    const Entry byTokens = findByTokens(k);
    if (!byTokens.name.isEmpty() || !byTokens.icon.isEmpty()) return byTokens;
    return direct;
}

DesktopIconResolver::Entry DesktopIconResolver::findByTokens(const QString &appId)
{
    if (appId.isEmpty()) return {};
    static const QRegularExpression splitter("[.\\-_ ]");
    QSet<QString> appTokens;
    for (const QString &p :
         appId.toLower().split(splitter, Qt::SkipEmptyParts)) {
        if (p.length() >= 3) appTokens.insert(p);
    }
    if (appTokens.isEmpty()) return {};

    const auto &cache = mapInstance();
    QString bestKey;
    int bestScore = 0;
    for (auto it = cache.constBegin(); it != cache.constEnd(); ++it) {
        QSet<QString> keyTokens;
        for (const QString &p :
             it.key().split(splitter, Qt::SkipEmptyParts)) {
            if (p.length() >= 3) keyTokens.insert(p);
        }
        QSet<QString> common = appTokens;
        common.intersect(keyTokens);
        if (int(common.size()) > bestScore) {
            bestScore = common.size();
            bestKey = it.key();
        }
    }
    if (bestScore >= 2) return cache.value(bestKey);
    return {};
}

const QList<DesktopIconResolver::Entry> &DesktopIconResolver::installedApps()
{
    if (!s_installedLoaded) {
        s_installed = buildInstalledAppsList();
        s_installedLoaded = true;
    }
    return s_installed;
}

void DesktopIconResolver::refresh()
{
    s_cache = buildCache();
    s_cacheLoaded = true;
    s_installed = buildInstalledAppsList();
    s_installedLoaded = true;
}

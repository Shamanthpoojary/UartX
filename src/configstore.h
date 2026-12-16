#ifndef CONFIGSTORE_H
#define CONFIGSTORE_H

#include "appconstants.h"
#include "colorrules.h"
#include "textfilters.h"

#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QVector>

/// One saved command the user can send with a click instead of typing it.
struct Macro
{
    QString name;     ///< what the button and menu show, e.g. "Reset"
    QString text;     ///< what is sent; the configured Line Ending is appended

    bool isValid() const { return !name.trimmed().isEmpty() && !text.isEmpty(); }
    bool operator==(const Macro &o) const { return name == o.name && text == o.text; }
    bool operator!=(const Macro &o) const { return !(*this == o); }
};

/// Everything the user can change, in one place.
struct AppSettings
{
    // --- serial line ---
    QString port;                                   // empty = pick the first port found
    QString baud     = App::DEFAULT_BAUD;
    QString databits = QStringLiteral("8");
    QString parity   = QStringLiteral("None");
    QString stopbits = QStringLiteral("1");
    QString flow     = QStringLiteral("None");

    // --- framing and decoding (applied when the port is opened) ---
    QString framing          = QStringLiteral("Auto (CR / LF / CRLF)");
    QString frameTerminator;                        // Custom terminator; \r \n \xNN escapes allowed
    int     frameIdleMs      = 20;                  // Idle gap
    int     frameFixedLength = 16;                  // Fixed length
    QString encoding         = QStringLiteral("Auto");

    // --- log saving (off until the user turns it on) ---
    bool    logEnabled  = false;
    QString logDir;                                 // empty = App::defaultLogDir()
    QString logTemplate = App::DEFAULT_TEMPLATE;    // names the log file
    bool    logAppend   = true;                     // add to a file of the same name
    // Only read by the v1.4 session-folder cleanup, which no longer runs now
    // that logs are plain files again; kept so the settings round-trip.
    qint64  retentionSecs  = 12 * 3600;             // 0 = keep forever
    qint64  retentionBytes = 1024LL * 1024 * 1024;  // 0 = no size limit

    // --- terminal ---
    bool    autoscroll    = true;
    bool    localEcho     = false;
    bool    autoReconnect = true;
    QString eol           = QStringLiteral("CR");   // Line Ending: None/LF/CR/CRLF
    bool    colorize      = true;      // master switch for colour-rule highlighting
    bool    ribbonExpanded = true;

    // --- optional display aids (all off by default, set under Settings) ---
    bool    showTimestamps = false;
    bool    showDirection  = false;
    QString displayMode    = QStringLiteral("ASCII");
    // Firmware that colours its own output is saying something; obeying it
    // costs nothing and a colour rule still wins where one matches.
    bool    deviceColors   = true;

    // --- transmit ---
    QStringList txHistory;
    QVector<Macro> macros;     // saved commands, in the order the user arranged them

    QJsonObject toJson() const;
    static AppSettings fromJson(const QJsonObject &o);
};

/// The complete user state: settings, colour rules and text filters. This is
/// what a named configuration stores, and what is active at runtime.
struct UserState
{
    AppSettings   settings;
    ColorRuleSet  colorRules;
    TextFilterSet textFilters;
};

/// Reads and writes the single configuration file, `config.json`, which holds
/// the active state, plus any named configurations. UartX loads it at startup
/// and saves it whenever something changes.
class ConfigStore
{
public:
    static QString filePath() { return App::configFilePath(); }
    static bool    exists();

    /// Loads the active state. Leaves `state` untouched and returns false when
    /// there is no config file yet (first run).
    static bool load(UserState *state, QString *activeConfigName = nullptr);

    /// Writes the active state, preserving any stored configurations.
    static bool save(const UserState &state, const QString &activeConfigName);

    // --- named configurations (stored in the same file) ---
    static QStringList configNames();
    static bool        configExists(const QString &name);
    static bool        saveNamedConfig(const QString &name, const UserState &state);
    static bool        loadNamedConfig(const QString &name, UserState *state);
    static bool        deleteNamedConfig(const QString &name);

private:
    static QJsonObject readDocument();
    static bool        writeDocument(const QJsonObject &doc);
    static QJsonObject stateToJson(const UserState &state);
    static UserState   stateFromJson(const QJsonObject &o, const UserState &fallback);
};

#endif // CONFIGSTORE_H

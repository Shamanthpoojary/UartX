#include "dialogs.h"
#include "mainwindow.h"
#include "appconstants.h"
#include "configstore.h"
#include "lineformat.h"
#include "lineassembler.h"
#include "logretention.h"
#include "textdecoder.h"
#include "theme.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QTemporaryFile>
#include <QTimer>
#include <QPixmap>
#include <QIcon>
#include <QTextBrowser>
#include <QSignalBlocker>
#include <QListWidget>

namespace {

QLabel *hintLabel(const QString &text, QWidget *parent = nullptr)
{
    auto *l = new QLabel(text, parent);
    l->setStyleSheet(QStringLiteral("color: #777777;"));
    return l;
}

QFrame *hSeparator(QWidget *parent = nullptr)
{
    auto *line = new QFrame(parent);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    return line;
}

} // namespace

// ---------------------------------------------------------------------------
// Log folder validation
// ---------------------------------------------------------------------------

bool validateLogDirectory(const QString &configured, QString *resolved, QString *error)
{
    const QString dir = App::effectiveLogDir(configured);
    if (resolved)
        *resolved = dir;

    const QString shown = App::displayPath(dir);

    const QFileInfo info(dir);
    if (info.exists() && !info.isDir()) {
        if (error)
            *error = QObject::tr("%1\n\nA file with that name already exists, "
                                 "so it cannot be used as a folder.").arg(shown);
        return false;
    }

    if (!info.exists() && !QDir().mkpath(dir)) {
        if (error)
            *error = QObject::tr("%1\n\nThe folder does not exist and could not be created. "
                                 "Check that the drive exists and that you have permission "
                                 "to write there.").arg(shown);
        return false;
    }

    // Existing and creatable is not the same as writable -- prove it.
    QTemporaryFile probe(QDir(dir).filePath(QStringLiteral(".uartx-write-test-XXXXXX")));
    if (!probe.open()) {
        if (error)
            *error = QObject::tr("%1\n\nThe folder cannot be written to. "
                                 "Choose a different location, or check the folder's "
                                 "permissions.").arg(shown);
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Base
// ---------------------------------------------------------------------------

SettingsDialogBase::SettingsDialogBase(MainWindow *app, const QString &title)
    : QDialog(app)
    , m_app(app)
{
    setWindowTitle(title);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setModal(false);
}

// ---------------------------------------------------------------------------
// Settings > Serial port...
// ---------------------------------------------------------------------------

SerialPortDialog::SerialPortDialog(MainWindow *app)
    : SettingsDialogBase(app, QStringLiteral("Serial port"))
{
    AppSettings &s = app->settings();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 12);
    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    root->addLayout(form);

    m_port = new QComboBox(this);
    m_port->setEditable(true);
    m_port->addItems(app->knownPorts());
    m_port->setCurrentText(s.port);
    m_port->setMinimumWidth(130);

    m_baud = new QComboBox(this);
    m_baud->setEditable(true);
    m_baud->addItems(App::BAUD_CHOICES);
    m_baud->setCurrentText(s.baud);

    m_databits = new QComboBox(this);
    m_databits->addItems({ QStringLiteral("5"), QStringLiteral("6"),
                           QStringLiteral("7"), QStringLiteral("8") });
    m_databits->setCurrentText(s.databits);

    m_parity = new QComboBox(this);
    m_parity->addItems({ QStringLiteral("None"), QStringLiteral("Even"), QStringLiteral("Odd"),
                         QStringLiteral("Mark"), QStringLiteral("Space") });
    m_parity->setCurrentText(s.parity);

    m_stopbits = new QComboBox(this);
    m_stopbits->addItems({ QStringLiteral("1"), QStringLiteral("1.5"), QStringLiteral("2") });
    m_stopbits->setCurrentText(s.stopbits);

    m_flow = new QComboBox(this);
    m_flow->addItems({ QStringLiteral("None"), QStringLiteral("XON/XOFF"), QStringLiteral("RTS/CTS") });
    m_flow->setCurrentText(s.flow);

    form->addRow(tr("Port:"),         m_port);
    form->addRow(tr("Baud rate:"),    m_baud);
    form->addRow(tr("Data bits:"),    m_databits);
    form->addRow(tr("Parity:"),       m_parity);
    form->addRow(tr("Stop bits:"),    m_stopbits);
    form->addRow(tr("Flow control:"), m_flow);

    auto bind = [app](QComboBox *combo, QString AppSettings::*field) {
        QObject::connect(combo, &QComboBox::currentTextChanged, app, [app, field](const QString &v) {
            app->settings().*field = v;
            app->syncFromSettings();
            app->scheduleConfigSave();
        });
    };
    bind(m_port,     &AppSettings::port);
    bind(m_baud,     &AppSettings::baud);
    bind(m_databits, &AppSettings::databits);
    bind(m_parity,   &AppSettings::parity);
    bind(m_stopbits, &AppSettings::stopbits);
    bind(m_flow,     &AppSettings::flow);

    // --- how the byte stream becomes lines, and lines become text ----------
    // Both are properties of the device, like the baud rate, so they live
    // here rather than with the display options.
    root->addSpacing(4);
    root->addWidget(hSeparator(this));
    auto *framingForm = new QFormLayout;
    framingForm->setLabelAlignment(Qt::AlignRight);
    root->addLayout(framingForm);

    auto *framing = new QComboBox(this);
    framing->addItems(Framing::modeNames());
    framing->setCurrentText(s.framing);
    framing->setToolTip(tr("How incoming bytes are cut into lines.\n"
                           "Auto suits text consoles; the others are for\n"
                           "binary protocols and unusual terminators."));

    auto *terminator = new QLineEdit(s.frameTerminator, this);
    terminator->setPlaceholderText(tr("e.g. ;  or  \\x03  or  \\r\\n"));
    auto *idleMs = new QSpinBox(this);
    idleMs->setRange(1, 60000);
    idleMs->setSuffix(tr(" ms"));
    idleMs->setValue(s.frameIdleMs);
    auto *fixedLen = new QSpinBox(this);
    fixedLen->setRange(1, 4096);
    fixedLen->setSuffix(tr(" bytes"));
    fixedLen->setValue(s.frameFixedLength);

    auto *encoding = new QComboBox(this);
    encoding->addItems(TextDecoder::available());
    encoding->setCurrentText(s.encoding);
    encoding->setToolTip(tr("Auto shows valid UTF-8 (and plain ASCII) as text and any\n"
                            "other byte as ‹xNN›. The log always keeps the exact bytes,\n"
                            "whatever is chosen here."));

    framingForm->addRow(tr("Line framing:"), framing);
    framingForm->addRow(tr("Terminator:"),   terminator);
    framingForm->addRow(tr("Idle gap:"),     idleMs);
    framingForm->addRow(tr("Record size:"),  fixedLen);
    framingForm->addRow(tr("Text encoding:"), encoding);

    // Only the parameter the chosen framing uses is offered.
    // QFormLayout::setRowVisible() is Qt 6.4; the label and field are hidden
    // by hand so Qt 6.2 still builds.
    auto showRow = [framingForm](QWidget *field, bool on) {
        field->setVisible(on);
        if (QWidget *label = framingForm->labelForField(field))
            label->setVisible(on);
    };
    auto showFramingFields = [showRow, terminator, idleMs, fixedLen](const QString &mode) {
        const Framing::Mode m = Framing::modeFromName(mode);
        showRow(terminator, m == Framing::Mode::Terminator);
        showRow(idleMs,     m == Framing::Mode::IdleGap);
        showRow(fixedLen,   m == Framing::Mode::FixedLength);
    };
    showFramingFields(s.framing);

    connect(framing, &QComboBox::currentTextChanged, this, [this, app, showFramingFields](const QString &v) {
        app->settings().framing = v;
        showFramingFields(v);
        app->scheduleConfigSave();
        setFixedSize(sizeHint());
    });
    connect(terminator, &QLineEdit::textChanged, app, [app, terminator](const QString &v) {
        app->settings().frameTerminator = v;
        // A terminator that does not parse would silently fall back to Auto;
        // say so where it is typed instead.
        const bool ok = v.isEmpty() || !Framing::parseTerminator(v).isEmpty();
        terminator->setStyleSheet(ok ? QString() : QStringLiteral("color: #ff6b6b;"));
        app->scheduleConfigSave();
    });
    connect(idleMs, qOverload<int>(&QSpinBox::valueChanged), app, [app](int v) {
        app->settings().frameIdleMs = v;
        app->scheduleConfigSave();
    });
    connect(fixedLen, qOverload<int>(&QSpinBox::valueChanged), app, [app](int v) {
        app->settings().frameFixedLength = v;
        app->scheduleConfigSave();
    });
    connect(encoding, &QComboBox::currentTextChanged, app, [app](const QString &v) {
        app->settings().encoding = v;
        app->scheduleConfigSave();
    });

    root->addSpacing(6);
    root->addWidget(hintLabel(tr("Applied the next time the port is opened."), this),
                    0, Qt::AlignHCenter);

    auto *close = new QPushButton(tr("Close"), this);
    close->setFixedWidth(90);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    root->addWidget(close, 0, Qt::AlignHCenter);

    setFixedSize(sizeHint());
}

// ---------------------------------------------------------------------------
// Settings > Log saving...
// ---------------------------------------------------------------------------

LogSavingDialog::LogSavingDialog(MainWindow *app)
    : SettingsDialogBase(app, QStringLiteral("Log saving"))
{
    AppSettings &s = app->settings();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 12);

    m_enable = new QCheckBox(tr("Save incoming UART data to a log file"), this);
    m_enable->setChecked(s.logEnabled);
    root->addWidget(m_enable);
    root->addWidget(hintLabel(tr("Off by default. Nothing is written to disk until you turn this on."), this));
    root->addSpacing(10);

    m_detail = new QWidget(this);
    auto *grid = new QGridLayout(m_detail);
    grid->setContentsMargins(0, 0, 0, 0);
    root->addWidget(m_detail);

    grid->addWidget(new QLabel(tr("Save to folder:"), m_detail), 0, 0, Qt::AlignRight);
    m_folder = new QLineEdit(s.logDir, m_detail);
    m_folder->setMinimumWidth(340);
    // Leaving the field empty means "use the default folder"; the placeholder
    // shows that default in a generic form rather than a real account path.
    m_folder->setPlaceholderText(App::displayPath(App::defaultLogDir()));
    grid->addWidget(m_folder, 0, 1);

    m_browse = new QPushButton(tr("Browse..."), m_detail);
    grid->addWidget(m_browse, 0, 2);

    m_status = new QLabel(m_detail);
    m_status->setWordWrap(true);
    grid->addWidget(m_status, 1, 1, 1, 2);

    grid->addWidget(new QLabel(tr("File name:"), m_detail), 2, 0, Qt::AlignRight);
    m_template = new QLineEdit(s.logTemplate, m_detail);
    grid->addWidget(m_template, 2, 1);

    // A QLabel without a buddy does no mnemonic processing, so single
    // ampersands show up literally -- which is what we want here.
    grid->addWidget(hintLabel(tr("Placeholders: &Y year  &M month  &D day  &T time  &H port"), m_detail),
                    3, 1);

    auto *append = new QCheckBox(tr("Add to the file if one with this name already exists"), m_detail);
    append->setChecked(s.logAppend);
    append->setToolTip(tr("Off: an existing file of the same name is replaced"));
    grid->addWidget(append, 4, 1);
    connect(append, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().logAppend = v;
        app->scheduleConfigSave();
    });

    m_checkTimer = new QTimer(this);
    m_checkTimer->setSingleShot(true);
    connect(m_checkTimer, &QTimer::timeout, this, &LogSavingDialog::revalidate);

    connect(m_enable, &QCheckBox::toggled, this, [this, app](bool v) {
        app->settings().logEnabled = v;
        setControlsEnabled(v);
        app->scheduleConfigSave();
        revalidate();
    });
    connect(m_folder, &QLineEdit::textChanged, this, [this, app](const QString &v) {
        app->settings().logDir = v;
        app->scheduleConfigSave();
        m_checkTimer->start(400);          // debounce while typing
    });
    connect(m_template, &QLineEdit::textChanged, app, [app](const QString &v) {
        app->settings().logTemplate = v;
        app->scheduleConfigSave();
    });
    connect(m_browse, &QPushButton::clicked, this, [this, app] {
        const QString start = App::effectiveLogDir(app->settings().logDir);
        const QString dir = QFileDialog::getExistingDirectory(this, tr("Choose log folder"), start);
        if (!dir.isEmpty())
            m_folder->setText(QDir::toNativeSeparators(dir));
    });

    root->addSpacing(8);
    auto *note = hintLabel(tr("One plain log file per connection, holding exactly the bytes "
                              "received -- nothing added, no colors, no timestamps. Log files are "
                              "never deleted by UartX. What Claude did is not saved here; use "
                              "Save activity in the Claude tab if you want to keep it."), this);
    note->setWordWrap(true);
    root->addWidget(note);

    auto *close = new QPushButton(tr("Close"), this);
    close->setFixedWidth(90);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    root->addSpacing(8);
    root->addWidget(close, 0, Qt::AlignHCenter);

    setControlsEnabled(s.logEnabled);
    revalidate();
    setMinimumWidth(560);
}

void LogSavingDialog::setControlsEnabled(bool on)
{
    m_detail->setEnabled(on);
}

void LogSavingDialog::revalidate()
{
    if (!m_enable->isChecked()) {
        m_status->clear();
        return;
    }

    QString resolved, error;
    if (validateLogDirectory(m_folder->text(), &resolved, &error)) {
        m_status->setStyleSheet(QStringLiteral("color: #4ecb71;"));
        m_status->setText(tr("Ready — logs will be written to %1")
                              .arg(App::displayPath(resolved)));
    } else {
        m_status->setStyleSheet(QStringLiteral("color: #ff6b6b;"));
        m_status->setText(tr("This folder cannot be used. %1")
                              .arg(error.section(QStringLiteral("\n\n"), 1)));
    }
}

// ---------------------------------------------------------------------------
// Settings > Terminal...
// ---------------------------------------------------------------------------

TerminalOptionsDialog::TerminalOptionsDialog(MainWindow *app)
    : SettingsDialogBase(app, QStringLiteral("Terminal"))
{
    AppSettings &s = app->settings();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 12);

    m_echo = new QCheckBox(tr("Local echo (show the characters you type)"), this);
    m_echo->setChecked(s.localEcho);
    connect(m_echo, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().localEcho = v;
        app->scheduleConfigSave();
    });
    root->addWidget(m_echo);

    m_reconnect = new QCheckBox(tr("Reconnect automatically if the connection drops"), this);
    m_reconnect->setChecked(s.autoReconnect);
    connect(m_reconnect, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().autoReconnect = v;
        app->scheduleConfigSave();
    });
    root->addWidget(m_reconnect);

    auto *eolRow = new QHBoxLayout;
    eolRow->addWidget(new QLabel(tr("Line Ending:"), this));
    m_eol = new QComboBox(this);
    m_eol->addItems(App::EOL_CHOICES);
    m_eol->setCurrentText(App::normaliseLineEnding(s.eol));
    m_eol->setToolTip(tr("Appended to everything you send. None sends the text as typed."));
    connect(m_eol, &QComboBox::currentTextChanged, app, [app](const QString &v) {
        app->settings().eol = v;
        app->scheduleConfigSave();
    });
    eolRow->addWidget(m_eol);
    eolRow->addStretch(1);
    root->addLayout(eolRow);

    root->addSpacing(6);
    root->addWidget(hSeparator(this));
    root->addSpacing(6);

    m_colorize = new QCheckBox(tr("Apply color rules to incoming lines"), this);
    m_colorize->setChecked(s.colorize);
    connect(m_colorize, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().colorize = v;
        app->scheduleConfigSave();
    });
    root->addWidget(m_colorize);
    root->addWidget(hintLabel(tr("Turn this off to see every line in the plain terminal color.\n"
                                 "Filter windows keep working either way."), this));

    // --- optional debugging aids -------------------------------------------
    root->addSpacing(10);
    root->addWidget(hSeparator(this));
    root->addSpacing(6);

    auto *aidsTitle = new QLabel(tr("Debugging aids"), this);
    QFont aidsFont = aidsTitle->font();
    aidsFont.setBold(true);
    aidsTitle->setFont(aidsFont);
    root->addWidget(aidsTitle);
    root->addWidget(hintLabel(tr("All off by default. These change the display only \u2014 the\n"
                                 "session log always records the raw UART data."), this));
    root->addSpacing(4);

    m_timestamps = new QCheckBox(tr("Show timestamps (millisecond precision)"), this);
    m_timestamps->setChecked(s.showTimestamps);
    connect(m_timestamps, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().showTimestamps = v;
        app->scheduleConfigSave();
    });
    root->addWidget(m_timestamps);

    m_direction = new QCheckBox(tr("Show RX / TX indicators"), this);
    m_direction->setChecked(s.showDirection);
    connect(m_direction, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().showDirection = v;
        app->scheduleConfigSave();
    });
    root->addWidget(m_direction);

    m_deviceColors = new QCheckBox(tr("Use the colors the device sends"), this);
    m_deviceColors->setChecked(s.deviceColors);
    m_deviceColors->setToolTip(
        tr("Obey ANSI color codes in the incoming data.\n"
           "A color rule still wins on any line it matches."));
    connect(m_deviceColors, &QCheckBox::toggled, app, [app](bool v) {
        app->settings().deviceColors = v;
        app->scheduleConfigSave();
    });
    root->addWidget(m_deviceColors);

    auto *modeRow = new QHBoxLayout;
    modeRow->addWidget(new QLabel(tr("Display data as:"), this));
    m_displayMode = new QComboBox(this);
    m_displayMode->addItems(LineFormat::modes());
    m_displayMode->setCurrentText(s.displayMode);
    connect(m_displayMode, &QComboBox::currentTextChanged, app, [app](const QString &v) {
        app->settings().displayMode = v;
        app->scheduleConfigSave();
    });
    modeRow->addWidget(m_displayMode);
    modeRow->addStretch(1);
    root->addLayout(modeRow);
    root->addWidget(hintLabel(tr("Applies to lines received from here on."), this));

    root->addSpacing(10);
    auto *close = new QPushButton(tr("Close"), this);
    close->setFixedWidth(90);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    root->addWidget(close, 0, Qt::AlignHCenter);

    setFixedSize(sizeHint());
}

// ---------------------------------------------------------------------------
// Settings > Configurations...
// ---------------------------------------------------------------------------

ConfigurationsDialog::ConfigurationsDialog(MainWindow *app)
    : SettingsDialogBase(app, QStringLiteral("Configurations"))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 12);

    auto *title = new QLabel(tr("A configuration stores the serial settings, terminal options, "
                                "log-saving setup, color rules and filters under one name."), this);
    title->setWordWrap(true);
    root->addWidget(title);
    root->addSpacing(10);

    auto *selectRow = new QHBoxLayout;
    selectRow->addWidget(new QLabel(tr("Configuration:"), this));
    m_configs = new QComboBox(this);
    m_configs->setMinimumWidth(220);
    selectRow->addWidget(m_configs, 1);
    auto *loadBtn = new QPushButton(tr("Load"), this);
    auto *delBtn  = new QPushButton(tr("Delete"), this);
    loadBtn->setFixedWidth(90);
    delBtn->setFixedWidth(90);
    selectRow->addWidget(loadBtn);
    selectRow->addWidget(delBtn);
    root->addLayout(selectRow);

    m_active = hintLabel(QString(), this);
    root->addWidget(m_active);

    connect(loadBtn, &QPushButton::clicked, this, [this, app] {
        app->loadConfigNamed(m_configs->currentText().trimmed());
    });
    connect(delBtn, &QPushButton::clicked, this, [this, app] {
        app->deleteConfigNamed(m_configs->currentText().trimmed());
    });

    root->addSpacing(10);
    root->addWidget(hSeparator(this));
    root->addSpacing(10);

    auto *saveRow = new QHBoxLayout;
    saveRow->addWidget(new QLabel(tr("Save as:"), this));
    m_name = new QLineEdit(this);
    m_name->setMinimumWidth(170);
    m_name->setPlaceholderText(tr("configuration name"));
    saveRow->addWidget(m_name, 1);
    auto *saveBtn = new QPushButton(tr("Save"), this);
    saveBtn->setFixedWidth(90);
    saveRow->addWidget(saveBtn);
    root->addLayout(saveRow);

    root->addWidget(hintLabel(tr("Keep the name to update the loaded configuration, "
                                 "or type a new one to create a copy."), this));

    connect(saveBtn, &QPushButton::clicked, this, [this, app] {
        app->saveConfigNamed(m_name->text().trimmed());
    });
    connect(m_name, &QLineEdit::returnPressed, this, [this, app] {
        app->saveConfigNamed(m_name->text().trimmed());
    });

    root->addSpacing(10);
    root->addWidget(hSeparator(this));
    root->addSpacing(10);

    auto *info = hintLabel(tr("Everything is stored in:\n%1")
                               .arg(App::displayPath(ConfigStore::filePath())), this);
    info->setWordWrap(true);
    info->setTextInteractionFlags(Qt::TextSelectableByMouse);
    root->addWidget(info);

    root->addStretch(1);
    auto *close = new QPushButton(tr("Close"), this);
    close->setFixedWidth(90);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    root->addWidget(close, 0, Qt::AlignHCenter);

    connect(app, &MainWindow::configListChanged, this, &ConfigurationsDialog::refreshList);
    refreshList();
    resize(520, 400);
}

void ConfigurationsDialog::refreshList()
{
    const QStringList names = ConfigStore::configNames();
    const QString active = m_app->activeConfigName();

    QSignalBlocker block(m_configs);
    const QString current = m_configs->currentText();
    m_configs->clear();
    m_configs->addItems(names);
    if (!active.isEmpty() && names.contains(active))
        m_configs->setCurrentText(active);
    else if (names.contains(current))
        m_configs->setCurrentText(current);
    else if (!names.isEmpty())
        m_configs->setCurrentIndex(0);

    m_name->setText(active);
    m_active->setText(active.isEmpty()
                          ? tr("No configuration loaded — the current settings are unsaved.")
                          : tr("Currently loaded: %1").arg(active));
}

// ---------------------------------------------------------------------------
// Settings > Macros...
// ---------------------------------------------------------------------------

MacrosDialog::MacrosDialog(MainWindow *app)
    : SettingsDialogBase(app, QStringLiteral("Macros"))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 12);
    root->addWidget(hintLabel(tr("Each macro becomes a small button in the bar above the Send box; "
                                 "one click sends its command."), this));

    auto *body = new QHBoxLayout;
    root->addLayout(body, 1);

    m_list = new QListWidget(this);
    m_list->setMinimumSize(240, 220);
    body->addWidget(m_list, 1);

    auto *side = new QVBoxLayout;
    body->addLayout(side);
    auto *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight);
    m_name = new QLineEdit(this);
    m_name->setPlaceholderText(tr("e.g. Reset"));
    m_name->setMaxLength(40);
    m_text = new QLineEdit(this);
    m_text->setPlaceholderText(tr("e.g. AT+RST"));
    m_text->setMinimumWidth(240);
    form->addRow(tr("Name:"), m_name);
    form->addRow(tr("Command:"), m_text);
    side->addLayout(form);

    auto *editRow = new QHBoxLayout;
    m_add = new QPushButton(tr("Add"), this);
    m_add->setToolTip(tr("Add the name and command above as a new macro"));
    m_update = new QPushButton(tr("Update"), this);
    m_update->setToolTip(tr("Replace the selected macro with the name and command above"));
    m_delete = new QPushButton(tr("Delete"), this);
    editRow->addWidget(m_add);
    editRow->addWidget(m_update);
    editRow->addWidget(m_delete);
    side->addLayout(editRow);

    auto *moveRow = new QHBoxLayout;
    m_up = new QPushButton(tr("Move up"), this);
    m_down = new QPushButton(tr("Move down"), this);
    moveRow->addWidget(m_up);
    moveRow->addWidget(m_down);
    side->addLayout(moveRow);
    auto *eolHint = hintLabel(tr("The Line Ending from Settings › Terminal\nis added when a macro is sent."),
                              this);
    side->addWidget(eolHint);
    side->addStretch(1);

    auto *close = new QPushButton(tr("Close"), this);
    close->setFixedWidth(90);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    root->addWidget(close, 0, Qt::AlignHCenter);

    connect(m_list, &QListWidget::currentRowChanged, this, &MacrosDialog::loadFields);
    connect(m_add, &QPushButton::clicked, this, [this] {
        const Macro m{ m_name->text().trimmed(), m_text->text() };
        if (!m.isValid()) {
            QMessageBox::warning(this, tr("Macros"), tr("Give the macro a name and a command."));
            return;
        }
        QVector<Macro> list = m_app->settings().macros;
        list.append(m);
        commit(list, list.size() - 1);
    });
    connect(m_update, &QPushButton::clicked, this, [this] {
        const int row = m_list->currentRow();
        const Macro m{ m_name->text().trimmed(), m_text->text() };
        QVector<Macro> list = m_app->settings().macros;
        if (row < 0 || row >= list.size())
            return;
        if (!m.isValid()) {
            QMessageBox::warning(this, tr("Macros"), tr("Give the macro a name and a command."));
            return;
        }
        list[row] = m;
        commit(list, row);
    });
    connect(m_delete, &QPushButton::clicked, this, [this] {
        const int row = m_list->currentRow();
        QVector<Macro> list = m_app->settings().macros;
        if (row < 0 || row >= list.size())
            return;
        list.removeAt(row);
        commit(list, qMin(row, int(list.size()) - 1));
    });
    connect(m_up, &QPushButton::clicked, this, [this] {
        const int row = m_list->currentRow();
        QVector<Macro> list = m_app->settings().macros;
        if (row <= 0 || row >= list.size())
            return;
        list.swapItemsAt(row, row - 1);
        commit(list, row - 1);
    });
    connect(m_down, &QPushButton::clicked, this, [this] {
        const int row = m_list->currentRow();
        QVector<Macro> list = m_app->settings().macros;
        if (row < 0 || row + 1 >= list.size())
            return;
        list.swapItemsAt(row, row + 1);
        commit(list, row + 1);
    });

    reload(m_app->settings().macros.isEmpty() ? -1 : 0);
}

void MacrosDialog::commit(const QVector<Macro> &macros, int select)
{
    m_app->applyMacros(macros);
    reload(select);
}

void MacrosDialog::reload(int select)
{
    const QVector<Macro> &list = m_app->settings().macros;
    {
        QSignalBlocker block(m_list);
        m_list->clear();
        for (const Macro &m : list)
            m_list->addItem(QStringLiteral("%1    —  %2").arg(m.name, m.text));
        m_list->setCurrentRow(select);
    }
    loadFields(m_list->currentRow());
}

void MacrosDialog::loadFields(int row)
{
    const QVector<Macro> &list = m_app->settings().macros;
    const bool valid = row >= 0 && row < list.size();
    if (valid) {
        m_name->setText(list[row].name);
        m_text->setText(list[row].text);
    }
    m_update->setEnabled(valid);
    m_delete->setEnabled(valid);
    m_up->setEnabled(valid && row > 0);
    m_down->setEnabled(valid && row + 1 < list.size());
}

// ---------------------------------------------------------------------------
// Help > About UartX
// ---------------------------------------------------------------------------

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("About ") + App::NAME);
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    resize(680, 660);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 12);

    auto *header = new QHBoxLayout;
    header->setSpacing(14);

    // The logo carries the product name, so there is no separate title label
    // beside it. It is tinted to whatever contrasts with the dialog, so the
    // same transparent asset works on a dark or a light surface.
    //
    // 96 rather than the 190 the old wide wordmark used: this artwork is
    // square, so the width is also the height, and a 190px block would tower
    // over the two lines of text sitting next to it.
    const QPixmap logo = Theme::wordmark(
        Theme::contrastingInk(palette().color(QPalette::Window)), 96);
    if (!logo.isNull()) {
        auto *logoLabel = new QLabel(this);
        logoLabel->setPixmap(logo);
        header->addWidget(logoLabel, 0, Qt::AlignVCenter);
    }

    auto *titleCol = new QVBoxLayout;
    titleCol->addStretch(1);
    auto *sub = new QLabel(App::TAGLINE, this);
    QFont subFont = sub->font();
    subFont.setPointSize(11);
    sub->setFont(subFont);
    titleCol->addWidget(sub);
    auto *ver = new QLabel(tr("Version %1").arg(App::VERSION), this);
    ver->setStyleSheet(QStringLiteral("color: #8a8a8a;"));
    titleCol->addWidget(ver);
    titleCol->addStretch(1);

    header->addLayout(titleCol, 1);
    root->addLayout(header);
    root->addSpacing(14);

    auto *body = new QTextBrowser(this);
    body->setOpenExternalLinks(true);
    body->setFrameShape(QFrame::NoFrame);
    body->setHtml(App::nativeShortcuts(tr(
        "<style>"
        "  h3 { margin-top: 16px; margin-bottom: 4px; }"
        "  p, li { line-height: 145%; }"
        "  code { color: #7fd3ff; }"
        "  td { padding-right: 14px; }"
        "</style>"

        "<p>%1 is a UART debugging and log analysis tool for embedded and firmware "
        "developers. It turns thousands of lines of firmware output into the "
        "information you actually need.</p>"

        "<p>When a log is too busy to read, the usual fix is to remove prints from the "
        "firmware &mdash; which changes the timing and throws away the context that "
        "would have explained the failure. %1 removes that trade. Leave every print "
        "where it is, define a rule for what you are hunting, and watch only those "
        "lines live in a Filter window, while the complete stream keeps being recorded "
        "to disk exactly as the device sent it. You filter the view, never the data.</p>"

        "<p>%1 makes no assumption about how your device formats its messages. Every "
        "color rule and every filter is defined by you, so the same tool suits any "
        "firmware, board or module.</p>"

        "<h3>1. Configure the serial port</h3>"
        "<p>Set the <b>Port</b> and <b>Baud</b> rate in the Connection group of the "
        "ribbon. Use <b>Refresh</b> after plugging in a device to re-scan for ports. "
        "For data bits, parity, stop bits and flow control, open "
        "<i>Settings &rsaquo; Serial port</i>. Settings take effect the next time the "
        "port is opened.</p>"

        "<h3>2. Connect to the device</h3>"
        "<p>Press <b>Connect</b>, or <b>F2</b>. Incoming lines appear immediately and "
        "the status bar shows the connection state and the number of bytes received. "
        "Press <b>Disconnect</b> or <b>F2</b> again to close the port. If the "
        "connection drops, %1 reconnects automatically unless you switch that off.</p>"

        "<h3>3. Send data to the device</h3>"
        "<p>Use the <b>Send</b> box below the terminal: type a command and press "
        "<b>Enter</b> or click <b>Send</b>. What you send is echoed into the terminal "
        "in its own shade so it is easy to pick out from the device's output.</p>"
        "<ul>"
        "<li><b>Up</b> and <b>Down</b> in the Send box recall previously sent "
        "commands. A recalled command stays editable, so you can adjust it before "
        "sending. The history is remembered between runs.</li>"
        "<li>The <b>Line Ending</b> appended to everything you send is chosen under "
        "<i>Settings &rsaquo; Terminal</i>: <b>None</b>, <b>LF</b>, <b>CR</b> or "
        "<b>CRLF</b>.</li>"
        "<li>Typing directly into the terminal still sends individual characters, for "
        "devices that expect keystrokes rather than whole lines.</li>"
        "<li><b>Macros</b> send a saved command with one click. Create them with the "
        "ribbon's <b>Macros...</b> button or <i>Settings &rsaquo; Macros</i>; each one "
        "appears as a small button in the bar just above the Send box. The Line Ending "
        "is appended as for the Send box.</li>"
        "</ul>"

        "<h3>4. Color rules — highlight important lines</h3>"
        "<p>Open <i>Tools &rsaquo; Color rules</i> (<b>Ctrl+R</b>). A rule has a "
        "<b>name</b>, a <b>keyword</b> and a <b>color</b>. Any line containing the "
        "keyword is displayed entirely in that color — for example a rule named "
        "<i>Error</i> with the keyword <code>|E|</code> shown in red.</p>"
        "<ul>"
        "<li>Rules are evaluated top to bottom and the first match wins, so place "
        "specific rules above general ones. Use <b>Move up</b> and <b>Move down</b> to "
        "reorder them.</li>"
        "<li>Clear the <b>On</b> checkbox to switch a rule off without deleting it.</li>"
        "<li>Enable <b>Match case</b> when a keyword such as <code>|E|</code> must not "
        "match <code>|e|</code>.</li>"
        "</ul>"
        "<p>Color rules only change how lines look. They never hide anything.</p>"

        "<h3>5. Filters — show only the lines you want</h3>"
        "<p>Open <i>Tools &rsaquo; Filter window</i> (<b>Ctrl+F</b>). A Filter window "
        "shows a subset of the traffic, chosen two ways:</p>"
        "<ul>"
        "<li><b>Color rules</b> &mdash; tick a rule to show every line it highlights. "
        "The categories you already defined for colouring double as filters, and the "
        "lines keep their colour.</li>"
        "<li><b>Text filters</b> &mdash; tick a filter to show every line containing "
        "its text. A filter of <code>/6/</code> shows only the lines containing "
        "<code>/6/</code>. Use <b>Add</b> to create one; it joins your filter library "
        "and is available in every Filter window.</li>"
        "</ul>"
        "<p>A new window opens with every color rule already ticked, so it starts by "
        "showing every categorised line and you narrow from there. Ticking several "
        "sources combines them: a line is shown if it matches <i>any</i> ticked rule "
        "or filter. Untick everything and the window shows nothing &mdash; what is "
        "ticked is exactly what you see.</p>"
        "<p>Open several Filter windows at once to watch different subsets side by "
        "side; each keeps its own selection. Filters apply to incoming lines only: a "
        "window starts empty and follows the live stream, which keeps it responsive on "
        "long captures.</p>"
        "<p><b>Search captured lines</b> looks through what a Filter window has already "
        "collected, rather than changing what it collects. Typing in the box jumps to "
        "the first match and pauses follow-live so the results stay put; "
        "<b>Previous</b> and <b>Next</b> step through them, wrapping around at the "
        "ends. Clearing the box resumes following the live stream.</p>"

        "<h3>Optional debugging aids</h3>"
        "<p>These live under <i>Settings &rsaquo; Terminal</i> rather than the ribbon, "
        "and are all off until you turn them on:</p>"
        "<ul>"
        "<li><b>Timestamps</b> — prefix each line with the time it arrived, to the "
        "millisecond.</li>"
        "<li><b>RX / TX indicators</b> — label each line with its direction, so "
        "sent and received data are unambiguous.</li>"
        "<li><b>Display data as</b> — show the traffic as <b>ASCII</b>, as "
        "<b>HEX</b>, or as <b>HEX + ASCII</b> side by side for inspecting binary "
        "protocols.</li>"
        "</ul>"
        "<p>All three affect the display only. The session log always records the raw "
        "UART data, and colour rules and filters always match against the raw text, so "
        "switching to hex never changes which lines match.</p>"

        "<h3>6. Save UART logs</h3>"
        "<p>Log saving is off until you enable it. Open "
        "<i>Settings &rsaquo; Log saving</i>, tick <b>Save incoming UART data to a log "
        "file</b> and choose a destination folder — leave it blank to use the default "
        "location. The dialog confirms whether the folder can be written to, and %1 "
        "reports a clear error if the location becomes unusable when you connect.</p>"
        "<p>A new file is created each time the port is opened. The file name may "
        "include <code>&amp;Y</code> year, <code>&amp;M</code> month, <code>&amp;D</code> "
        "day, <code>&amp;T</code> time and <code>&amp;H</code> port. Use "
        "<i>Session &rsaquo; Open log folder</i> to reach them.</p>"
        "<p>The log holds the data received from the device and nothing else: no "
        "timestamps, direction markers, hex formatting or colours, and no data you "
        "sent. That keeps a capture faithful to what came down the wire and readable "
        "by other tools.</p>"

        "<h3>7. Save filtered output</h3>"
        "<p>Each Filter window has its own <b>Save output</b> button, which writes "
        "everything currently shown in that window to a file of your choosing. This is "
        "independent of the session log, so you can capture just the lines matching a "
        "filter without recording the full stream.</p>"
        "<p>The file opens with a header recording exactly which settings produced it "
        "&mdash; the port and baud rate, the colour rules and text filters that were "
        "ticked, any quick-find text, and the line count &mdash; so a saved extract "
        "stays meaningful on its own.</p>"

        "<h3>8. Manage configurations</h3>"
        "<p>A configuration is a named snapshot of the serial settings, terminal "
        "options, log-saving setup, color rules, filters and macros.</p>"
        "<ul>"
        "<li>Choose a configuration in the ribbon and press <b>Load</b> to apply it. "
        "The name box is filled in with the loaded name.</li>"
        "<li>Change anything you like, then press <b>Save</b> to write the changes back "
        "to that same configuration.</li>"
        "<li>To keep the original and branch off, type a different name before pressing "
        "<b>Save</b>.</li>"
        "<li><b>Delete</b> removes the selected configuration.</li>"
        "</ul>"
        "<p>Your current settings are also saved automatically and restored the next "
        "time %1 starts, whether or not they belong to a named configuration. If you "
        "changed color rules, filters or macros, closing %1 asks whether to save them "
        "to the loaded configuration or under a new name.</p>"

        "<h3>Keyboard shortcuts</h3>"
        "<table>"
        "<tr><td><b>F2</b></td><td>Connect or disconnect</td></tr>"
        "<tr><td><b>Ctrl+R</b></td><td>Color rules</td></tr>"
        "<tr><td><b>Ctrl+F</b></td><td>New filter window</td></tr>"
        "<tr><td><b>Ctrl+L</b></td><td>Clear the screen</td></tr>"
        "<tr><td><b>Ctrl+C</b></td><td>Copy the selected text</td></tr>"
        "</table>"
        "<p>Right-clicking the terminal also copies the selection. The ribbon can be "
        "collapsed with the small arrow at its right-hand edge.</p>"

        "<h3>Support</h3>"
        "<p>For questions, problems or feature requests, contact "
        "<a href=\"mailto:%2\">%2</a>.</p>"
        "<p style=\"color:#8a8f98;\">%1 %3 &middot; &copy; %4 %5 &middot; Built with Qt %6</p>"
        ).arg(App::NAME, App::SUPPORT_EMAIL, App::VERSION, App::YEAR, App::DEVELOPER,
              QStringLiteral(QT_VERSION_STR))));
    root->addWidget(body, 1);

    auto *close = new QPushButton(tr("Close"), this);
    close->setFixedWidth(90);
    connect(close, &QPushButton::clicked, this, &QDialog::close);
    root->addSpacing(8);
    root->addWidget(close, 0, Qt::AlignHCenter);
}

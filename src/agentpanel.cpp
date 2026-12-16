#include "agentpanel.h"
#include "appconstants.h"

#include <QComboBox>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {

QLabel *sectionTitle(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    QFont f = l->font();
    f.setBold(true);
    l->setFont(f);
    return l;
}

QString seqSpan(const QVector<quint64> &seqs)
{
    if (seqs.isEmpty())
        return QString();
    if (seqs.size() == 1)
        return QStringLiteral("#%1").arg(seqs.first());
    return QStringLiteral("#%1–#%2").arg(seqs.first()).arg(seqs.last());
}

QString hhmmss(const QDateTime &t)
{
    return t.toString(QStringLiteral("HH:mm:ss"));
}

/// The colour findings stand out in, distinct from requests and events.
const char *const FINDING_COLOR = "#c3a6ff";

const char *const VIEW_NAME_PROPERTY = "agentViewName";

} // namespace

AgentPanel::AgentPanel(QWidget *parent)
    : QWidget(parent)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(10, 10, 10, 10);
    root->setSpacing(6);

    // --- header: who, and the two things the user can do about it -----------
    m_header = new QLabel(this);
    m_header->setWordWrap(true);
    m_header->setTextFormat(Qt::RichText);
    root->addWidget(m_header);

    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(6);
    m_releaseBtn = new QPushButton(tr("Release Claude"), this);
    m_releaseBtn->setToolTip(tr("Stop the AI agent from reading or changing anything in UartX.\n"
                                "The port stays open and the log keeps running."));
    connect(m_releaseBtn, &QPushButton::clicked, this, &AgentPanel::releaseRequested);
    buttons->addWidget(m_releaseBtn);
    buttons->addStretch(1);
    auto *save = new QPushButton(tr("Save activity..."), this);
    save->setToolTip(tr("Write everything listed here -- findings, and every request with the "
                        "lines it returned -- to a file of your choice. Nothing is saved "
                        "unless you ask."));
    connect(save, &QPushButton::clicked, this, &AgentPanel::saveReportRequested);
    buttons->addWidget(save);
    root->addLayout(buttons);

    auto *split = new QSplitter(Qt::Vertical, this);
    split->setChildrenCollapsible(false);

    // --- timeline -----------------------------------------------------------
    auto *timeBox = new QWidget(split);
    auto *timeLayout = new QVBoxLayout(timeBox);
    timeLayout->setContentsMargins(0, 0, 0, 0);
    timeLayout->addWidget(sectionTitle(tr("What Claude did"), timeBox));
    m_list = new QListWidget(timeBox);
    m_list->setWordWrap(true);
    m_list->setAlternatingRowColors(true);
    m_list->setTextElideMode(Qt::ElideRight);
    timeLayout->addWidget(m_list, 1);

    // --- details ------------------------------------------------------------
    auto *detailBox = new QWidget(split);
    auto *detailLayout = new QVBoxLayout(detailBox);
    detailLayout->setContentsMargins(0, 0, 0, 0);
    auto *detailRow = new QHBoxLayout;
    m_detailTitle = sectionTitle(tr("Select an entry above to see the lines behind it"), detailBox);
    m_detailTitle->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    detailRow->addWidget(m_detailTitle, 1);
    m_viewPicker = new QComboBox(detailBox);
    m_viewPicker->setToolTip(tr("Claude's live views: each shows only the lines matching what "
                                "Claude is looking for, as they arrive"));
    m_viewPicker->hide();
    detailRow->addWidget(m_viewPicker);
    detailLayout->addLayout(detailRow);

    m_details = new QStackedWidget(detailBox);
    m_lines = new QPlainTextEdit(m_details);
    m_lines->setReadOnly(true);
    m_lines->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_lines->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_details->addWidget(m_lines);
    detailLayout->addWidget(m_details, 1);

    split->addWidget(timeBox);
    split->addWidget(detailBox);
    split->setStretchFactor(0, 1);
    split->setStretchFactor(1, 1);
    root->addWidget(split, 1);

    connect(m_list, &QListWidget::currentRowChanged, this, &AgentPanel::showItem);
    // Selection can change without the current row moving -- keyboard
    // extension, accessibility tools -- and the details must follow it.
    connect(m_list, &QListWidget::itemSelectionChanged, this, [this] {
        const QList<QListWidgetItem *> sel = m_list->selectedItems();
        if (!sel.isEmpty())
            showItem(m_list->row(sel.first()));
    });
    connect(m_viewPicker, qOverload<int>(&QComboBox::activated), this, [this](int i) {
        const int at = m_viewPicker->itemData(i).toInt();
        if (at >= 0 && at < m_views.size() && m_views[at])
            showView(m_views[at]);
    });

    refreshHeader();
}

void AgentPanel::setAgentName(const QString &displayName)
{
    m_agent = displayName;
    m_releaseBtn->setText(tr("Release %1").arg(displayName));
    refreshHeader();
}

void AgentPanel::setInControl(bool inControl)
{
    m_inControl = inControl;
    refreshHeader();
}

void AgentPanel::refreshHeader()
{
    const QString badge =
        QStringLiteral("<span style='background:#6f42c1; color:white;'>&nbsp;AI&nbsp;</span>&nbsp; ");
    const QString who = m_agent.toHtmlEscaped();
    QString text;
    if (m_inControl)
        text = tr("<b>%1 is connected to this UartX.</b> It asks UartX for specific lines instead of "
                  "reading the whole log. Everything it looked at, and everything it concluded, is "
                  "listed below. <i>Release %1</i> disconnects it; the port and log keep running.")
                   .arg(who);
    else if (m_items.isEmpty())
        text = tr("<b>%1 is not connected.</b> When an AI agent such as Claude Code connects, "
                  "everything it looks at and concludes is listed here.")
                   .arg(who);
    else
        text = tr("<b>%1 is not connected.</b> Below is what it did earlier in this session.")
                   .arg(who);
    m_header->setText(badge + text);
    m_releaseBtn->setVisible(m_inControl);
}

void AgentPanel::append(Item item)
{
    QString label;
    QFont font = m_list->font();
    QColor color;
    switch (item.kind) {
    case Kind::Activity:
    case Kind::View:
        label = QStringLiteral("%1  %2 %3").arg(hhmmss(item.when), m_agent, item.text);
        break;
    case Kind::Finding: {
        // The first line is the headline; the whole text is one click away.
        QString head = item.text.section(QLatin1Char('\n'), 0, 0).trimmed();
        if (head.size() > 160)
            head = head.left(157) + QStringLiteral("...");
        label = tr("%1  Finding: %2").arg(hhmmss(item.when), head);
        font.setBold(true);
        color = QColor(QString::fromLatin1(FINDING_COLOR));
        break;
    }
    case Kind::Event:
        label = QStringLiteral("%1  %2").arg(hhmmss(item.when), item.text);
        font.setItalic(true);
        color = QColor(App::TERM_META);
        break;
    }

    auto *row = new QListWidgetItem(label, m_list);
    row->setFont(font);
    if (color.isValid())
        row->setForeground(color);
    switch (item.kind) {
    case Kind::Activity:
        row->setToolTip(item.seqs.isEmpty()
                            ? tr("No log lines were sent for this request")
                            : tr("Click to see the %1 line(s) sent (%2)")
                                  .arg(item.seqs.size()).arg(seqSpan(item.seqs)));
        break;
    case Kind::Finding:
        row->setToolTip(tr("Click to read the whole finding"));
        break;
    case Kind::View:
        row->setToolTip(tr("Click to watch this view live"));
        break;
    case Kind::Event:
        break;
    }
    m_items.append(std::move(item));
    m_list->scrollToBottom();
    refreshHeader();
}

void AgentPanel::addActivity(const QString &sentence, const QVector<quint64> &seqs)
{
    append({ Kind::Activity, QDateTime::currentDateTime(), sentence, seqs, nullptr });
}

void AgentPanel::addFinding(const QString &text)
{
    append({ Kind::Finding, QDateTime::currentDateTime(), text, {}, nullptr });
    // A finding is what the user is waiting for: show it straight away.
    m_list->setCurrentRow(m_items.size() - 1);
}

void AgentPanel::addEvent(const QString &sentence)
{
    append({ Kind::Event, QDateTime::currentDateTime(), sentence, {}, nullptr });
}

void AgentPanel::addView(QWidget *view, const QString &name, const QString &sentence)
{
    view->setProperty(VIEW_NAME_PROPERTY, name);
    m_details->addWidget(view);
    m_views.append(view);
    refreshViewList();
    append({ Kind::View, QDateTime::currentDateTime(), sentence, {}, view });
    m_list->setCurrentRow(m_items.size() - 1);
}

void AgentPanel::removeView(QWidget *view)
{
    if (m_details->indexOf(view) >= 0) {
        const bool wasShown = m_details->currentWidget() == view;
        m_details->removeWidget(view);
        view->hide();     // still a child here until it is deleted
        if (wasShown) {
            m_details->setCurrentWidget(m_lines);
            m_lines->setPlainText(tr("This view was closed."));
            m_detailTitle->setText(tr("View closed"));
        }
    }
    m_views.removeAll(QPointer<QWidget>(view));
    refreshViewList();
}

void AgentPanel::showView(QWidget *view)
{
    if (!view || m_details->indexOf(view) < 0)
        return;
    m_details->setCurrentWidget(view);
    const QString name = view->property(VIEW_NAME_PROPERTY).toString();
    m_detailTitle->setText(tr("Live view: %1").arg(name));
    const int at = m_views.indexOf(QPointer<QWidget>(view));
    const int pick = m_viewPicker->findData(at);
    if (pick >= 0) {
        QSignalBlocker block(m_viewPicker);
        m_viewPicker->setCurrentIndex(pick);
    }
}

void AgentPanel::refreshViewList()
{
    // Closed views leave null pointers behind; drop them first.
    m_views.removeAll(QPointer<QWidget>());
    QSignalBlocker block(m_viewPicker);
    m_viewPicker->clear();
    for (int i = 0; i < m_views.size(); ++i)
        m_viewPicker->addItem(tr("View: %1").arg(m_views[i]->property(VIEW_NAME_PROPERTY).toString()), i);
    m_viewPicker->setVisible(!m_views.isEmpty());
}

void AgentPanel::showItem(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const Item &it = m_items[row];
    switch (it.kind) {
    case Kind::View:
        if (it.view && m_details->indexOf(it.view) >= 0) {
            showView(it.view);
            return;
        }
        m_detailTitle->setText(tr("View closed"));
        m_lines->setPlainText(tr("This view has been closed. %1 %2").arg(m_agent, it.text));
        break;
    case Kind::Finding:
        m_detailTitle->setText(tr("Finding, %1").arg(hhmmss(it.when)));
        m_lines->setPlainText(it.text);
        break;
    case Kind::Event:
        m_detailTitle->setText(hhmmss(it.when));
        m_lines->setPlainText(it.text);
        break;
    case Kind::Activity:
        if (it.seqs.isEmpty()) {
            m_detailTitle->setText(tr("No lines sent"));
            m_lines->setPlainText(tr("No log lines were sent for this request: %1 %2")
                                      .arg(m_agent, it.text));
            break;
        }
        m_detailTitle->setText(tr("Lines %1 was sent (%2)").arg(m_agent, seqSpan(it.seqs)));
        {
            const QStringList lines = m_fetch ? m_fetch(it.seqs) : QStringList();
            m_lines->setPlainText(lines.isEmpty()
                                      ? tr("These lines (%1) are no longer held in memory.")
                                            .arg(seqSpan(it.seqs))
                                      : lines.join(QLatin1Char('\n')));
        }
        break;
    }
    m_details->setCurrentWidget(m_lines);
}

QString AgentPanel::reportMarkdown(const QString &sessionLine) const
{
    QString md;
    md += QStringLiteral("# UartX — %1 activity\n\n").arg(m_agent);
    md += QStringLiteral("%1\n\n").arg(sessionLine);
    md += QStringLiteral("Written %1. %2 asked UartX for specific lines rather than reading the "
                         "whole log; this lists what it concluded and exactly what it was sent.\n\n")
              .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")), m_agent);

    md += QStringLiteral("## Findings\n\n");
    bool anyFinding = false;
    for (const Item &it : m_items) {
        if (it.kind != Kind::Finding)
            continue;
        anyFinding = true;
        md += QStringLiteral("**%1**\n\n%2\n\n").arg(hhmmss(it.when), it.text);
    }
    if (!anyFinding)
        md += QStringLiteral("_None recorded._\n\n");

    md += QStringLiteral("## Timeline\n\n");
    for (const Item &it : m_items) {
        if (it.kind == Kind::Finding) {
            md += QStringLiteral("- %1 — finding (above)\n").arg(hhmmss(it.when));
            continue;
        }
        if (it.kind == Kind::Event) {
            md += QStringLiteral("- %1 — %2\n").arg(hhmmss(it.when), it.text);
            continue;
        }
        md += QStringLiteral("- %1 — %2 %3\n").arg(hhmmss(it.when), m_agent, it.text);
        if (it.seqs.isEmpty() || !m_fetch)
            continue;
        const QStringList lines = m_fetch(it.seqs);
        if (lines.isEmpty())
            continue;
        md += QStringLiteral("\n  ```\n");
        for (const QString &l : lines)
            md += QStringLiteral("  %1\n").arg(l);
        md += QStringLiteral("  ```\n");
    }
    return md;
}

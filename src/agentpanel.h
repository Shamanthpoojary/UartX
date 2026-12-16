#ifndef AGENTPANEL_H
#define AGENTPANEL_H

#include <QDateTime>
#include <QPointer>
#include <QVector>
#include <QWidget>
#include <functional>

class QComboBox;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;

/// The one "Claude" tab: everything an AI agent did in this UartX, in words a
/// person who has never read a UART log can follow, in a single place.
///
///   Timeline   when Claude came in, every request it made, every finding it
///              wrote and every view it opened -- in the order they happened
///   Details    whatever is selected above: the exact lines a request was
///              sent, a finding in full, or one of Claude's live views
///
/// Claude's views live here, not in tabs of their own, so the AI side of the
/// window is always exactly one tab. Nothing is hidden or summarised away:
/// the details pane shows precisely the lines the agent received.
///
/// The tab can be closed and brought back (Tools > Claude activity, or the
/// ribbon), and the user can release the agent from it at any time.
class AgentPanel : public QWidget
{
    Q_OBJECT

public:
    /// Fetches the lines with these seq numbers as display text, in order.
    using LineFetcher = std::function<QStringList(const QVector<quint64> &seqs)>;

    explicit AgentPanel(QWidget *parent = nullptr);

    void setAgentName(const QString &displayName);
    /// Whether an agent currently controls this UartX; shows or hides the
    /// Release button and says which in the header.
    void setInControl(bool inControl);
    bool inControl() const { return m_inControl; }
    void setLineFetcher(LineFetcher fetch) { m_fetch = std::move(fetch); }

    void addActivity(const QString &sentence, const QVector<quint64> &seqs);
    void addFinding(const QString &text);
    /// A line in the timeline that is about the user or the app, not the
    /// agent: "You released Claude", "Claude took over".
    void addEvent(const QString &sentence);

    /// One of the agent's live views. It is shown in the details pane, picked
    /// from the timeline or the view list; the panel takes it as a child.
    void addView(QWidget *view, const QString &name, const QString &sentence);
    /// Takes a view out (it was closed). The caller deletes it.
    void removeView(QWidget *view);
    void showView(QWidget *view);

    bool isEmpty() const { return m_items.isEmpty(); }

    /// The whole panel as a Markdown report: findings, then every request
    /// with the lines it returned.
    QString reportMarkdown(const QString &sessionLine) const;

signals:
    void saveReportRequested();
    void releaseRequested();

private:
    enum class Kind { Activity, Finding, Event, View };
    struct Item
    {
        Kind             kind = Kind::Activity;
        QDateTime        when;
        QString          text;
        QVector<quint64> seqs;
        QPointer<QWidget> view;
    };

    void append(Item item);
    void showItem(int row);
    void refreshHeader();
    void refreshViewList();

    QLabel         *m_header     = nullptr;
    QPushButton    *m_releaseBtn = nullptr;
    QListWidget    *m_list       = nullptr;
    QLabel         *m_detailTitle = nullptr;
    QComboBox      *m_viewPicker = nullptr;
    QStackedWidget *m_details    = nullptr;
    QPlainTextEdit *m_lines      = nullptr;
    QString         m_agent      = QStringLiteral("Claude");
    bool            m_inControl  = false;
    QVector<Item>   m_items;
    QVector<QPointer<QWidget>> m_views;
    LineFetcher     m_fetch;
};

#endif // AGENTPANEL_H

// Scrabble Dict: an offline prefix word finder for Kindle.
// The power-event handling and sleep-frame protocol follow Kobalt's Kindle
// host (MIT, Copyright (c) 2026 Nico Verbruggen). See LICENSE.kobalt.
#include "words.h"
#include "../kindle/qpa/sleep_frame.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QFontDatabase>
#include <QMouseEvent>
#include <QPainter>
#include <QProcess>
#include <QTimer>
#include <QWidget>
#include <QWindow>
#include <algorithm>
#include <csignal>
#include <functional>
#include <utility>
#include <vector>

namespace {

// Everything is drawn on one widget. Layout units are pixels on a 1264 pixel
// wide Colorsoft panel and scale with the real width.
class Finder final : public QWidget
{
public:
    Finder(const Words &words, const Definitions &definitions)
        : words_(words), definitions_(definitions),
          printedCount_(words.countUpTo(Words::printedLongest))
    { setAttribute(Qt::WA_OpaquePaintEvent);
    }

    void startPowerBridge(const QString &program)
    {
        connect(&bridge_, &QProcess::readyReadStandardOutput, this, [this] {
            while (bridge_.canReadLine())
                powerEvent(bridge_.readLine().trimmed());
        });
        connect(&bridge_, &QProcess::started, this, [this] {
            const auto directory = qEnvironmentVariable("KOBALT_KINDLE_RUN_DIR");
            QFile pid(directory + QStringLiteral("/bridge.pid"));
            if (!directory.isEmpty() && pid.open(QIODevice::WriteOnly))
                pid.write(QByteArray::number(bridge_.processId()) + '\n');
        });
        // Without the bridge the app cannot see sleep or USB events. Leave
        // and give the screen back to the stock interface.
        connect(&bridge_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
                fail("power bridge could not start");
        });
        connect(&bridge_, &QProcess::finished, this, [this] { fail("power bridge stopped"); });
        QTimer::singleShot(12000, this, [this] {
            if (!bridgeReady_)
                fail("power bridge did not become ready");
        });
        bridge_.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        bridge_.start(program, {});
    }

    void stopPowerBridge()
    {
        bridge_.disconnect(this);
        if (bridge_.state() == QProcess::NotRunning)
            return;
        bridge_.closeWriteChannel();
        if (!bridge_.waitForFinished(500)) {
            bridge_.kill();
            bridge_.waitForFinished(200);
        }
    }

    void setQuery(const QByteArray &text)
    {
        const QByteArray query = Words::normalize(text);
        // Letters added to a Contains search can only remove results.
        if (match_ == Words::Match::Contains && query_.size() >= Words::minimumContains
            && query.startsWith(query_))
            results_ = words_.narrow(results_, query);
        else
            results_ = words_.search(query, match_, longest_);
        query_ = query;
        offset_ = 0;
        updateSearch();
    }

    void setMatch(Words::Match match)
    {
        match_ = match;
        results_ = words_.search(query_, match_, longest_);
        offset_ = 0;
        updateSearch();
    }

    // Switch between the printed dictionary's lengths and every word.
    void setAllLengths(bool all)
    {
        longest_ = all ? Words::maximumQuery : Words::printedLongest;
        setMatch(match_);
    }

    void showAbout(bool about)
    {
        about_ = about;
        update();
    }

    void showDefinition(int word)
    {
        word_ = word;
        fullRefresh();
        update();
    }

    void showHelp(bool help)
    {
        help_ = help;
        if (help && helpPages_.empty())
            selectList(0);
        fullRefresh();
        update();
    }

    void selectList(int list, int page = 0)
    {
        list_ = qBound(0, list, int(std::size(lists)) - 1);
        buildHelpPages();
        helpPage_ = qBound(0, page, int(helpPages_.size()) - 1);
        update();
    }

    // Redraw only what typing and paging change, between the header and the
    // keyboard, so the e-ink panel has less to refresh.
    void updateSearch()
    {
        const qreal scale = width() / 1264.0;
        const int top = 140, bottom = keyboardTop(qRound(height() / scale));
        update(0, int(top * scale), width(), int((bottom - top) * scale));
    }

    bool failed() const { return failed_; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        const auto generation = windowHandle()
                ? windowHandle()->property("kobalt.sleepRequested").toULongLong()
                : 0;
        buttons_.clear();
        {
            QPainter painter(this);
            painter.fillRect(rect(), Qt::white);
            const qreal scale = width() / 1264.0;
            painter.scale(scale, scale);
            const int height = qRound(this->height() / scale);
            if (sleeping_)
                paintSleep(painter, height);
            else if (word_ >= 0)
                paintDefinition(painter, height);
            else if (about_)
                paintAbout(painter, height);
            else if (help_)
                paintHelp(painter, height);
            else
                paintFinder(painter, height);
        }
        if (sleeping_ && windowHandle())
            kindle::sleepFramePainted(*windowHandle(), generation);
    }

    void mousePressEvent(QMouseEvent *event) override { press(event->position()); }

    // Fast typing on the touch panel arrives as a double click.
    void mouseDoubleClickEvent(QMouseEvent *event) override { press(event->position()); }

private:
    struct WordList
    {
        const char *label;
        const char *title;
        char letter;
        bool withoutU;
        int longest;
    };

    static constexpr WordList lists[] = {
        { "2", "2 letter words", 0, false, 2 },
        { "J", "Words with J", 'J', false, 6 },
        { "Q", "Words with Q", 'Q', false, 6 },
        { "X", "Words with X", 'X', false, 6 },
        { "Z", "Words with Z", 'Z', false, 6 },
        { "K", "Words with K", 'K', false, 6 },
        { "V", "Words with V", 'V', false, 6 },
        { "Q no U", "Q without U", 'Q', true, 6 },
    };

    // One line of a help page: a length heading or up to helpColumns words.
    struct HelpLine
    {
        QString heading;
        std::vector<std::pair<int, int>> words; // column, word index
    };

    static constexpr int helpColumns = 8, helpRowHeight = 44, helpTop = 340, helpFooter = 130;

    int helpRows() const
    {
        const qreal scale = width() / 1264.0;
        return qMax(3, (qRound(height() / scale) - helpTop - helpFooter) / helpRowHeight);
    }

    // Split the current list into pages. Words read down each column, and a
    // length that continues onto the next page repeats its heading.
    void buildHelpPages()
    {
        const WordList &list = lists[list_];
        const std::vector<int> found = words_.containing(list.letter, 2, list.longest, list.withoutU);
        const int rows = helpRows();
        helpPages_.clear();
        helpPages_.emplace_back();
        size_t start = 0;
        while (start < found.size()) {
            const size_t length = words_.at(found[start]).size();
            size_t end = start;
            while (end < found.size() && words_.at(found[end]).size() == length)
                ++end;
            for (bool continued = false; start < end; continued = true) {
                if (rows - int(helpPages_.back().size()) < 2)
                    helpPages_.emplace_back();
                auto &page = helpPages_.back();
                page.push_back({ QStringLiteral("%1 letters%2")
                                         .arg(length)
                                         .arg(continued ? " (continued)" : ""),
                                 {} });
                const int room = rows - int(page.size());
                const int count = qMin(int(end - start), room * helpColumns);
                const int used = (count + helpColumns - 1) / helpColumns;
                const size_t first = page.size();
                page.resize(first + size_t(used));
                for (int i = 0; i < count; ++i)
                    page[first + size_t(i % used)].words.push_back({ i / used, found[start + size_t(i)] });
                start += size_t(count);
            }
        }
    }

    void paintHelp(QPainter &painter, int height)
    {
        painter.setPen(Qt::black);
        painter.setFont(font(52, true));
        painter.drawText(QRect(36, 24, 900, 100), Qt::AlignVCenter, lists[list_].title);
        button(painter, QRect(1040, 34, 188, 84), "Back", 36, [this] { showHelp(false); });

        int left = 36;
        for (int i = 0; i < int(std::size(lists)); ++i) {
            const int tabWidth = i == int(std::size(lists)) - 1 ? 212 : 130;
            const QRect area(left, 146, tabWidth, 96);
            tab(painter, area, lists[i].label, i == list_, [this, i] { selectList(i); });
            left += tabWidth + 10;
        }

        painter.setPen(Qt::black);
        painter.setFont(font(28));
        painter.drawText(QRect(40, 262, 1184, 44), Qt::AlignVCenter,
                         lists[list_].longest == 2
                                 ? "All of them, from the ENABLE word list"
                                 : "2 to 6 letters, from the ENABLE word list");
        painter.fillRect(QRect(36, 316, 1192, 3), Qt::black);

        const auto &page = helpPages_[size_t(helpPage_)];
        for (size_t row = 0; row < page.size(); ++row) {
            const int y = helpTop + int(row) * helpRowHeight;
            painter.setPen(Qt::black);
            if (!page[row].heading.isEmpty()) {
                painter.setFont(font(28, true));
                painter.drawText(QRect(40, y, 1184, helpRowHeight), Qt::AlignVCenter, page[row].heading);
                continue;
            }
            painter.setFont(font(26));
            for (const auto &[column, index] : page[row].words) {
                const auto word = words_.at(index);
                const QRect cell(40 + column * 149, y, 149, helpRowHeight);
                painter.drawText(cell, Qt::AlignVCenter,
                                 QString::fromLatin1(word.data(), qsizetype(word.size())));
                buttons_.push_back({ cell, [this, index = index] { showDefinition(index); } });
            }
        }

        const int pages = int(helpPages_.size());
        button(painter, QRect(36, height - 112, 384, 84), "‹ Previous", 36,
               [this] { selectList(list_, helpPage_ - 1); }, helpPage_ > 0);
        painter.setPen(Qt::black);
        painter.setFont(font(32));
        painter.drawText(QRect(420, height - 112, 424, 84), Qt::AlignCenter,
                         QStringLiteral("Page %1 of %2").arg(helpPage_ + 1).arg(pages));
        button(painter, QRect(844, height - 112, 384, 84), "Next ›", 36,
               [this] { selectList(list_, helpPage_ + 1); }, helpPage_ + 1 < pages);
    }

    struct Button
    {
        QRect area;
        std::function<void()> action;
    };

    void press(const QPointF &position)
    {
        if (sleeping_)
            return;
        activity();
        const qreal scale = width() / 1264.0;
        const QPoint point = (position / scale).toPoint();
        for (const auto &button : buttons_) {
            if (button.area.contains(point)) {
                const auto action = button.action;
                action();
                return;
            }
        }
    }

    static constexpr int keyHeight = 132, keyGap = 10;

    static int keyboardTop(int height) { return height - 3 * (keyHeight + keyGap) - 14; }

    static QFont font(int pixels, bool bold = false)
    {
        QFont f(QStringLiteral("IBM Plex Sans"));
        f.setPixelSize(pixels);
        f.setBold(bold);
        return f;
    }

    void button(QPainter &painter, const QRect &area, const QString &label, int pixels,
                std::function<void()> action, bool enabled = true)
    {
        painter.setPen(QPen(enabled ? Qt::black : QColor(170, 170, 170), 3));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(area, 14, 14);
        painter.setFont(font(pixels, true));
        painter.drawText(area, Qt::AlignCenter, label);
        if (enabled)
            buttons_.push_back({ area, std::move(action) });
    }

    // A button that is filled black while selected.
    void tab(QPainter &painter, const QRect &area, const QString &label, bool selected,
             std::function<void()> action)
    {
        button(painter, area, label, 38, std::move(action));
        if (!selected)
            return;
        painter.setBrush(Qt::black);
        painter.drawRoundedRect(area, 14, 14);
        painter.setPen(Qt::white);
        painter.drawText(area, Qt::AlignCenter, label);
    }

    void paintFinder(QPainter &painter, int height)
    {
        painter.setPen(Qt::black);
        painter.setFont(font(60, true));
        painter.drawText(QRect(36, 24, 560, 100), Qt::AlignVCenter, "Scrabble Dict");
        button(painter, QRect(620, 34, 190, 84), "Help", 36, [this] { showHelp(true); });
        button(painter, QRect(830, 34, 190, 84), "About", 36, [this] { showAbout(true); });
        button(painter, QRect(1040, 34, 188, 84), "Exit", 36, [this] { close(); });

        painter.setPen(QPen(Qt::black, 4));
        painter.drawRoundedRect(QRect(36, 148, 980, 130), 16, 16);
        const QRect field(64, 148, 930, 130);
        if (query_.isEmpty()) {
            painter.setPen(QColor(110, 110, 110));
            painter.setFont(font(48));
            painter.drawText(field, Qt::AlignVCenter, match_ == Words::Match::Starts       ? "Type the start of a word"
                             : match_ == Words::Match::Contains ? "Type letters inside a word"
                                                                : "Type the end of a word");
        } else {
            fitText(painter, field, QString::fromLatin1(query_), 76, true);
        }
        button(painter, QRect(1036, 148, 192, 130), "Clear", 40, [this] { clear(); },
               !query_.isEmpty());

        const std::pair<const char *, Words::Match> modes[] = {
            { "Starts", Words::Match::Starts },
            { "Contains", Words::Match::Contains },
            { "Ends", Words::Match::Ends },
        };
        for (int i = 0; i < 3; ++i) {
            const QRect area(36 + i * 314, 292, 300, 80);
            const Words::Match match = modes[i].second;
            tab(painter, area, modes[i].first, match == match_,
                [this, match] { setMatch(match); });
        }
        const bool all = longest_ == Words::maximumQuery;
        button(painter, QRect(990, 292, 238, 80), all ? "All sizes" : "2–8", 38,
               [this, all] { setAllLengths(!all); });
        paintResults(painter, 384, keyboardTop(height) - 16);
        paintKeyboard(painter, keyboardTop(height));
    }

    void fitText(QPainter &painter, const QRect &area, const QString &text, int pixels, bool bold)
    {
        QFont f = font(pixels, bold);
        const int natural = QFontMetrics(f).horizontalAdvance(text);
        if (natural > area.width())
            f.setPixelSize(qMax(16, pixels * area.width() / natural));
        painter.setPen(Qt::black);
        painter.setFont(f);
        painter.drawText(area, Qt::AlignVCenter, text);
    }

    void paintResults(QPainter &painter, int top, int bottom)
    {
        const int total = int(results_.size());
        const int rowHeight = 66, columns = 3, footer = 96;
        const int rows = qMax(1, (bottom - top - 60 - footer) / rowHeight);
        const int page = rows * columns;
        const bool more = total > page;

        const bool all = longest_ == Words::maximumQuery;
        QString status;
        if (query_.isEmpty())
            status = QStringLiteral("%1 words%2, offline")
                             .arg(QLocale(QLocale::English).toString(all ? words_.size() : printedCount_),
                                  all ? "" : " of 2 to 8 letters");
        else if (match_ == Words::Match::Contains && query_.size() < Words::minimumContains)
            status = QStringLiteral("Type at least %1 letters").arg(Words::minimumContains);
        else if (!total)
            status = QStringLiteral("No %1words %2 %3")
                             .arg(all ? "" : "2 to 8 letter ",
                                  match_ == Words::Match::Starts       ? "start with"
                                  : match_ == Words::Match::Contains ? "contain"
                                                                     : "end with",
                                  QString::fromLatin1(query_));
        else if (more)
            status = QStringLiteral("%1–%2 of %3 words")
                             .arg(offset_ + 1)
                             .arg(qMin(offset_ + page, total))
                             .arg(QLocale(QLocale::English).toString(total));
        else
            status = total == 1 ? QStringLiteral("1 word") : QStringLiteral("%1 words").arg(total);
        painter.setPen(Qt::black);
        painter.setFont(font(34));
        painter.drawText(QRect(40, top, 1184, 52), Qt::AlignVCenter, status);
        painter.fillRect(QRect(36, top + 54, 1192, 3), Qt::black);

        for (int i = 0; i < page && offset_ + i < total; ++i) {
            const auto word = words_.at(results_[size_t(offset_ + i)]);
            const int column = i / rows, row = i % rows;
            const QRect cell(48 + column * 400, top + 62 + row * rowHeight, 374, rowHeight);
            fitText(painter, cell, QString::fromLatin1(word.data(), qsizetype(word.size())), 44, false);
            const int index = results_[size_t(offset_ + i)];
            buttons_.push_back({ cell, [this, index] { showDefinition(index); } });
        }
        if (more) {
            button(painter, QRect(36, bottom - 84, 384, 84), "‹ Previous", 36, [this, page] {
                offset_ = qMax(0, offset_ - page);
                updateSearch();
            }, offset_ > 0);
            button(painter, QRect(844, bottom - 84, 384, 84), "Next ›", 36, [this, page] {
                offset_ += page;
                updateSearch();
            }, offset_ + page < total);
        }
    }

    void paintKeyboard(QPainter &painter, int top)
    {
        const char *rows[] = { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM" };
        const int keyWidth = 114;
        for (int row = 0; row < 3; ++row) {
            const int count = int(qstrlen(rows[row]));
            const int left = row == 0 ? 17 : row == 1 ? 79 : 141;
            const int y = top + row * (keyHeight + keyGap);
            for (int i = 0; i < count; ++i) {
                const char letter = rows[row][i];
                button(painter, QRect(left + i * (keyWidth + 10), y, keyWidth, keyHeight),
                       QString(QLatin1Char(letter)), 52, [this, letter] {
                           if (query_.size() < Words::maximumQuery)
                               setQuery(query_ + letter);
                       });
            }
            if (row == 2)
                button(painter, QRect(left + count * (keyWidth + 10), y, 238, keyHeight),
                       "Delete", 36, [this] {
                           if (!query_.isEmpty())
                               setQuery(query_.chopped(1));
                       });
        }
    }

    void paintDefinition(QPainter &painter, int height)
    {
        const auto word = words_.at(word_);
        fitText(painter, QRect(60, 40, 940, 140), QString::fromLatin1(word.data(), qsizetype(word.size())),
                84, true);
        button(painter, QRect(1040, 34, 188, 84), "Back", 36, [this] { showDefinition(-1); });
        painter.fillRect(QRect(36, 196, 1192, 3), Qt::black);

        const Definitions::Entry entry = definitions_.find(word);
        QStringList text;
        if (!entry.base.isEmpty())
            text << QStringLiteral("A form of %1.").arg(QString::fromLatin1(entry.base));
        for (const QByteArray &sense : entry.senses)
            text << QString::fromUtf8(sense);
        if (entry.senses.isEmpty())
            text << QStringLiteral("No definition for this word. It is still on the word list.");
        painter.setPen(Qt::black);
        painter.setFont(font(46));
        painter.drawText(QRect(60, 240, 1140, height - 360), Qt::TextWordWrap, text.join("\n\n"));
        painter.setFont(font(28));
        painter.drawText(QRect(60, height - 90, 1140, 50), Qt::AlignVCenter,
                         "Definitions from WordNet 3.0, Princeton University");
    }

    void paintAbout(QPainter &painter, int height)
    {
        painter.setPen(Qt::black);
        painter.setFont(font(60, true));
        painter.drawText(QRect(60, 60, 1140, 100), Qt::AlignVCenter, "Scrabble Dict " SD_VERSION);
        painter.setFont(font(40));
        painter.drawText(
                QRect(60, 200, 1140, height - 380), Qt::TextWordWrap,
                "A personal, offline word finder. It is not an official Scrabble dictionary "
                "or tournament judge, and it is not affiliated with Hasbro or Mattel.\n\n"
                "Word list: ENABLE2K by Alan Beale and contributors, public domain. It differs "
                "from the current official lists.\n\n"
                "This app is a fork of the Kindle platform code of Kobalt by Nico Verbruggen "
                "(github.com/nicoverbruggen/kobalt), used under the MIT License. It is a "
                "separate project and not part of Kobalt.\n\n"
                "Tap a word for its definition, from WordNet 3.0, Princeton University.\n\n"
                "Font: IBM Plex Sans, SIL Open Font License. Qt 6, LGPL.");
        button(painter, QRect(442, height - 150, 380, 100), "Back", 44,
               [this] { showAbout(false); });
    }

    void paintSleep(QPainter &painter, int height)
    {
        painter.setPen(Qt::black);
        painter.setFont(font(64, true));
        painter.drawText(QRect(0, 0, 1264, height), Qt::AlignCenter, "Scrabble Dict\nSleeping");
    }

    void clear()
    {
        setQuery({});
        fullRefresh();
    }

    // A clean refresh clears e-ink ghosting.
    void fullRefresh()
    {
        if (windowHandle())
            windowHandle()->setProperty("kobalt.fullRefresh", true);
    }

    void activity()
    {
        if (!bridgeReady_ || (lastActivity_.isValid() && lastActivity_.elapsed() < 30000))
            return;
        lastActivity_.start();
        bridge_.write("a\n"); // resets the screensaver timeout
    }

    void powerEvent(const QByteArray &event)
    {
        qInfo().noquote() << "power:" << event;
        if (event == "ready") {
            bridgeReady_ = true;
            activity();
        } else if (event == "goingToScreenSaver" || event == "readyToSuspend") {
            setSleeping(true);
        } else if (event == "outOfScreenSaver") {
            setSleeping(false);
            lastActivity_.invalidate();
            activity();
        } else if (event == "userstoreIsLikelyToUnMount"
                   || (event == "usbPlugIn"
                       && qEnvironmentVariable("KOBALT_KINDLE_USB_NETWORK")
                               != QStringLiteral("1"))) {
            close();
        }
    }

    void setSleeping(bool sleeping)
    {
        if (!windowHandle() || sleeping == sleeping_)
            return;
        sleeping_ = sleeping;
        windowHandle()->setProperty("kobalt.inputBlocked", sleeping);
        if (sleeping)
            kindle::requestSleepFrame(*windowHandle());
        else
            kindle::wakeDisplay(*windowHandle());
        windowHandle()->setProperty("kobalt.fullRefresh", true);
        repaint();
    }

    void fail(const char *reason)
    {
        qWarning("%s", reason);
        failed_ = true;
        close();
    }

    const Words &words_;
    const Definitions &definitions_;
    int word_ = -1;
    QByteArray query_;
    std::vector<Button> buttons_;
    std::vector<int> results_;
    Words::Match match_ = Words::Match::Starts;
    int offset_ = 0;
    int longest_ = Words::printedLongest;
    const int printedCount_;
    std::vector<std::vector<HelpLine>> helpPages_;
    int list_ = 0, helpPage_ = 0;
    bool help_ = false, about_ = false, sleeping_ = false, bridgeReady_ = false, failed_ = false;
    QProcess bridge_;
    QElapsedTimer lastActivity_;
};

volatile std::sig_atomic_t terminated = 0;
} // namespace

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Scrabble Dict"));

    const auto home = qEnvironmentVariable("SCRABBLE_DICT_HOME",
                                           QCoreApplication::applicationDirPath());
    for (const char *name : { "IBMPlexSans-Regular.ttf", "IBMPlexSans-Bold.ttf" })
        if (QFontDatabase::addApplicationFont(home + "/assets/" + name) < 0)
            qWarning("cannot load font %s", name);
    QFile list(home + QStringLiteral("/assets/words.txt"));
    Words words;
    if (!list.open(QIODevice::ReadOnly) || !words.load(list.readAll())) {
        qCritical("the word list is missing or not sorted");
        return 2;
    }

    Definitions definitions;
    QFile meanings(home + QStringLiteral("/assets/definitions.tsv"));
    if (meanings.open(QIODevice::ReadOnly))
        definitions.load(meanings.readAll());
    else
        qWarning("the definitions are missing");

    Finder finder(words, definitions);
    // The supervisor forwards TERM. Poll the flag so shutdown runs on the GUI
    // thread.
    std::signal(SIGTERM, [](int) { terminated = 1; });
    std::signal(SIGINT, [](int) { terminated = 1; });
    QTimer signals_;
    QObject::connect(&signals_, &QTimer::timeout, &finder, [&finder] {
        if (terminated || qApp->property("kobalt.displayFailure").isValid())
            finder.close();
    });
    signals_.start(250);

    const auto arguments = app.arguments();
    const int shot = arguments.indexOf(QStringLiteral("--screenshot"));
    if (shot >= 0 && shot + 1 < arguments.size()) {
        // Headless rendering check: --screenshot FILE [QUERY [contains|ends|all] | --define WORD | --about | --help-list N [PAGE]]
        finder.resize(1264, 1680);
        const auto query = arguments.value(shot + 2);
        if (query == QStringLiteral("--about"))
            finder.showAbout(true);
        else if (query == QStringLiteral("--define")) {
            const auto found = words.prefix(arguments.value(shot + 3).toLatin1());
            finder.showDefinition(found.first);
        } else if (query == QStringLiteral("--help-list")) {
            finder.showHelp(true);
            finder.selectList(arguments.value(shot + 3).toInt(), arguments.value(shot + 4).toInt());
        } else {
            const auto mode = arguments.value(shot + 3);
            if (mode == QStringLiteral("all"))
                finder.setAllLengths(true);
            else if (mode == QStringLiteral("contains"))
                finder.setMatch(Words::Match::Contains);
            else if (mode == QStringLiteral("ends"))
                finder.setMatch(Words::Match::Ends);
            finder.setQuery(query.toLatin1());
        }
        return finder.grab().save(arguments.at(shot + 1)) ? 0 : 1;
    }

    if (app.primaryScreen())
        finder.resize(app.primaryScreen()->geometry().size());
    finder.showFullScreen();
    if (QGuiApplication::platformName() == QStringLiteral("kindle"))
        finder.startPowerBridge(qEnvironmentVariable("KOBALT_KINDLE_POWER_BRIDGE"));
    const int result = app.exec();
    finder.stopPowerBridge();
    return result ? result : finder.failed() ? 1 : 0;
}

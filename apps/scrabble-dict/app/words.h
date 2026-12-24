#pragma once
#include <QByteArray>
#include <QByteArrayList>
#include <algorithm>
#include <string_view>
#include <utility>
#include <vector>

// A sorted list of uppercase words, one per line, searched by prefix.
class Words
{
public:
    static constexpr int maximumQuery = 28; // longest word in ENABLE2K

    bool load(QByteArray data)
    {
        data_ = std::move(data);
        words_.clear();
        const char *at = data_.constData();
        const char *const end = at + data_.size();
        while (at < end) {
            const char *stop = std::find(at, end, '\n');
            if (stop != at)
                words_.emplace_back(at, size_t(stop - at));
            at = stop + 1;
        }
        return !words_.empty() && std::is_sorted(words_.begin(), words_.end());
    }

    // Keep ASCII letters only, uppercased, capped at the longest word.
    static QByteArray normalize(const QByteArray &input)
    {
        QByteArray out;
        for (char c : input) {
            if (c >= 'a' && c <= 'z')
                c = char(c - 'a' + 'A');
            if (c >= 'A' && c <= 'Z' && out.size() < maximumQuery)
                out.append(c);
        }
        return out;
    }

    // [first, last) indexes of the words that start with the query.
    std::pair<int, int> prefix(const QByteArray &input) const
    {
        const QByteArray query = normalize(input);
        if (query.isEmpty())
            return { 0, 0 };
        const std::string_view key(query.constData(), size_t(query.size()));
        const auto first = std::lower_bound(words_.begin(), words_.end(), key);
        const auto last = std::partition_point(first, words_.end(), [key](std::string_view word) {
            return word.substr(0, key.size()) == key;
        });
        return { int(first - words_.begin()), int(last - words_.begin()) };
    }

    static constexpr int minimumContains = 2;

    // The printed Scrabble dictionary lists 2 to 8 letter words.
    static constexpr int printedLongest = 8;

    enum class Match { Starts, Contains, Ends };

    // Indexes of the matching words. Prefix matches are alphabetical. The other
    // two list the shortest words first, then alphabetical. Words over longest
    // letters are left out.
    std::vector<int> search(const QByteArray &input, Match match,
                            int longest = maximumQuery) const
    {
        std::vector<int> found;
        const QByteArray query = normalize(input);
        if (query.isEmpty() || (match == Match::Contains && query.size() < minimumContains))
            return found;
        if (match == Match::Starts) {
            const auto range = prefix(query);
            for (int i = range.first; i < range.second; ++i)
                if (int(at(i).size()) <= longest)
                    found.push_back(i);
            return found;
        }
        const std::string_view key(query.constData(), size_t(query.size()));
        std::vector<int> byLength[maximumQuery + 1];
        for (int i = 0; i < size(); ++i) {
            const std::string_view word = at(i);
            if (word.size() < key.size() || int(word.size()) > qMin(longest, maximumQuery))
                continue;
            if (match == Match::Ends ? word.substr(word.size() - key.size()) == key
                                     : word.find(key) != word.npos)
                byLength[word.size()].push_back(i);
        }
        for (const auto &group : byLength)
            found.insert(found.end(), group.begin(), group.end());
        return found;
    }

    // Keep the Contains results that still match a longer query. Their order
    // does not change, so nothing needs sorting again.
    std::vector<int> narrow(const std::vector<int> &previous, const QByteArray &input) const
    {
        const QByteArray query = normalize(input);
        const std::string_view key(query.constData(), size_t(query.size()));
        std::vector<int> found;
        for (int i : previous)
            if (at(i).find(key) != std::string_view::npos)
                found.push_back(i);
        return found;
    }

    // Indexes of the short words that contain a letter (any letter if it
    // is zero), shortest first and alphabetical within a length.
    std::vector<int> containing(char letter, int shortest, int longest, bool withoutU = false) const
    {
        std::vector<int> found;
        for (int length = shortest; length <= longest; ++length)
            for (int i = 0; i < size(); ++i) {
                const std::string_view word = at(i);
                if (int(word.size()) == length && (!letter || word.find(letter) != word.npos)
                    && !(withoutU && word.find('U') != word.npos))
                    found.push_back(i);
            }
        return found;
    }

    int countUpTo(int longest) const
    {
        return int(std::count_if(words_.begin(), words_.end(), [longest](std::string_view word) {
            return int(word.size()) <= longest;
        }));
    }

    std::string_view at(int index) const { return words_[size_t(index)]; }

    int size() const { return int(words_.size()); }

private:
    QByteArray data_;
    std::vector<std::string_view> words_;
};

// Lines of "WORD<tab>meaning<tab>meaning", sorted by word. A form such as a
// plural may hold "=BASE" in place of its meanings.
class Definitions
{
public:
    struct Entry
    {
        QByteArray base; // set when the meanings belong to another word
        QByteArrayList senses;
    };

    void load(QByteArray data)
    {
        data_ = std::move(data);
        lines_.clear();
        const char *at = data_.constData();
        const char *const end = at + data_.size();
        while (at < end) {
            const char *stop = std::find(at, end, '\n');
            if (stop != at)
                lines_.emplace_back(at, size_t(stop - at));
            at = stop + 1;
        }
    }

    Entry find(std::string_view word) const
    {
        Entry entry{ {}, meanings(word) };
        if (entry.senses.size() == 1 && entry.senses.first().startsWith('=')) {
            entry.base = entry.senses.first().mid(1);
            entry.senses = meanings(std::string_view(entry.base.constData(), size_t(entry.base.size())));
        }
        return entry;
    }

private:
    static std::string_view key(std::string_view line) { return line.substr(0, line.find('\t')); }

    QByteArrayList meanings(std::string_view word) const
    {
        const auto line = std::lower_bound(lines_.begin(), lines_.end(), word,
                [](std::string_view a, std::string_view b) { return key(a) < b; });
        if (line == lines_.end() || key(*line) != word || line->size() == word.size())
            return {};
        const auto rest = line->substr(word.size() + 1);
        return QByteArray(rest.data(), qsizetype(rest.size())).split('\t');
    }

    QByteArray data_;
    std::vector<std::string_view> lines_;
};

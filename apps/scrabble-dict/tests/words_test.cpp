#include "../app/words.h"
#include <QFile>
#include <cstdio>
#include <cstdlib>

#define CHECK(condition)                                               \
    do {                                                               \
        if (!(condition)) {                                            \
            std::fprintf(stderr, "failed line %d: %s\n", __LINE__, #condition); \
            std::exit(1);                                              \
        }                                                              \
    } while (0)

int main(int argc, char **argv)
{
    Words small;
    CHECK(small.load("AA\nAB\nABA\nAC\nZA\n"));
    CHECK(small.prefix("ab") == std::make_pair(1, 3)); // case folding and both boundaries
    CHECK(small.prefix("a") == std::make_pair(0, 4));
    CHECK(small.prefix("Z") == std::make_pair(4, 5)); // last word
    CHECK(small.prefix("q").first == small.prefix("q").second);
    CHECK(small.prefix("zz").first == small.prefix("zz").second); // past the end
    CHECK(small.prefix("") == std::make_pair(0, 0));
    CHECK(small.prefix("1 !") == std::make_pair(0, 0));
    CHECK(Words::normalize("a-b c9") == "ABC");
    CHECK(Words::normalize(QByteArray(99, 'a')).size() == Words::maximumQuery);
    CHECK(!Words().load("B\nA\n"));
    CHECK(!Words().load(""));

    Words hard;
    CHECK(hard.load("QAT\nQI\nQUA\nSUQ\nZA\nZYZZYVA\n"));
    CHECK((hard.containing('Q', 2, 6) == std::vector<int>{ 1, 0, 2, 3 })); // by length, then A to Z
    CHECK((hard.containing('Q', 2, 6, true) == std::vector<int>{ 1, 0 }));
    CHECK((hard.containing('Z', 2, 6) == std::vector<int>{ 4 })); // too long is left out

    CHECK((hard.containing(0, 2, 2) == std::vector<int>{ 1, 4 })); // every 2 letter word

    Words parts;
    CHECK(parts.load("ABUZZ\nBUZZ\nFIZ\nPIZZA\nZZZ\n"));
    using Match = Words::Match;
    CHECK((parts.search("zz", Match::Contains) == std::vector<int>{ 4, 1, 0, 3 })); // shortest first
    CHECK((parts.search("zz", Match::Ends) == std::vector<int>{ 4, 1, 0 }));
    CHECK((parts.search("buzz", Match::Ends) == std::vector<int>{ 1, 0 })); // whole word counts
    CHECK((parts.search("b", Match::Starts) == std::vector<int>{ 1 }));
    CHECK(parts.search("", Match::Contains).empty());
    CHECK(parts.search("abuzzz", Match::Ends).empty()); // longer than any word

    CHECK(parts.search("z", Match::Contains).empty()); // needs two letters
    CHECK(!parts.search("z", Match::Ends).empty());
    CHECK(parts.narrow(parts.search("zz", Match::Contains), "uzz")
          == parts.search("uzz", Match::Contains));

    CHECK((parts.search("zz", Match::Contains, 4) == std::vector<int>{ 4, 1 })); // length limit
    CHECK((parts.search("zz", Match::Ends, 3) == std::vector<int>{ 4 }));
    CHECK((parts.search("b", Match::Starts, 4) == std::vector<int>{ 1 }));
    CHECK(parts.search("a", Match::Starts, 4).empty());
    CHECK(parts.countUpTo(4) == 3);

    Definitions meanings;
    meanings.load("DOG\tnoun: a pet\tverb: follow\nDOGS\t=DOG\n");
    CHECK(meanings.find("DOG").senses.size() == 2 && meanings.find("DOG").base.isEmpty());
    CHECK(meanings.find("DOGS").base == "DOG" && meanings.find("DOGS").senses.size() == 2);
    CHECK(meanings.find("DO").senses.isEmpty()); // a prefix of an entry is not a match
    CHECK(meanings.find("ZZZ").senses.isEmpty()); // past the end

    CHECK(argc == 2);
    QFile file(QString::fromLocal8Bit(argv[1]));
    CHECK(file.open(QIODevice::ReadOnly));
    Words all;
    CHECK(all.load(file.readAll()));
    CHECK(all.size() == 173528);
    const auto s = all.prefix("s"); // a large result set stays contiguous
    CHECK(s.second - s.first > 10000);
    CHECK(all.at(s.first).front() == 'S' && all.at(s.second - 1).front() == 'S');
    CHECK(all.at(s.first - 1).front() == 'R' && all.at(s.second).front() == 'T');
    int longest = 0;
    for (int i = 0; i < all.size(); ++i)
        longest = qMax(longest, int(all.at(i).size()));
    CHECK(longest == Words::maximumQuery);
    std::puts("word search checks passed");
    return 0;
}

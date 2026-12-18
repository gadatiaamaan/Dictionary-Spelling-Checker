#ifndef SPELL_CHECKER_H
#define SPELL_CHECKER_H

#include "WordTable.h"

#include <cstddef>
#include <istream>
#include <string>
#include <string_view>
#include <vector>

struct Mistake {
    std::string word;
    std::size_t column;  // Counted in characters, from 1
};

class SpellChecker {
public:
    // Reads one word per line, with the most common words first
    explicit SpellChecker(std::istream& dictionary);

    std::size_t size() const { return table_.words().size(); }

    bool isCorrect(std::string_view word) const;

    // The most likely corrections, best first
    std::vector<std::string> suggest(std::string_view word, std::size_t limit = 5) const;

    // The misspelled words in a line of text. Skips anything that isn't an
    // ordinary English word, such as web addresses, numbers, and acronyms.
    std::vector<Mistake> check(std::string_view line) const;

private:
    bool isListed(const std::string& word) const;
    bool isInflected(const std::string& lowercase) const;

    WordTable table_;
};

// How many letters must be added, removed, replaced, or swapped with their
// neighbor to turn one word into the other, ignoring case. Stops counting and
// returns limit + 1 once the answer is known to be more than the limit.
int editDistance(std::string_view left, std::string_view right, int limit);

#endif

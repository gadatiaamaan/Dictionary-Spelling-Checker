#include "SpellChecker.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {

constexpr std::size_t kMaxWordLength = 40;  // Longer "words" are left alone
constexpr int kMaxDistance = 2;

bool isUpper(char c) { return c >= 'A' && c <= 'Z'; }
bool isLower(char c) { return c >= 'a' && c <= 'z'; }
bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isVowel(char c) { return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u'; }
char toLower(char c) { return isUpper(c) ? static_cast<char>(c - 'A' + 'a') : c; }
char toUpper(char c) { return isLower(c) ? static_cast<char>(c - 'a' + 'A') : c; }

std::string lowercase(std::string_view word) {
    std::string result(word);
    std::transform(result.begin(), result.end(), result.begin(), toLower);
    return result;
}

std::string capitalize(std::string word) {
    word[0] = toUpper(word[0]);
    return word;
}

bool isAllCaps(std::string_view word) {
    return word.size() > 1 && std::none_of(word.begin(), word.end(), isLower);
}

bool endsWith(std::string_view word, std::string_view ending) {
    return word.size() >= ending.size() && word.substr(word.size() - ending.size()) == ending;
}

// "cat" from "cat's", or "cats" from "cats'"
std::string_view withoutPossessive(std::string_view word) {
    if (endsWith(word, "'s") || endsWith(word, "'S")) {
        return word.substr(0, word.size() - 2);
    }
    if (endsWith(word, "s'") || endsWith(word, "S'")) {
        return word.substr(0, word.size() - 1);
    }
    return word;
}

template <std::size_t N>
bool isOneOf(std::string_view word, const std::array<std::string_view, N>& words) {
    return std::find(words.begin(), words.end(), word) != words.end();
}

// Whether the last letter doubles before -ed, -ing, -er, and -est: stop, stopped.
// Short words follow a pattern. Longer ones depend on which syllable is
// stressed, so the common ones that double are listed.
bool doublesLastLetter(std::string_view base) {
    static constexpr std::array<std::string_view, 44> kLonger = {
        "abhor", "admit",  "begin",  "commit", "compel", "concur", "confer", "control", "defer",  "deter",    "emit",
        "equip", "expel",  "forget", "incur",  "infer",  "occur",  "omit",   "patrol",  "permit", "prefer",   "propel",
        "rebel", "recur",  "refer",  "regret", "remit",  "repel",  "submit", "transfer", "transmit",
        "allot", "embed",  "format", "handicap", "input", "offset", "output", "overlap", "program", "reset", "unwrap",
        "upset", "zigzag"};
    const std::size_t n = base.size();
    const char last = base[n - 1];
    if (n < 3 || isVowel(last) || last == 'w' || last == 'x' || last == 'y' || !isVowel(base[n - 2]) ||
        (isVowel(base[n - 3]) && !(n > 3 && base[n - 3] == 'u' && base[n - 4] == 'q'))) {
        return false;
    }
    const bool isShort = std::none_of(base.begin(), base.end() - 3, isVowel) && (n == 3 || base[n - 3] != 'y');
    return isShort || isOneOf(base, kLonger);
}

}  // namespace

SpellChecker::SpellChecker(std::istream& dictionary) {
    std::string word;
    while (dictionary >> word) {
        table_.add(word);
    }
}

// Whether the dictionary has the word. Ordinary words may be capitalized, but
// names must be: "House" and "Monday" are fine, "monday" isn't.
bool SpellChecker::isListed(const std::string& word) const {
    if (table_.contains(word)) {
        return true;
    }
    const std::string lower = lowercase(word);
    if (isAllCaps(word)) {
        return table_.contains(lower) || table_.contains(capitalize(lower));
    }
    return isUpper(word[0]) && table_.contains(std::string(1, toLower(word[0])) + word.substr(1));
}

// Whether the word is a regular form of a listed word: cats, baked, trying, happier
bool SpellChecker::isInflected(const std::string& word) const {
    // Adding an ending to these is nearly always a typo: thats for that's, writting for writing
    static constexpr std::array<std::string_view, 15> kNoEndings = {
        "that", "what", "here", "there", "where", "when", "who", "she", "how", "this", "which", "writ", "gram",
        "gramme", "thy"};
    const auto isBase = [this](const std::string& base) {
        return base.size() >= 3 && table_.contains(base) && !isOneOf(base, kNoEndings);
    };
    const auto endsInConsonantY = [](const std::string& base) {
        return base.size() > 1 && base.back() == 'y' && !isVowel(base[base.size() - 2]);
    };

    if (endsWith(word, "s") && !endsWith(word, "ss")) {
        const std::string base = word.substr(0, word.size() - 1);
        const auto needsEs = [](const std::string& stem) {
            return endsWith(stem, "s") || endsWith(stem, "x") || endsWith(stem, "z") || endsWith(stem, "ch") ||
                   endsWith(stem, "sh");
        };
        if (isBase(base) && !needsEs(base) && !endsInConsonantY(base)) {
            return true;
        }
        if (endsWith(word, "ies") && isBase(word.substr(0, word.size() - 3) + "y")) {
            return true;
        }
        if (endsWith(word, "es")) {
            const std::string stem = word.substr(0, word.size() - 2);
            return isBase(stem) && (needsEs(stem) || endsWith(stem, "o"));
        }
        return false;
    }

    for (const std::string_view ending : {"ed", "ing", "er", "est"}) {
        if (!endsWith(word, ending) || word.size() < ending.size() + 2) {
            continue;
        }
        const std::string stem = word.substr(0, word.size() - ending.size());
        const std::size_t n = stem.size();
        const bool isIng = ending == "ing";
        if (isBase(stem) && !doublesLastLetter(stem) && (isIng || !endsInConsonantY(stem)) &&
            (stem.back() != 'e' || (isIng && endsWith(stem, "ee")))) {
            return true;  // walk, walked
        }
        if (!isVowel(stem.back()) || stem.back() == 'u') {
            if (isBase(stem + "e")) {
                return true;  // bake, baked
            }
        }
        if (!isIng && stem.back() == 'e' && isBase(stem + "e")) {
            return true;  // agree, agreed
        }
        if (n > 3 && stem[n - 1] == stem[n - 2]) {
            const std::string base = stem.substr(0, n - 1);
            const bool isBritish = endsWith(base, "el") || endsWith(base, "al");  // travel, travelled
            if (isBase(base) && (doublesLastLetter(base) || isBritish)) {
                return true;  // stop, stopped
            }
        }
        if (!isIng && stem.back() == 'i' && isBase(stem.substr(0, n - 1) + "y")) {
            return true;  // try, tried
        }
    }
    return false;
}

bool SpellChecker::isCorrect(std::string_view view) const {
    const std::string word(view);
    if (word.empty() || isListed(word)) {
        return true;
    }
    const std::string_view owner = withoutPossessive(view);
    if (owner.size() < view.size()) {
        return isCorrect(owner);
    }
    // Names don't get this treatment unless they're capitalized
    const std::string lower = lowercase(word);
    const bool isOrdinary = word == lower || word == capitalize(lower) || isAllCaps(word);
    return isOrdinary && isInflected(lower);
}

std::vector<std::string> SpellChecker::suggest(std::string_view word, std::size_t limit) const {
    struct Candidate {
        double score;
        std::size_t position;
    };
    std::vector<Candidate> candidates;
    if (word.empty() || word.size() > kMaxWordLength) {
        return {};
    }

    const std::vector<std::string>& words = table_.words();
    for (std::size_t i = 0; i < words.size(); ++i) {
        const int distance = editDistance(word, words[i], kMaxDistance);
        if (distance > kMaxDistance) {
            continue;
        }
        // Lower is better. People rarely get the first letter wrong, and more
        // often mean a common word than a rare one. Words are in order of how
        // common they are, so the position says which is which.
        const double wrongStart = toLower(word[0]) == toLower(words[i][0]) ? 0.0 : 2.0;
        const double rarity = 0.5 * std::log2(static_cast<double>(i) + 1);
        candidates.push_back({5.0 * distance + wrongStart + rarity, i});
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& left, const Candidate& right) { return left.score < right.score; });
    std::vector<std::string> suggestions;
    for (const Candidate& candidate : candidates) {
        if (suggestions.size() == limit) {
            break;
        }
        const std::string& match = words[candidate.position];
        const std::string suggestion = isUpper(word[0]) ? capitalize(match) : match;
        // "Mark" and "mark" are the same once capitalized
        if (std::find(suggestions.begin(), suggestions.end(), suggestion) == suggestions.end()) {
            suggestions.push_back(suggestion);
        }
    }
    return suggestions;
}

std::vector<Mistake> SpellChecker::check(std::string_view line) const {
    std::vector<Mistake> mistakes;
    std::string word;
    std::size_t wordColumn = 0;
    bool isOrdinary = true;  // Whether the current word only has English letters

    const auto finishWord = [&] {
        while (!word.empty() && word.back() == '\'') {
            word.pop_back();  // A closing quote, or a plural possessive
        }
        const bool skip = !isOrdinary || word.size() > kMaxWordLength || isAllCaps(withoutPossessive(word)) ||
                          (word.size() == 1 && word != "i");
        if (!word.empty() && !skip && !isCorrect(word)) {
            mistakes.push_back({word, wordColumn});
        }
        word.clear();
        isOrdinary = true;
    };

    std::size_t column = 0;
    std::size_t i = 0;
    while (i < line.size()) {
        // Leave out web addresses, email addresses, file names, and code
        if (i == 0 || line[i - 1] == ' ' || line[i - 1] == '\t') {
            const std::size_t end = std::min(line.find_first_of(" \t", i), line.size());
            const std::string_view chunk = line.substr(i, end - i);
            const std::size_t dot = chunk.find('.');
            const bool hasInnerDot = dot != std::string_view::npos && dot > 0 && dot + 1 < chunk.size() &&
                                     (isLower(chunk[dot + 1]) || isDigit(chunk[dot + 1]));
            if (hasInnerDot || chunk.find_first_of("@_\\<>{}=") != std::string_view::npos ||
                chunk.find("//") != std::string_view::npos) {
                finishWord();
                for (; i < end; ++i) {
                    column += (static_cast<unsigned char>(line[i]) & 0xC0) != 0x80;
                }
                continue;
            }
        }

        const unsigned char c = static_cast<unsigned char>(line[i]);
        std::size_t length = 1;  // Bytes in this UTF-8 character
        while (c >= 0xC0 && i + length < line.size() && (static_cast<unsigned char>(line[i + length]) & 0xC0) == 0x80) {
            ++length;
        }
        const std::string_view character = line.substr(i, length);
        i += length;
        ++column;

        const bool isApostrophe = character == "'" || character == "\u2019";
        if (isApostrophe && word.empty()) {
            continue;  // An opening quote
        }
        if (word.empty()) {
            wordColumn = column;
        }
        if (isApostrophe) {
            word += '\'';
        } else if (isUpper(character[0]) || isLower(character[0])) {
            word += character;
        } else if (isDigit(character[0]) || (c >= 0x80 && c != 0xE2)) {
            word += character;  // Part of something like "3rd" or "café"
            isOrdinary = false;
        } else {
            finishWord();  // A space, or punctuation. Curly quotes and dashes start with 0xE2
        }
    }
    finishWord();
    return mistakes;
}

int editDistance(std::string_view left, std::string_view right, int limit) {
    const int rows = static_cast<int>(left.size());
    const int columns = static_cast<int>(right.size());
    if (std::abs(rows - columns) > limit || left.size() > kMaxWordLength || right.size() > kMaxWordLength) {
        return limit + 1;
    }

    // Each row gives the distance from the start of `left` to every start of `right`.
    // Only the last three rows are needed.
    using Row = std::array<int, kMaxWordLength + 1>;
    std::array<Row, 3> storage;
    Row* beforeLast = &storage[0];
    Row* last = &storage[1];
    Row* current = &storage[2];
    for (int column = 0; column <= columns; ++column) {
        (*last)[static_cast<std::size_t>(column)] = column;
    }

    for (int row = 1; row <= rows; ++row) {
        (*current)[0] = row;
        int smallest = row;
        const char a = toLower(left[static_cast<std::size_t>(row - 1)]);
        for (int column = 1; column <= columns; ++column) {
            const std::size_t j = static_cast<std::size_t>(column);
            const char b = toLower(right[j - 1]);
            int distance = std::min({(*last)[j] + 1, (*current)[j - 1] + 1, (*last)[j - 1] + (a == b ? 0 : 1)});
            if (row > 1 && column > 1 && a == toLower(right[j - 2]) &&
                toLower(left[static_cast<std::size_t>(row - 2)]) == b) {
                distance = std::min(distance, (*beforeLast)[j - 2] + 1);  // Two letters swapped
            }
            (*current)[j] = distance;
            smallest = std::min(smallest, distance);
        }
        if (smallest > limit) {
            return limit + 1;
        }
        Row* const reused = beforeLast;
        beforeLast = last;
        last = current;
        current = reused;
    }
    return std::min((*last)[right.size()], limit + 1);
}

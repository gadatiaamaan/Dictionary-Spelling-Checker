#include "../SpellChecker.h"
#include "../WordTable.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

int failures = 0;

void check(bool passed, const std::string& name) {
    std::cout << (passed ? "pass  " : "FAIL  ") << name << "\n";
    failures += passed ? 0 : 1;
}

// Checks every word in a list, and names the ones that are wrong
void checkWords(const SpellChecker& checker, const std::string& words, bool correct, const std::string& name) {
    std::istringstream stream(words);
    std::string wrong;
    std::string word;
    while (stream >> word) {
        if (checker.isCorrect(word) != correct) {
            wrong += " " + word;
        }
    }
    check(wrong.empty(), name + wrong);
}

std::string mistakesIn(const SpellChecker& checker, const std::string& line) {
    std::string result;
    for (const Mistake& mistake : checker.check(line)) {
        result += mistake.word + "@" + std::to_string(mistake.column) + " ";
    }
    return result;
}

void testWordTable() {
    WordTable table;
    check(!table.contains("a") && !table.contains(""), "an empty table has no words");
    for (int i = 0; i < 50000; ++i) {
        table.add("word" + std::to_string(i));
    }
    table.add("word7");
    bool found = table.words().size() == 50000;
    for (std::size_t i = 0; i < 50000; ++i) {
        found = found && table.find("word" + std::to_string(i)) == i;
    }
    check(found, "finds 50,000 words, each stored once");
    check(!table.contains("word50000") && !table.contains("word"), "doesn't find words that weren't added");
}

void testEditDistance() {
    check(editDistance("cat", "cat", 2) == 0, "the same word has distance 0");
    check(editDistance("cat", "cats", 2) == 1 && editDistance("cats", "cat", 2) == 1, "one letter added or removed");
    check(editDistance("cat", "cut", 2) == 1, "one letter replaced");
    check(editDistance("recieve", "receive", 2) == 1, "two letters swapped");
    check(editDistance("Cat", "cAT", 2) == 0, "ignores case");
    check(editDistance("kitten", "sitting", 3) == 3, "several changes");
    check(editDistance("kitten", "sitting", 2) == 3 && editDistance("", "abc", 2) == 3, "stops at the limit");
}

void testWords(const SpellChecker& checker) {
    checkWords(checker, "the house I receive beautiful went children don't resume email him ran", true, "accepts words:");
    checkWords(checker, "House HOUSE Monday MONDAY America Children I'm I'll HOUSE'S", true, "accepts capitals:");
    checkWords(checker, "cats boxes tries watches potatoes cat's cats' children's", true, "accepts plurals and possessives:");
    checkWords(checker, "tried baked stopped stopping visited agreed seeing happier biggest travelled", true, "accepts verb forms:");
    checkWords(checker, "recieve teh definately seperate grammer thier dont thats asdfgh americaa", false, "rejects misspellings:");
    checkWords(checker, "occured stoped stopp begining makeing tryed partys boxs", false, "rejects wrong endings:");
    checkWords(checker, "monday america i i'm", false, "rejects missing capitals:");
}

void testSuggestions(const SpellChecker& checker) {
    const std::vector<std::pair<std::string, std::string>> pairs = {
        {"recieve", "receive"},       {"teh", "the"},           {"thier", "their"},         {"definately", "definitely"},
        {"seperate", "separate"},     {"occured", "occurred"},  {"tommorow", "tomorrow"},   {"goverment", "government"},
        {"adress", "address"},        {"beleive", "believe"},   {"freind", "friend"},       {"neccessary", "necessary"},
        {"accomodate", "accommodate"}, {"calender", "calendar"}, {"grammer", "grammar"},     {"becuase", "because"},
        {"langauge", "language"},     {"wendesday", "Wednesday"}, {"monday", "Monday"},     {"Recieve", "Receive"}};
    std::string wrong;
    for (const auto& [word, expected] : pairs) {
        const std::vector<std::string> suggestions = checker.suggest(word);
        if (suggestions.empty() || suggestions[0] != expected) {
            wrong += " " + word;
        }
    }
    check(wrong.empty(), "suggests the right word first:" + wrong);
    check(checker.suggest("qqqqqqqqqqqq").empty(), "suggests nothing when nothing is close");
    check(checker.suggest("teh", 2).size() == 2, "limits the number of suggestions");
    check(checker.suggest("").empty() && checker.suggest(std::string(10000, 'a')).empty(), "handles extreme lengths");
}

void testText(const SpellChecker& checker) {
    check(mistakesIn(checker, "I recieve mail, but teh mail is late.") == "recieve@3 teh@21 ", "finds mistakes and their columns");
    check(mistakesIn(checker, "\u201cCaf\u00e9\u201d \u2014 teh") == "teh@10 ", "counts accented letters and curly quotes as one column");
    check(mistakesIn(checker, "Don\u2019t say 'hello' to the cats\u2019 owner, O.K.?").empty(), "understands apostrophes and quotes");
    check(mistakesIn(checker, "bob@exampel.com https://exampel.com/teh main.cpp snake_caze 3rd 1980s NASA NASA's").empty(),
          "skips addresses, code, numbers, and acronyms");
    check(mistakesIn(checker, "End of teh.Next") == "teh@8 ", "checks words on both sides of a full stop");
    check(mistakesIn(checker, "").empty() && mistakesIn(checker, " \t ... ''' \r").empty(), "handles lines without words");
    check(mistakesIn(checker, "\xff\xfe teh \xe2\x80") == "teh@4 ", "survives text that isn't valid UTF-8");
}

}  // namespace

int main() {
    std::ifstream dictionary("Dictionary.txt");
    const SpellChecker checker(dictionary);
    check(checker.size() > 200000, "loads the dictionary");
    testWordTable();
    testEditDistance();
    testWords(checker);
    testSuggestions(checker);
    testText(checker);
    std::cout << (failures == 0 ? "\nAll tests passed\n" : "\nSome tests failed\n");
    return failures == 0 ? 0 : 1;
}

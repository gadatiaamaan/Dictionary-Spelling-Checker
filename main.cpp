#include "SpellChecker.h"

#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

void showSuggestions(const std::vector<std::string>& suggestions) {
    if (suggestions.empty()) {
        std::cout << "no suggestions";
    }
    for (std::size_t i = 0; i < suggestions.size(); ++i) {
        std::cout << (i == 0 ? "" : ", ") << suggestions[i];
    }
    std::cout << "\n";
}

// Lists every mistake as file:line:column, which editors can open directly
int checkFile(const SpellChecker& checker, const std::string& path) {
    std::ifstream file(path);
    std::string line;
    std::map<std::string, std::vector<std::string>> known;  // Suggestions for words seen before
    int mistakes = 0;
    for (int number = 1; std::getline(file, line); ++number) {
        for (const Mistake& mistake : checker.check(line)) {
            auto found = known.find(mistake.word);
            if (found == known.end()) {
                found = known.emplace(mistake.word, checker.suggest(mistake.word)).first;
            }
            std::cout << path << ":" << number << ":" << mistake.column << ": " << mistake.word << " -> ";
            showSuggestions(found->second);
            ++mistakes;
        }
    }
    if (!file.eof()) {
        std::cerr << "Can't read " << path << "\n";
        return -1;
    }
    return mistakes;
}

void checkUntilQuit(const SpellChecker& checker) {
    std::cout << "Checking against " << checker.size() << " words.\n"
              << "Enter a word or a sentence, or QUIT to stop.\n";
    std::string line;
    while (std::cout << "\n> " << std::flush && std::getline(std::cin, line)) {
        if (line == "QUIT" || line == "quit") {
            return;
        }
        const std::vector<Mistake> mistakes = checker.check(line);
        if (mistakes.empty() && line.find_first_not_of(" \t\r") != std::string::npos) {
            std::cout << "No mistakes found\n";
        }
        for (const Mistake& mistake : mistakes) {
            std::cout << mistake.word << " -> ";
            showSuggestions(checker.suggest(mistake.word));
        }
    }
    std::cout << "\n";
}

}  // namespace

// Returns 0 if there are no mistakes, 1 if there are, and 2 if something went wrong
int main(int argc, char* argv[]) {
    std::ifstream dictionary("Dictionary.txt");
    if (!dictionary) {
        std::cerr << "Can't open Dictionary.txt. Run this from the project folder.\n";
        return 2;
    }
    const SpellChecker checker(dictionary);
    if (argc == 1) {
        checkUntilQuit(checker);
        return 0;
    }

    int total = 0;
    bool failed = false;
    for (int i = 1; i < argc; ++i) {
        const int mistakes = checkFile(checker, argv[i]);
        failed = failed || mistakes < 0;
        total += mistakes > 0 ? mistakes : 0;
    }
    if (failed) {
        return 2;
    }
    std::cout << total << (total == 1 ? " mistake" : " mistakes") << " found\n";
    return total == 0 ? 0 : 1;
}

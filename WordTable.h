#ifndef WORD_TABLE_H
#define WORD_TABLE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// A list of words with a hash table for finding them quickly. Words keep the
// order they were added in, and each is stored once.
//
// The table holds positions in the list. When two words land on the same slot,
// the second takes the next free one (open addressing with linear probing).
class WordTable {
public:
    WordTable();

    void add(std::string_view word);  // Has no effect if the word is there

    // The word's position in the list, or nothing if it isn't there
    std::optional<std::size_t> find(std::string_view word) const;
    bool contains(std::string_view word) const { return find(word).has_value(); }

    const std::vector<std::string>& words() const { return words_; }

private:
    std::size_t findSlot(std::string_view word) const;
    void grow();

    std::vector<std::string> words_;
    std::vector<std::uint32_t> slots_;  // A position plus 1, or 0 when empty
};

#endif

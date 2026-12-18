#include "WordTable.h"

namespace {

// FNV-1a, a simple hash that spreads similar words across the table
std::uint64_t hash(std::string_view word) {
    std::uint64_t result = 14695981039346656037u;
    for (const char c : word) {
        result ^= static_cast<unsigned char>(c);
        result *= 1099511628211u;
    }
    return result;
}

}  // namespace

WordTable::WordTable() : slots_(1024, 0) {}

// The slot that holds the word, or the empty slot where it belongs. The word
// itself is compared, so two words with the same hash are never confused.
std::size_t WordTable::findSlot(std::string_view word) const {
    const std::size_t mask = slots_.size() - 1;  // The size is always a power of 2
    std::size_t slot = static_cast<std::size_t>(hash(word)) & mask;
    while (slots_[slot] != 0 && words_[slots_[slot] - 1] != word) {
        slot = (slot + 1) & mask;
    }
    return slot;
}

std::optional<std::size_t> WordTable::find(std::string_view word) const {
    const std::uint32_t entry = slots_[findSlot(word)];
    if (entry == 0) {
        return std::nullopt;
    }
    return entry - 1;
}

void WordTable::add(std::string_view word) {
    if (contains(word)) {
        return;
    }
    if ((words_.size() + 1) * 2 > slots_.size()) {
        grow();  // At most half full, so there are few collisions
    }
    const std::size_t slot = findSlot(word);
    words_.emplace_back(word);
    slots_[slot] = static_cast<std::uint32_t>(words_.size());
}

void WordTable::grow() {
    slots_.assign(slots_.size() * 2, 0);
    for (std::size_t i = 0; i < words_.size(); ++i) {
        slots_[findSlot(words_[i])] = static_cast<std::uint32_t>(i + 1);
    }
}

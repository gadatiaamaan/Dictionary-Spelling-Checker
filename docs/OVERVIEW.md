# Spell Checker at a Glance

**A spell checker that finds mistakes in words, sentences, and files, and puts the most likely correction first. Written in C++17 with a hash table built from scratch.**

---

## In plain terms

Finding a misspelled word is the easy part: look it up, and see if it's there. The hard part is working out what the person meant.

This spell checker does both:

- **Checks text and files:** it shows each mistake with its line and position.
- **Suggests what you meant:** "recieve" gives "receive" first, because it's the closest common word.
- **Knows how words change:** it accepts "stopped" but not "stoped", and "Monday" but not "monday".
- **Ignores what isn't a mistake:** web addresses, code, numbers, and acronyms.

## For engineers

A **C++17** program with no dependencies, built from three parts: a hash table, word rules, and a ranked search for suggestions.

- **Hash table from scratch:** open addressing with linear probing and FNV-1a hashing, kept at most half full.
- **Edit distance:** Damerau-Levenshtein (the optimal string alignment version), which counts swapped letters as one mistake. It stops early when a word is too different.
- **Ranking:** combines distance, how common the word is, and whether the first letter matches.
- **Unicode-aware positions:** accented letters and curly quotes count as one column.
- **Fits into scripts:** standard `file:line:column` output and meaningful exit codes.

---

## A two-minute tour

Start it with `make run`, then try these:

| Enter | What it shows |
|---|---|
| `recieve` | Swapped letters, with "receive" first |
| `I'll vist teh libary tommorow` | Several mistakes in one sentence |
| `stoped` | Spelling rules for word endings |
| `see you monday` | A missing capital letter |
| `NASA's site is https://nasa.gov` | No false alarms |

To check a file, run `./spellcheck README.md`.

---

## Questions and answers

**Why a hash table?**
Each word in the text needs a lookup. A hash table takes about the same time whether the dictionary has 200 words or 240,000.

**How does it choose the first suggestion?**
Closeness matters most, then how common the word is. "Teh" is one change from both "the" and "tech", but "the" is far more common. Matching the first letter also helps, because people rarely get it wrong.

**What were the hardest problems?**
- **A bigger dictionary isn't always better.** Rare words can hide real mistakes: "stope" is a mining term, which made "stoped" look correct. Testing on real text is what found these.
- **Word endings.** Storing every form of every word would make the dictionary several times larger. Rules cover most of them, but English has exceptions, such as "visited" with one T and "admitted" with two.
- **Deciding what to skip.** Too many false alarms make a spell checker useless, so addresses, code, and acronyms have their own tests.

**Why rebuild it?**
The first version had 200 words, and its only suggestion was the first word it knew with the same first letter. A shortcut for the word "America" also made it accept almost anything that starts with "a".

**How accurate is it?**
The first suggestion was right for 85 of 95 common misspellings, and the right word was in the top five for all of them. I used that list while improving it, so expect somewhat lower results on other mistakes.

**What are its limits?**
It doesn't check grammar or meaning, so it won't notice "there" used for "their". It only knows English.

**What's next?**
A personal word list, and using the words nearby to choose better suggestions.

---

## Key facts

| | |
|---|---|
| **Stack** | C++17 and Make, with no other dependencies |
| **Data structure** | Hash table with open addressing |
| **Algorithm** | Damerau-Levenshtein distance, ranked by word frequency |
| **Dictionary** | About 240,000 words, mostly from a public domain source |
| **Tests** | 29 checks: `make test` |
| **Setup** | One command: `make run` |

## Links

- **Source code:** [github.com/gadatiaamaan/Dictionary-Spelling-Checker](https://github.com/gadatiaamaan/Dictionary-Spelling-Checker)
- **Run it, and read about the dictionary:** [README.md](../README.md)

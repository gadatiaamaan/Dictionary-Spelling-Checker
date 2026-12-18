# Spell Checker

[![CI](https://github.com/gadatiaamaan/Dictionary-Spelling-Checker/actions/workflows/ci.yml/badge.svg)](https://github.com/gadatiaamaan/Dictionary-Spelling-Checker/actions/workflows/ci.yml)

A C++17 spell checker that finds mistakes in words, sentences, and whole files, and suggests corrections. It uses a hash table written from scratch, and has no dependencies.

**The short version:** the [Overview](docs/OVERVIEW.md) covers what it does and how it's built, in two minutes.

```
> I recieve mail tommorow
recieve -> receive, relieve, received, receives, retrieve
tommorow -> tomorrow, tommyrot
```

## Run it

You need `make` and a C++17 compiler.

```sh
make run        # build and start the spell checker
make test       # run the tests
make sanitize   # run the tests with memory and undefined behavior checks
make leakcheck  # run the tests under Valgrind (Linux)
```

### Check files

```sh
make
./spellcheck essay.txt notes.txt
```

Each mistake is shown with its file, line, and column, such as `essay.txt:3:14: recieve -> receive`. The exit code is 0 if there are no mistakes, 1 if there are, and 2 if a file can't be read, so it can be used in scripts.

## How it works

1. **Find the words.** Web addresses, code, numbers, and acronyms are skipped.
2. **Look each one up.** The hash table finds a word in about the same time whatever the size of the dictionary. If the word isn't there, the checker tries it without its ending, so "baked" is accepted because of "bake".
3. **Suggest corrections.** The checker finds every dictionary word that is at most two changes away. A change is adding, removing, or replacing a letter, or swapping two neighbors. It puts the closest and most common words first.

## How well it works

On 95 common misspellings, the first suggestion was right for 85, and the right word was in the top five for all 95. I used the same list while improving the checker, so expect somewhat lower results on other mistakes.

Suggestions take about 20 milliseconds per misspelled word on my computer.

## The dictionary

`Dictionary.txt` has about 240,000 words, with the most common first. Most come from Webster's Second International Dictionary (1934), which is in the public domain. I added modern words and contractions, and ordered the common words by how often they appear in software documentation.

Add a word by putting it on its own line. Names need a capital letter.

## Limits

- It checks spelling, not grammar or meaning. It won't notice "there" used for "their".
- It accepts some rare words that are more likely to be typos.
- It only knows English.

## Files

| File | Contents |
| --- | --- |
| `main.cpp` | Reads words and files, and prints results |
| `SpellChecker` | Word rules, suggestions, and finding mistakes in text |
| `WordTable` | The hash table |
| `Dictionary.txt` | The word list |
| `tests/test_spell_checker.cpp` | The tests |

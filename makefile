CXX ?= g++
CXXFLAGS ?= -O2
override CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion

OBJECTS = SpellChecker.o WordTable.o

.PHONY: all run test sanitize leakcheck clean

all: spellcheck

spellcheck: main.o $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_spell_checker: tests/test_spell_checker.o $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

%.o: %.cpp SpellChecker.h WordTable.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: spellcheck
	./spellcheck

test: test_spell_checker
	./test_spell_checker

# Runs the tests with checks for memory errors and undefined behavior
sanitize:
	$(CXX) $(CXXFLAGS) -g -fsanitize=address,undefined -fno-sanitize-recover=all tests/test_spell_checker.cpp $(OBJECTS:.o=.cpp) -o test_sanitize
	./test_sanitize

# Needs Valgrind, which is available on Linux
leakcheck: test_spell_checker
	valgrind --leak-check=full --error-exitcode=1 ./test_spell_checker

clean:
	rm -f *.o tests/*.o spellcheck test_spell_checker test_sanitize

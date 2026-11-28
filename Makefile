CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
SOURCES = main.cpp menu.cpp game.cpp editor.cpp auth.cpp question.cpp \
          default_questions.cpp theory.cpp console.cpp fileio.cpp sha256.cpp

ethics_quiz: $(SOURCES) $(wildcard *.h)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o ethics_quiz

clean:
	rm -f ethics_quiz *.o temp.tmp

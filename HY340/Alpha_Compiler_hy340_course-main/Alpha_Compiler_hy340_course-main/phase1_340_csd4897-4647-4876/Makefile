CXX = g++
LEX = flex
CXXFLAGS = -Wall -Wextra -g -std=c++14 -Wno-unused-function

LEXFILE = alpha.l
CXXFILES = lex.yy.cpp
OBJECTS = $(CXXFILES:.cpp=.o)
EXECUTABLE = lexer

all: $(EXECUTABLE)

$(EXECUTABLE): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lfl

lex.yy.cpp: $(LEXFILE)
	$(LEX) -o lex.yy.cpp $(LEXFILE)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(CXXFILES) $(EXECUTABLE) $(OBJECTS)

.PHONY: all clean
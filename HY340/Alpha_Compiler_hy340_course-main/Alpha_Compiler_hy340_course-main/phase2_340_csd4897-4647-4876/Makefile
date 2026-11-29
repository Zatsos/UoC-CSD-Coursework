CXX = g++
LEX = flex
YACC = bison
CXXFLAGS = -Wall -Wextra -g -std=c++14
YACCFLAGS = -v -d -Wno-other
LEXFILE = alpha.l
YACCFILE = parser.y
SOURCES = lex.yy.cpp parser.tab.cpp
OBJECTS = $(SOURCES:.cpp=.o)
EXECUTABLE = parser
TEMP_FILES = $(SOURCES) $(OBJECTS) parser.tab.hpp parser.output parser.dot parser.tab.c

.PHONY: all clean temp rebuild

all: build cleanup

build: $(EXECUTABLE)
	@echo "build completed"

$(EXECUTABLE): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lfl

parser.tab.cpp parser.tab.hpp: $(YACCFILE)
	$(YACC) $(YACCFLAGS) -o parser.tab.cpp $(YACCFILE)

lex.yy.cpp: $(LEXFILE) parser.tab.hpp
	$(LEX) -o lex.yy.cpp $(LEXFILE)

lex.yy.o: lex.yy.cpp parser.tab.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

parser.tab.o: parser.tab.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

cleanup:
	@rm -f $(TEMP_FILES)

clean:
	@rm -f $(EXECUTABLE) $(TEMP_FILES)

.SECONDARY: $(SOURCES) $(OBJECTS) parser.tab.hpp
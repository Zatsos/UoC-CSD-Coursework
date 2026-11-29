CXX = g++
LEX = flex
YACC = bison
CXXFLAGS = -Wall -Wextra -g -std=c++14 -pedantic
YACCFLAGS = -v -d -Wno-other

SOURCES = parser.tab.cpp lex.yy.cpp icode.cpp symbol_table.cpp
OBJECTS = $(SOURCES:.cpp=.o)
TEMP_FILES = parser.tab.cpp parser.tab.hpp parser.output lex.yy.cpp $(OBJECTS)

all: parser
	rm -f $(TEMP_FILES)

parser: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lfl

parser.tab.cpp parser.tab.hpp: parser.y
	$(YACC) $(YACCFLAGS) -o parser.tab.cpp parser.y

lex.yy.cpp: alpha.l parser.tab.hpp
	$(LEX) -o lex.yy.cpp alpha.l

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f parser $(TEMP_FILES)

.PHONY: all clean
CXX = g++
LEX = flex
YACC = bison
CXXFLAGS = -Wall -Wextra -g -std=c++14 -pedantic
YACCFLAGS = -v -d -Wno-other
COMPILER_SOURCES = parser.tab.cpp lex.yy.cpp icode.cpp symbol_table.cpp target_code.cpp
COMPILER_OBJECTS = $(COMPILER_SOURCES:.cpp=.o)
VM_OBJECTS = vm.o

COMPILER = parser
VM = alpha_vm

all: $(COMPILER) $(VM)
	rm -f icode.o lex.yy.cpp lex.yy.o parser.tab.cpp parser.tab.hpp parser.tab.o symbol_table.o target_code.o vm.o parser.output

$(COMPILER): $(COMPILER_OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lfl

$(VM): $(VM_OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

parser.tab.cpp parser.tab.hpp: parser.y
	$(YACC) $(YACCFLAGS) -o parser.tab.cpp parser.y

lex.yy.cpp: alpha.l parser.tab.hpp
	$(LEX) -o lex.yy.cpp alpha.l

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@
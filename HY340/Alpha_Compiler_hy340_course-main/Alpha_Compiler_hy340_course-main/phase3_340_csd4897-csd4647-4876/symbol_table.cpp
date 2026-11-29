#include "icode.h"
#include <unordered_map>
#include <vector>
#include <iostream>
#include <map>
#include <algorithm> 

extern int function_depth;
extern int current_scope;
extern std::unordered_map<std::string, std::vector<Symbol*>> symbolTable;
extern std::unordered_map<std::string, std::unordered_map<int, bool>> reportedErrors;
extern int yylineno;
extern void print_error(const std::string& message);



 Symbol* lookup(const std::string& name, bool isGlobal, bool reportError) {
    int startScope = isGlobal ? 0 : current_scope;

    for (int scope = startScope; scope >= 0; scope--) {
        auto it = symbolTable.find(name);
        if (it != symbolTable.end()) {
            for (auto& symbol : it->second) {
                if (symbol->scope == scope && symbol->active) {
                    if (symbol->scope == 0 || symbol->type == LIBRARY_FUNCTION) {
                        return symbol;
                    }
                    
                    if (symbol->type == USER_FUNCTION) {
                        return symbol;
                    }
                    
                    if (symbol->scope < current_scope && function_depth > 1) {
                        if (reportError && (!reportedErrors.count(name) || !reportedErrors[name].count(yylineno))) {
                            print_error("Error: Cannot access '" + name + "' inside nested function at line " + std::to_string(yylineno));
                            reportedErrors[name][yylineno] = true;
                        }
                        return nullptr;
                    }
                    return symbol;
                }
            }
        }
        if (isGlobal) break;
    }
    
    if (isGlobal && reportError) {
        print_error("Error: Global variable '" + name + "' not found at line " + std::to_string(yylineno));
    }
    return nullptr;
}

void insert(const std::string& name, int type, int line) {
    int insertScope = current_scope;
    
    if (type == 3) { 
        insertScope = std::max(0, current_scope - 1);  
    } else if (type == 2) { 
        insertScope = current_scope; 
    } else if (function_depth == 0 && current_scope == 0) {
        insertScope = 0;  
    }

    auto it = symbolTable.find(name);
    if (it != symbolTable.end()) {
        for (const auto& symbol : it->second) {
            if (symbol->scope == insertScope && symbol->active) {
                print_error("Error: Symbol '" + name + "' is already defined in this scope at line " + std::to_string(symbol->line));
                return;
            }
        }
    }

    if (type != 4) { 
        auto libIt = symbolTable.find(name);
        if (libIt != symbolTable.end()) {
            for (const auto& symbol : libIt->second) {
                if (symbol->type == 4) { 
                    std::string errorMsg;
                    if (type == 2) { 
                        errorMsg = "Error: Use of library function name '" + name + "' as a formal argument at line " + std::to_string(line);
                    } else if (type == 3) { 
                        errorMsg = "Error: Redeclaration of library function '" + name + "' at line " + std::to_string(line);
                    } else {
                        errorMsg = "Error: Shadowing of library function '" + name + "' at line " + std::to_string(line);
                    }
                    print_error(errorMsg);
                    return;
                }
            }
        }
    }

    Symbol* symbol = new Symbol();
    symbol->name = name;
    symbol->type = type;
    symbol->scope = insertScope;
    symbol->line = line;
    symbol->active = true;
    
    symbolTable[name].push_back(symbol);
}

void initializeSymbolTable() {
    std::vector<std::string> libraryFunctions = {
        "print", "input", "objectmemberkeys", "objecttotalmembers",
        "objectcopy", "totalarguments", "argument", "typeof",
        "strtonum", "sqrt", "cos", "sin"
    };

    for (const auto& funcName : libraryFunctions) {
        insert(funcName, LIBRARY_FUNCTION, 0);
    }
}


void hideSymbols(int scope) {
    for (auto& entry : symbolTable) {
        for (auto& symbol : entry.second) {
            if (symbol->scope == scope) {
    symbol->active = false;
}
        }
    }
}

void enterScope() {
    current_scope++;
}

void exitScope() {
    hideSymbols(current_scope);
    current_scope--;
}

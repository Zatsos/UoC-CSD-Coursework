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

    if (!isGlobal && function_depth > 0) {
        auto it = symbolTable.find(name);
        if (it != symbolTable.end()) {
            for (int scope = current_scope; scope >= 0; scope--) {
                for (auto& symbol : it->second) {
                    if (symbol->scope == scope && symbol->active && 
                        symbol->type == FORMAL_ARGUMENT) {
                        return symbol;
                    }
                }
            }
        }
    }

    for (int scope = startScope; scope >= 0; scope--) {
        auto it = symbolTable.find(name);
        if (it != symbolTable.end()) {
            for (auto& symbol : it->second) {
                if (symbol->scope == scope && symbol->active) {
                    if (!isGlobal && function_depth > 0 && scope == current_scope && 
                        symbol->type == FORMAL_ARGUMENT) {
                        continue;
                    }
                    
                    if (symbol->scope == 0 || symbol->type == LIBRARY_FUNCTION) {
                        return symbol;
                    }
                    
                    if (symbol->type == USER_FUNCTION) {
                        return symbol;
                    }
                    
                    if (symbol->scope < current_scope && symbol->scope > 0 && function_depth > 1) {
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
    
    if (type == USER_FUNCTION) { 
        insertScope = std::max(0, current_scope - 1);  
    } else if (type == FORMAL_ARGUMENT) { 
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

    if (type != LIBRARY_FUNCTION) { 
        auto libIt = symbolTable.find(name);
        if (libIt != symbolTable.end()) {
            for (const auto& symbol : libIt->second) {
                if (symbol->type == LIBRARY_FUNCTION) { 
                    std::string errorMsg;
                    if (type == FORMAL_ARGUMENT) { 
                        errorMsg = "Error: Use of library function name '" + name + "' as a formal argument at line " + std::to_string(line);
                    } else if (type == USER_FUNCTION) { 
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
    
    if (type == FORMAL_ARGUMENT) {
        symbol->space = Symbol::FORMAL_ARG;
        symbol->offset = formal_arg_offset;
    } else if (insertScope == 0) {
        symbol->space = Symbol::PROGRAM_VAR;
        symbol->offset = program_var_offset++;
    } else {
        symbol->space = Symbol::FUNCTION_LOCAL;
        symbol->offset = function_local_offset++;
    }
    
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
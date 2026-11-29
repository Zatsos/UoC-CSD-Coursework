%{
#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <map>
#include <cstring>
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_RESET   "\x1b[0m"

extern FILE* yyin;
extern int yylineno;
extern char* yytext;
extern int yylex();
void yyerror(const char* s);

enum SymbolType { 
    GLOBAL_VARIABLE, 
    LOCAL_VARIABLE, 
    FORMAL_ARGUMENT, 
    USER_FUNCTION, 
    LIBRARY_FUNCTION
};

struct Symbol {
    std::string name;
    SymbolType type;
    int scope;
    int line;
    bool active;
};

/*Domh gia tin apofygi diplotypon minimaton sfalmatos
krataei ena record gia kathe metavliti kai grammi opou exei idi anaferthe sfalma */
std::unordered_map<std::string, std::unordered_map<int, bool>> reportedErrors;
std::unordered_map<std::string, std::vector<Symbol>> symbolTable;
void insert(const std::string& name, SymbolType type, int line);
int anonymous_function_counter = 0;
int function_depth = 0;
int loop_depth = 0;
int current_scope = 0;

/*  Apenergopoiei ta symbola sto kathorimseno scope ,diatrexei olo to symbol table kai orizei ta active flags se false */
void hideSymbols(int scope) {
    for (auto& entry : symbolTable) {
        for (auto& symbol : entry.second) {
            if (symbol.scope == scope) {
                symbol.active = false;
            }
        }
    }
}

void print_error(const std::string& message) {
    std::cerr << ANSI_COLOR_RED << message << ANSI_COLOR_RESET << std::endl;
}

/* Exodos apo to trexon scope */
void exitScope() {
    hideSymbols(current_scope);
    current_scope--;
}

std::string getSymbolTypeString(SymbolType type) {
    switch(type) {
        case GLOBAL_VARIABLE: return "global variable";
        case LOCAL_VARIABLE: return "local variable";
        case FORMAL_ARGUMENT: return "formal argument";
        case USER_FUNCTION: return "user function";
        case LIBRARY_FUNCTION: return "library function";
        default: return "unknown";
    }
}

/* Ektyposi olou tou Symbol Table */
void printSymbolTable() {
    // Dimiourgoume ena map pou organonei ta symbola ana scope gia kalytero output
    std::map<int, std::vector<Symbol>> scopedSymbols;
    // Antigrafoume ola ta symbola se mia domi organomeni kata scope
    for (const auto& entry : symbolTable) {
        for (const auto& symbol : entry.second) {
            scopedSymbols[symbol.scope].push_back(symbol);
        }
    }
    // Gia kathe scope taksinomoume ta symbola kata arithmo grammis
    for (auto& scopePair : scopedSymbols) {
        std::sort(scopePair.second.begin(), scopePair.second.end(), 
                  [](const Symbol& a, const Symbol& b) { return a.line < b.line; });
        std::cout << "------------     Scope #" << scopePair.first << "     ------------" << std::endl;
        for (size_t i = 0; i < scopePair.second.size(); i++) {
            const auto& symbol = scopePair.second[i];
            std::cout << "\"" << symbol.name << "\" "
                      << "[" << getSymbolTypeString(symbol.type) << "] "
                      << "(line: " << symbol.line << ") "
                      << "(scope " << symbol.scope << ")"
                      << std::endl;
            // Eidiki grammi diaxorismou meta tis library functions
            if (scopePair.first == 0 && symbol.line == 0 && 
                i + 1 < scopePair.second.size() && scopePair.second[i + 1].line > 0) {
                std::cout << "--------------------------------------------" << std::endl;
            }
        }
    }
}

/* Arxikopoiisi tou Symbol Table me tis prokathorismenes synartiseis vivliothikis */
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

/*  Anazitisi symvolou me vasi to onoma kai tous kanones emveleias. Ksekinaei apo to trexon scope kai proxoraei pros ta eksw */
Symbol* lookup(const std::string& name, bool isGlobal = false, bool reportError = false) {
    // If isGlobal=true, start from scope 0, otherwise from the current_scope
    int startScope = isGlobal ? 0 : current_scope;
    // Search from the startScope down to the global scope
    for (int scope = startScope; scope >= 0; scope--) {
        auto it = symbolTable.find(name);
        if (it != symbolTable.end()) {
            for (auto& symbol : it->second) {
                if (symbol.scope == scope && symbol.active) {
                    // Global symbols and library functions are always accessible
                    if (symbol.scope == 0 || symbol.type == LIBRARY_FUNCTION) {
                        return &symbol;
                    }
                    // The key change: User functions should be accessible from nested functions
                    if (symbol.type == USER_FUNCTION) {
                        return &symbol;
                    }                   
                    // For variables, maintain the nested function access restriction
                    if (symbol.scope < current_scope && function_depth > 1) {
                        if (reportError && (!reportedErrors.count(name) || !reportedErrors[name].count(yylineno))) {
                            print_error("Error: Cannot access '" + name + "' inside nested function at line " + std::to_string(yylineno));
                            reportedErrors[name][yylineno] = true;
                        }
                        return nullptr;
                    }
                    return &symbol;
                }
            }
        }
        // If we're only looking in the global scope, stop after the first iteration
        if (isGlobal) break;
    }
    if (isGlobal && reportError) {
        print_error("Error: Global variable '" + name + "' not found at line " + std::to_string(yylineno));
    }
    return nullptr;
}

/* Eisagei ena neo symbolo sto Symbol Table, akolouthontas tous kanones emveleias  */
void insert(const std::string& name, SymbolType type, int line) {
    int insertScope = current_scope;
    // Eidikes periptoseis gia to scope eisagogis
    if (type == USER_FUNCTION) {
        insertScope = std::max(0, current_scope - 1);  
    } else if (type == FORMAL_ARGUMENT) {
        insertScope = current_scope; 
    } else if (function_depth == 0 && current_scope == 0) {
        insertScope = 0;  
    }
    // Elegxos an to symbolo yparxei idi sto idio scope
    auto it = symbolTable.find(name);
    if (it != symbolTable.end()) {
        for (const auto& symbol : it->second) {
            if (symbol.scope == insertScope && symbol.active) {
                print_error("Error: Symbol '" + name + "' is already defined in this scope at line " + std::to_string(symbol.line));
                return;
            }
        }
    }
    // Eidikos elegxos gia sygkrousis me library functions
if (type != LIBRARY_FUNCTION) {
    auto libIt = symbolTable.find(name);
    if (libIt != symbolTable.end()) {
        for (const auto& symbol : libIt->second) {
            if (symbol.type == LIBRARY_FUNCTION) {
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
// Dimiourgia neou symbolou kai eisagogi sto Symbol Table
    Symbol symbol = {name, type, insertScope, line, true};
    symbolTable[name].push_back(symbol);
}

/*  Emfanizei minima sfalmatos an to lvalue einai synartisi  */
void validateLvalueForIncrementOrDecrement(const char* lvalue) {
    // Elegxos an to lvalue yparchei sto Symbol Table kai an einai synartisi
    Symbol* entry = lookup(lvalue);
    if (entry && (entry->type == USER_FUNCTION || entry->type == LIBRARY_FUNCTION)) {
        print_error("Error: Using " + std::string(entry->type == USER_FUNCTION ? "ProgramFunc" : "LibFunc") + 
                    " '" + std::string(lvalue) + "' as an lvalue at line " + std::to_string(yylineno));
    }
    // Se oles tis alles periptoseis (metavlites), epitrepetai i xrisi me ++ kai --
}

%}

%union {
    int intVal;
    double floatVal;
    char* strVal;
}

%type <intVal> expr term primary const
%type <strVal> lvalue member opt_id
%token <strVal> ID STRING
%token <intVal> NUMBER
%token <floatVal> REAL_NUMBER

%token IF ELSE WHILE FOR FUNCTION RETURN BREAK CONTINUE AND OR LOCAL TRUE FALSE NIL NOT
%token ASSIGN PLUS MINUS STAR DIV MOD EQUAL NOT_EQUAL PLUS_PLUS MINUS_MINUS UMINUS PLUS_ASSIGN
%token GREATER LESS GREATER_EQUAL LESS_EQUAL
%token LEFT_PAREN RIGHT_PAREN LEFT_BRACE RIGHT_BRACE LEFT_BRACKET RIGHT_BRACKET
%token SEMICOLON COMMA COLON DOT DOUBLE_DOT SCOPE_RESOLUTION

%right ASSIGN
%left OR
%left AND
%nonassoc EQUAL NOT_EQUAL
%nonassoc GREATER GREATER_EQUAL LESS LESS_EQUAL
%left PLUS MINUS
%left STAR DIV MOD
%right NOT PLUS_PLUS MINUS_MINUS UMINUS PLUS_ASSIGN
%left DOT
%left LEFT_BRACKET RIGHT_BRACKET
%left LEFT_PAREN RIGHT_PAREN
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%%

program: 
       | program stmt
       ;

stmt: expr SEMICOLON
   | BREAK SEMICOLON {
        if (loop_depth == 0) {
            print_error("Error: Use of 'break' while not in a loop at line " + std::to_string(yylineno));
        }
    }
    | CONTINUE SEMICOLON {
        if (loop_depth == 0) {
            print_error("Error: Use of 'continue' while not in a loop at line " + std::to_string(yylineno));
        }
    }
    | ifstmt
    | whilestmt
    | forstmt
    | returnstmt
    | block
    | funcdef
    | SEMICOLON
    ;

expr: assignexpr 
    | expr PLUS expr
    | expr MINUS expr
    | expr STAR expr
    | expr DIV expr
    | expr MOD expr
    | expr GREATER expr
    | expr GREATER_EQUAL expr
    | expr LESS expr
    | expr LESS_EQUAL expr
    | expr EQUAL expr
    | expr NOT_EQUAL expr
    | expr AND expr
    | expr OR expr
    | term
    ;


term: LEFT_PAREN expr RIGHT_PAREN
    | MINUS expr %prec UMINUS
    | NOT expr
    | PLUS_PLUS lvalue { validateLvalueForIncrementOrDecrement($2); }
    | lvalue PLUS_PLUS { validateLvalueForIncrementOrDecrement($1); }
    | MINUS_MINUS lvalue { validateLvalueForIncrementOrDecrement($2); }
    | lvalue MINUS_MINUS { validateLvalueForIncrementOrDecrement($1); }
    | primary
    | function_call
    ;


primary: lvalue
       | objectdef
       | LEFT_PAREN funcdef RIGHT_PAREN
       | const
       ;

assignexpr: lvalue ASSIGN expr {
    if (strchr($1, '.') == NULL && strchr($1, '[') == NULL) { 
        Symbol* entry = lookup($1, false, false);  
        if (entry && entry->type == USER_FUNCTION) {
            print_error("Error: Using ProgramFunc '" + std::string($1) + "' as an lvalue at line " + std::to_string(yylineno));
        } else if (entry && entry->type == LIBRARY_FUNCTION) {
            print_error("Error: Using LibFunc '" + std::string($1) + "' as an lvalue at line " + std::to_string(yylineno));
        }
    }
}
| lvalue PLUS_ASSIGN expr {
    if (strchr($1, '.') == NULL && strchr($1, '[') == NULL) {
        Symbol* entry = lookup($1, false, false);  
        if (entry && entry->type == USER_FUNCTION) {
            print_error("Error: Using ProgramFunc '" + std::string($1) + "' as an lvalue at line " + std::to_string(yylineno));
        } else if (entry && entry->type == LIBRARY_FUNCTION) {
            print_error("Error: Using LibFunc '" + std::string($1) + "' as an lvalue at line " + std::to_string(yylineno));
        }
    }
}
| function_call ASSIGN expr {
    print_error("Error: Function call is not lvalue at line " + std::to_string(yylineno));
};


lvalue: ID {
    Symbol* sym = lookup($1, false, false); 
    if (!sym) {
        if (function_depth <= 1) {
            SymbolType type = (current_scope == 0) ? GLOBAL_VARIABLE : LOCAL_VARIABLE;
            insert($1, type, yylineno);
        } else if (!reportedErrors.count($1) || !reportedErrors[$1].count(yylineno)) {
            print_error("Error: Cannot access '" + std::string($1) + "' inside nested function at line " + std::to_string(yylineno));
            reportedErrors[$1][yylineno] = true;
        }
    }
    $$ = $1;
}
| LOCAL ID {
    if (function_depth == 0 && current_scope == 0) {
        insert($2, GLOBAL_VARIABLE, yylineno);
    } else {
        insert($2, LOCAL_VARIABLE, yylineno);
    }
    $$ = $2;
}
| SCOPE_RESOLUTION ID {
    lookup($2, true, true); 
    $$ = $2;
}
| member
;

member: lvalue DOT ID {
    $$ = $3;
}
| lvalue LEFT_BRACKET expr RIGHT_BRACKET {
    $$ = strdup("_index_access");  
}
| call DOT ID {
    $$ = $3;
}
| call LEFT_BRACKET expr RIGHT_BRACKET {
    $$ = strdup("_index_access");  
}
;

call: call_prefix callsuffix
    ;

call_prefix: lvalue
| LEFT_PAREN funcdef RIGHT_PAREN
| call
;

function_call: call
             ;

callsuffix: normcall
          | methodcall
          ;

normcall: LEFT_PAREN elist RIGHT_PAREN
        ;

methodcall: DOUBLE_DOT ID LEFT_PAREN elist RIGHT_PAREN
          ;

elist: expr
     | elist COMMA expr
     | 
     ;

objectdef: LEFT_BRACKET elist RIGHT_BRACKET
         | LEFT_BRACKET indexed RIGHT_BRACKET
         ;

indexed: indexedelem
       | indexed COMMA indexedelem
       ;

indexedelem: LEFT_BRACE expr COLON expr RIGHT_BRACE
            ;

block: LEFT_BRACE {
    if (function_depth == 0 || loop_depth > 0) {
        current_scope++;
    }
} stmt_list RIGHT_BRACE {
    if (function_depth == 0 || loop_depth > 0) {
        exitScope();
    }
}
| LEFT_BRACE RIGHT_BRACE {
    if (function_depth == 0 || loop_depth > 0) {
        current_scope++;
        exitScope();
    }
};

stmt_list: stmt
         | stmt_list stmt
         ;  

funcdef: FUNCTION {
    function_depth++;
    current_scope++;  
} opt_id {
    std::string funcName = $3 ? $3 : ("$" + std::to_string(anonymous_function_counter++));
    Symbol* existing = lookup(funcName, false, false);
    if (existing && existing->type != USER_FUNCTION) {
        print_error("Error: Function name '" + funcName + "' conflicts with existing " + 
                    getSymbolTypeString(existing->type) + " at line " + std::to_string(yylineno));
    } else {
        insert(funcName, USER_FUNCTION, yylineno);
    }
} LEFT_PAREN idlist RIGHT_PAREN block {
    exitScope(); 
    function_depth--;
};

opt_id: ID { $$ = $1; }
      | { $$ = nullptr; };

const: NUMBER { $$ = $1;}
     | REAL_NUMBER
     | STRING
     | NIL
     | TRUE
     | FALSE
     ;


idlist: ID {
    insert($1, FORMAL_ARGUMENT, yylineno);
}
| idlist COMMA ID {
    insert($3, FORMAL_ARGUMENT, yylineno);
}
|
;

ifstmt: IF LEFT_PAREN expr RIGHT_PAREN stmt %prec LOWER_THAN_ELSE
      | IF LEFT_PAREN expr RIGHT_PAREN stmt ELSE stmt
      ;

whilestmt: WHILE { 
    loop_depth++; 
} LEFT_PAREN expr RIGHT_PAREN stmt { 
    loop_depth--; 
}

forstmt: FOR {
    loop_depth++;
} LEFT_PAREN for_init SEMICOLON expr SEMICOLON expr_or_empty RIGHT_PAREN stmt {
    loop_depth--;
}

for_init: 
        | expr
        | for_init COMMA expr
        ;

expr_or_empty:
             | expr
             ;

returnstmt: RETURN expr SEMICOLON {
    if (function_depth == 0) {
        print_error("Error: Use of 'return' while not in a function at line " + std::to_string(yylineno));
    }
}
| RETURN SEMICOLON {
    if (function_depth == 0) {
        print_error("Error: Use of 'return' while not in a function at line " + std::to_string(yylineno));
    }
}

%%

/* Kaleitai aytomata apo ton Bison otan entopistei ena syntax error  */
void yyerror(const char* s) {
    extern int yylineno;
    extern char* yytext;
    print_error(std::string("Error: ") + s + " at line " + std::to_string(yylineno) + ", near token '" + yytext + "'");
}

int main(int argc, char **argv) {
    if (argc < 2) {
        return 1;
    }

    initializeSymbolTable();
    current_scope = 0; 
    yyin = fopen(argv[1], "r");
    int parse_result = yyparse();

    if (parse_result == 0) {
        std::cout << "Parsing completed successfully." << std::endl;
        std::cout << "\nSymbol Table:\n";
        printSymbolTable();
    } else {
        std::cerr << "Parsing failed." << std::endl;
    }
    fclose(yyin);
    return parse_result;
}
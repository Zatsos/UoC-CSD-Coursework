%{
#include <iostream>
#include <fstream>
#include <string>
#include <cstdio>
#include <vector>
#include <list>
#include <unordered_map>
#include <algorithm>
#include <map>
#include "icode.h"
#include <cstring>
#include <stack>
#include <set>
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_RESET   "\x1b[0m"

extern FILE* yyin;
extern int yylineno;
extern char* yytext;
extern int yylex();
void yyerror(const char* s);


std::stack<std::list<unsigned int>> if_falselist_stack;

bool in_boolean_context = false;
std::unordered_map<std::string, std::vector<Symbol*>> symbolTable;
std::unordered_map<std::string, std::unordered_map<int, bool>> reportedErrors;
void print_error(const std::string& message);
void printSymbolTable();
std::list<unsigned> newlist(unsigned quad);
std::list<unsigned> merge(std::list<unsigned>& list1, const std::list<unsigned>& list2);
void backpatch(std::list<unsigned>& list, unsigned label);
std::stack<std::string> function_name_stack;

int function_depth = 0;
int loop_depth = 0;
int current_scope = 0;
std::string current_function_name;
bool has_semantic_errors = false;
bool processing_function_arg = false;
int anonymous_function_counter = 0;


void print_error(const std::string& message) {
    std::cerr << ANSI_COLOR_RED << message << ANSI_COLOR_RESET << std::endl;
    has_semantic_errors = true;
}


%}


%union {
    int intVal;
    double floatVal;
    char* strVal;
    struct expr* exprVal;
    unsigned int quadLabel; 
    struct stmt_t* stmtVal; 
    bool boolVal;
}

%type <exprVal> expr term primary lvalue assignexpr objectdef funcdef function_call call call_prefix member elist indexed indexedelem for_update 
%type <stmtVal> stmt stmt_list block ifstmt whilestmt forstmt returnstmt
%type <quadLabel> M 
%type <intVal> const
%type <strVal> opt_id

%token <strVal> ID
%token <strVal> STRING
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
    { in_expr_sequence = false; }  // Initialize: not in expression sequence
| program {
    current_block_reachable = true;  // Each new statement is reachable
} stmt
    { }  // Process each statement in the program
;



stmt: expr SEMICOLON {
    // Handle expression statements that need boolean materialization
    // (expressions with pending jumps or boolean expressions with jump lists)
    if (!$1->pending_true_jumps.empty() || !$1->pending_false_jumps.empty() ||
        ($1->type == boolexpr_e && (!$1->truelist.empty() || !$1->falselist.empty()))) {
        
        // Create temporary variable to store boolean result
        expr* temp = newexpr(var_e);
        if ($1->type == boolexpr_e && $1->sym && istempname($1->sym->name)) {
            temp->sym = $1->sym;  // Reuse existing temp if available
        } else {
            temp->sym = newtemp();  // Create new temporary variable
        }
        
        // Generate code to assign true/false values
        unsigned int trueLabel = nextquadlabel();
        emit(assign, temp, newexpr_constbool(true), nullptr);
        
        unsigned int jumpLabel = nextquadlabel();
        emit(jump, nullptr, nullptr, (unsigned int)0);
        
        unsigned int falseLabel = nextquadlabel();
        emit(assign, temp, newexpr_constbool(false), nullptr);
        
        // Patch boolean expression jump lists
        if ($1->type == boolexpr_e) {
            backpatch($1->truelist, trueLabel);   // True jumps go to true assignment
            backpatch($1->falselist, falseLabel); // False jumps go to false assignment
        }
        
        // Handle pending jumps from complex boolean expressions
        if (!$1->pending_true_jumps.empty() || !$1->pending_false_jumps.empty()) {
            for (auto quad_num : $1->pending_true_jumps) {
                if (quad_num > 0 && quad_num <= quads.size()) {
                    if (quad_num == trueLabel) {
                        continue;  // Skip if already pointing to correct label
                    }
                    unsigned array_index = quad_num - 1;
                    quads[array_index].label = trueLabel & 0x7FFFFFFF;
                }
            }
            
            for (auto quad_num : $1->pending_false_jumps) {
                if (quad_num > 0 && quad_num <= quads.size()) {
                    unsigned array_index = quad_num - 1;
                    quads[array_index].label = falseLabel & 0x7FFFFFFF;
                }
            }
        }
        
        // Patch the jump after true assignment to continue execution
        unsigned int nextQuad = nextquadlabel();
        patchlabel(jumpLabel, nextQuad);
    }
    
    begin_expr_sequence();  // Start new expression sequence
    $$ = new stmt_t();
    resettemp();  // Reset temporary variable counter
}
| BREAK SEMICOLON {
    // Handle break statements - exit from loops
    end_expr_sequence();
    if (loop_depth == 0) {
        print_error("Error: Use of 'break' while not in a loop at line " + std::to_string(yylineno));
    }
    $$ = new stmt_t(false);  // Code after break is unreachable
    $$->breaklist = newlist(nextquadlabel());  // Track break jump for patching
    emit(jump, nullptr, nullptr, (unsigned int)0);  // Generate jump to loop exit
    resettemp();
}
| CONTINUE SEMICOLON {
    // Handle continue statements - jump to loop condition/update
    end_expr_sequence();
    
    if (loop_depth == 0) {
        print_error("Error: Use of 'continue' while not in a loop at line " + std::to_string(yylineno));
    } else {
        $$ = new stmt_t(false);  // Code after continue is unreachable
        $$->contlist = newlist(nextquadlabel());  // Track continue jump for patching
        emit(jump, nullptr, nullptr, (unsigned int)0);  // Generate jump to loop start
        current_block_reachable = false;
    }
    
    resettemp();
}
| ifstmt { 
    // Handle if statements
    end_expr_sequence();
    $$ = $1;  // Pass through the if statement result
    resettemp();
}
| whilestmt { 
    // Handle while loops
    end_expr_sequence();
    $$ = $1;  // Pass through the while statement result
    resettemp();
}
| forstmt { 
    // Handle for loops
    end_expr_sequence();
    $$ = $1;  // Pass through the for statement result
    resettemp();
}
| returnstmt { 
    // Handle return statements
    end_expr_sequence();
    $$ = $1;  // Pass through the return statement result
    // no resettemp() because return ends function execution
}
| block { 
    // Handle code blocks { ... }
    end_expr_sequence();
    $$ = $1;  // Pass through the block result
    resettemp();
}
| funcdef { 
    // Handle function definitions
    end_expr_sequence();
    $$ = new stmt_t();  // Function definition is a complete statement
    resettemp();
}
| SEMICOLON { 
    // Handle empty statements (just semicolon)
    end_expr_sequence();
    $$ = new stmt_t();  // Empty statement
    resettemp();
};

// Marker rule - captures current quad position for backpatching
// Used in control flow statements to mark positions for later jump patching
M: { 
    $$ = nextquadlabel();  // Return current quad number
}

expr: assignexpr { 
    // Pass through assignment expressions 
}

| expr PLUS expr {
    // Addition operation: expr1 + expr2
    // Performs compile-time evaluation for constant expressions
    if ($1->type == constnum_e && $3->type == constnum_e) {
        $$ = newexpr_constnum($1->numConst + $3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, add);
    }
}
| expr MINUS expr {
    // Subtraction operation: expr1 - expr2
    // Performs compile-time evaluation for constant expressions
    if ($1->type == constnum_e && $3->type == constnum_e) {
        $$ = newexpr_constnum($1->numConst - $3->numConst);
    } else {
        // Reuse temporary if left operand is already a temp
        if (istempexpr($1)) {
            $$ = newexpr(arithexpr_e);
            $$->sym = $1->sym;
            emit(sub, $$, $1, $3);
        } else {
            $$ = emit_binary_op($1, $3, sub);
        }
    }
}
| expr STAR expr {
    // Multiplication operation: expr1 * expr2
    // Performs compile-time evaluation for constant expressions
    if ($1->type == constnum_e && $3->type == constnum_e) {
        $$ = newexpr_constnum($1->numConst * $3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, mul);
    }
}
| expr DIV expr {
    // Division operation: expr1 / expr2
    // Performs compile-time evaluation for constant expressions, checks for division by zero
    if ($1->type == constnum_e && $3->type == constnum_e && $3->numConst != 0) {
        $$ = newexpr_constnum($1->numConst / $3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, division); 
    }
}
| expr MOD expr {
    // Modulo operation: expr1 % expr2
    // Performs compile-time evaluation for constant expressions, checks for division by zero
    if ($1->type == constnum_e && $3->type == constnum_e && $3->numConst != 0) {
        $$ = newexpr_constnum((int)$1->numConst % (int)$3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, mod);
    }
}
| expr GREATER expr {
    // Greater than comparison: expr1 > expr2
    // Creates boolean expression with jump lists for short-circuit evaluation
    $$ = create_bool_comparison(if_greater, $1, $3);
}
| expr GREATER_EQUAL expr {
    // Greater than or equal comparison: expr1 >= expr2
    $$ = create_bool_comparison(if_greatereq, $1, $3);
}
| expr LESS expr {
    // Less than comparison: expr1 < expr2
    $$ = create_bool_comparison(if_less, $1, $3);
}
| expr LESS_EQUAL expr {
    // Less than or equal comparison: expr1 <= expr2
    $$ = create_bool_comparison(if_lesseq, $1, $3);
}
| expr EQUAL expr {
    // Equality comparison: expr1 == expr2
    // Special handling for boolean expressions and table items
    expr* left;
    if ($1->type == boolexpr_e) {
        // Handle special cases for boolean expressions
        if ($1->is_not_expr && $1->sym) {
            left = newexpr(var_e);
            left->sym = $1->sym;
        } else if ($1->original_sym) {
            left = newexpr(var_e);
            left->sym = $1->original_sym;
        } else {
            left = emit_iftableitem($1);
        }
    } else {
        left = emit_iftableitem($1);
    }
    expr* right = emit_iftableitem($3);
    $$ = create_bool_comparison(if_eq, left, right);
}
| expr NOT_EQUAL expr {
    // Inequality comparison: expr1 != expr2
    // Special handling for boolean expressions and table items
    expr* left;
    if ($1->type == boolexpr_e && $1->is_not_expr) {
        left = newexpr(var_e);
        left->sym = $1->sym; 
    } else if ($1->type == boolexpr_e && $1->original_sym) {
        left = newexpr(var_e);
        left->sym = $1->original_sym;
    } else {
        left = emit_iftableitem($1);
    }
    expr* right = emit_iftableitem($3);
    $$ = create_bool_comparison(if_noteq, left, right);
}

| expr AND {
    // Boolean AND operation with short-circuit evaluation: expr1 && expr2
    // Left operand is evaluated first, right operand only if left is true
    in_boolean_context = true;
    
    if ($1->type == boolexpr_e) {
        $<exprVal>$ = $1;
    } else {
        $<exprVal>$ = prepare_bool_operand($1);
    }
} M expr {
    in_boolean_context = false;
    expr* left_bool = $<exprVal>3;
    unsigned int m_pos = $4;  // Position where right operand evaluation begins
    expr* right_operand = $5;

    // Handle function calls in boolean context with special evaluation
    if (right_operand->type == programfunc_e || 
        (right_operand->type == boolexpr_e && right_operand->is_func_call)) {
        if (right_operand->type == boolexpr_e && right_operand->is_func_call) {
            // Complex function call handling in boolean context
            std::vector<unsigned> param_quads;
            unsigned call_quad = 0;
            unsigned getretval_quad = 0;
            unsigned check_quad_start = (quads.size() > 10) ? quads.size() - 10 : 0;
            
            // Find the function call and return value quads
            for (int i = quads.size()-1; i >= (int)check_quad_start; i--) {
                if (quads[i].op == call) {
                    call_quad = i+1;
                }
                if (quads[i].op == getretval) {
                    getretval_quad = i+1;
                }
                if (call_quad > 0 && getretval_quad > 0) break;
            }
            
            // Find parameter setup quads
            if (call_quad > 0) {
                for (int i = call_quad-2; i >= 0 && i >= (int)(call_quad-10); i--) {
                    if (quads[i].op == param) {
                        param_quads.push_back(i+1);
                    } else if (quads[i].op != funcstart && quads[i].op != funcend) {
                        break;
                    }
                }
                std::reverse(param_quads.begin(), param_quads.end());
            }
            
            unsigned target_quad = param_quads.empty() ? call_quad : param_quads[0];
            
            if (target_quad == 0) {
                target_quad = nextquadlabel();
            }
            
            backpatch(left_bool->truelist, m_pos);
            
            unsigned if_eq_quad = 0;
            unsigned jump_quad = 0;
            
            // Find boolean evaluation quads for function result
            if (getretval_quad > 0) {
                for (unsigned i = getretval_quad; i < quads.size(); i++) {
                    if (quads[i].op == if_eq && quads[i].arg1 && quads[i].arg1->sym) {
                        if_eq_quad = i + 1;
                        
                        if (i+1 < quads.size() && quads[i+1].op == jump) {
                            jump_quad = i + 2;
                            break;
                        }
                    }
                }
            }
            
            // Set up result expression with proper jump tracking
            expr* expr_result = right_operand;
            expr_result->sym = right_operand->original_func ? right_operand->original_func->sym : right_operand->sym;
            expr_result->falselist = left_bool->falselist;
            
            if (if_eq_quad > 0) {
                expr_result->pending_true_jumps.push_back(if_eq_quad);
            }
            
            if (jump_quad > 0) {
                expr_result->pending_false_jumps.push_back(jump_quad);
            }
            
            $$ = expr_result;
        } else {
            $$ = handle_bool_function(right_operand, left_bool, m_pos, true); // true = AND op
        }
    } 
    // Handle temporary variables from materialized boolean expressions
    else if (right_operand->type == var_e && right_operand->sym && istempname(right_operand->sym->name)) {
        backpatch(left_bool->truelist, m_pos);
        
        // Find the false assignment for this temporary
        unsigned int falseLabel = 0;
        for (unsigned i = 0; i < quads.size(); i++) {
            if (quads[i].op == assign && 
                quads[i].result && quads[i].result->sym == right_operand->sym &&
                quads[i].arg1 && quads[i].arg1->type == constbool_e && 
                quads[i].arg1->boolConst == false) {
                falseLabel = i + 1;
                break;
            }
        }
        
        if (falseLabel > 0) {
            backpatch(left_bool->falselist, falseLabel);
        }
        
        $$ = right_operand;
    } 
    else {
        // Standard boolean operand handling
        $$ = handle_bool_operands(left_bool, right_operand, m_pos, true);
    }
}
| expr OR {
    // Boolean OR operation with short-circuit evaluation: expr1 || expr2
    // Left operand is evaluated first, right operand only if left is false
    in_boolean_context = true;
    $<exprVal>$ = prepare_bool_operand($1);
} M expr {
    in_boolean_context = false;
    expr* left_bool = $<exprVal>3;
    unsigned int m_pos = $4;  // Position where right operand evaluation begins
    expr* right_operand = $5;

    if (right_operand->type == programfunc_e) {
        $$ = handle_bool_function(right_operand, left_bool, m_pos, false);
    } else {
        $$ = handle_bool_operands(left_bool, right_operand, m_pos, false); 
    }
}
| term {
    // Pass through term expressions (parentheses, unary ops, literals, etc.)
    $$ = $1;
};


term: LEFT_PAREN expr RIGHT_PAREN { 
    // Parenthesized expression: (expr)
    $$ = $2; 
}
| MINUS expr %prec UMINUS {
    // Unary minus operation: -expr
    // Reuses temporary if operand is already a temp expression
    $$ = newexpr(arithexpr_e);
    if (istempexpr($2)) {
        $$->sym = $2->sym;  
    } else {
        $$->sym = newtemp();
    }
    emit(uminus, $$, $2, nullptr);
}

| NOT expr {
    // Logical NOT operation: !expr
    // Complex handling based on context and expression type
    if ($2->type == constbool_e) {
        // Handle constant boolean values
        if (in_boolean_context || processing_function_arg) {
            // In boolean context: create jump lists for short-circuit evaluation
            expr* result = newexpr(boolexpr_e);
            
            unsigned int ifQuad = nextquadlabel();
            emit(if_eq, nullptr, $2, newexpr_constbool(true));
            result->falselist = newlist(ifQuad);  // If constant is true, NOT result is false
            
            unsigned int jumpQuad = nextquadlabel();
            emit(jump, nullptr, nullptr, (unsigned int)0);
            result->truelist = newlist(jumpQuad);  // If constant is false, NOT result is true
            
            result->is_not_expr = true;
            $$ = result;
        } else {
            // Simple constant evaluation
            $$ = newexpr_constbool(!$2->boolConst);
        }
    } 
    else {
        // Handle non-constant expressions
        if (in_boolean_context || processing_function_arg) {
            // Convert expression to boolean condition first
            expr* condition;
            if ($2->type == boolexpr_e) {
                condition = $2;
            } else {
                condition = convert_to_bool_expr($2);
            }

            // Materialize boolean result and invert it
            expr* temp = materialize_bool_expr(condition, true, nullptr, false, false);

            expr* result;

            if (in_boolean_context) {
                // Special optimization for simple variables outside loops
                bool skip_condition_quads = ($2->type == var_e && $2->sym && loop_depth == 0);

                if (!skip_condition_quads) {
                    // Generate condition check for boolean context
                    unsigned int condCheckPos = nextquadlabel();
                    emit(if_eq, nullptr, temp, newexpr_constbool(true));

                    unsigned int jumpToExitPos = nextquadlabel();
                    emit(jump, nullptr, nullptr, (unsigned int)0);

                    result = newexpr(boolexpr_e);
                    result->truelist = newlist(condCheckPos);
                    result->falselist = newlist(jumpToExitPos);
                } else {
                    result = newexpr(boolexpr_e);
                }
                
                result->sym = temp->sym;
                result->is_not_expr = true;
                result->original_sym = $2->sym;
            } else {
                // Non-boolean context: return variable with inverted value
                result = newexpr(var_e);
                result->sym = temp->sym;
                result->is_not_expr = true;
                result->original_sym = $2->sym;
            }

            $$ = result;
        } else {
            // Simple boolean context handling
            if ($2->type == var_e) {
                // Variable: create boolean expression with inverted jump lists
                expr* result = newexpr(boolexpr_e);
                
                unsigned int ifQuad = nextquadlabel();
                emit(if_eq, nullptr, $2, newexpr_constbool(true));
                result->falselist = newlist(ifQuad);  // If var is true, NOT result is false
                
                unsigned int jumpQuad = nextquadlabel();
                emit(jump, nullptr, nullptr, (unsigned int)0);
                result->truelist = newlist(jumpQuad);  // If var is false, NOT result is true
                
                result->is_not_expr = true;
                result->original_sym = $2->sym;
                $$ = result;
            } else {
                // Other expression types: invert existing jump lists
                expr* condition;
                if ($2->type == boolexpr_e) {
                    condition = $2;
                } else {
                    condition = convert_to_bool_expr($2);
                }
                
                expr* result = newexpr(boolexpr_e);
                result->truelist = condition->falselist;  // Swap true/false lists
                result->falselist = condition->truelist;
                result->is_not_expr = true;
                if ($2->sym) {
                    result->original_sym = $2->sym;
                }
                $$ = result;
            }
        }
    }
}
| PLUS_PLUS lvalue { 
    // Pre-increment operation: ++var
    // Returns the value after incrementing
    validateLvalueForIncrementOrDecrement($2);
    
    if ($2->type == tableitem_e) {
        // Table element: table[key]++
        expr* val = emit_iftableitem($2);  
        emit(add, val, val, newexpr_constnum(1));
        expr* table = newexpr(var_e);
        table->sym = $2->sym;
        emit(tablesetelem, val, table, $2->index);  // Update table element
        $$ = val;  // Return incremented value
    } else {
        // Regular variable: var++
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(add, $2, $2, newexpr_constnum(1));
        emit(assign, $$, $2, nullptr);  // Return incremented value
    }
}
| lvalue PLUS_PLUS { 
    // Post-increment operation: var++
    // Returns the value before incrementing
    validateLvalueForIncrementOrDecrement($1); 
    
    if ($1->type == tableitem_e) {
        // Table element: table[key]++
        expr* table = newexpr(var_e);
        table->sym = $1->sym;
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();

        expr* val = emit_iftableitem($1);
        
        emit(assign, $$, val, nullptr);  // Save original value
        
        emit(add, val, val, newexpr_constnum(1));
        emit(tablesetelem, val, table, $1->index);  // Update table element
    } else {
        // Regular variable: var++
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(assign, $$, $1, nullptr);  // Save original value
        emit(add, $1, $1, newexpr_constnum(1));
    }
}

| MINUS_MINUS lvalue { 
    // Pre-decrement operation: --var
    // Returns the value after decrementing
    validateLvalueForIncrementOrDecrement($2); 
    
    if ($2->type == tableitem_e) {
        // Table element: --table[key]
        expr* val = emit_iftableitem($2);
        emit(sub, val, val, newexpr_constnum(1));
        expr* table = newexpr(var_e);
        table->sym = $2->sym;
        emit(tablesetelem, val, table, $2->index);  // Update table element
        $$ = val;  // Return decremented value
    } else {
        // Regular variable: --var
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(sub, $2, $2, newexpr_constnum(1));
        emit(assign, $$, $2, nullptr);  // Return decremented value
    }
}
| lvalue MINUS_MINUS { 
    // Post-decrement operation: var--
    // Returns the value before decrementing
    validateLvalueForIncrementOrDecrement($1); 
    
    if ($1->type == tableitem_e) {
        // Table element: table[key]--
        expr* table = newexpr(var_e);
        table->sym = $1->sym;
        
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();  
        
        expr* val = emit_iftableitem($1);  
        
        emit(assign, $$, val, nullptr);  // Save original value
        
        emit(sub, val, val, newexpr_constnum(1));
        emit(tablesetelem, val, table, $1->index);  // Update table element
    } else {
        // Regular variable: var--
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(assign, $$, $1, nullptr);  // Save original value
        emit(sub, $1, $1, newexpr_constnum(1));
    }
}

| primary {
    // Pass through primary expressions
    $$ = $1;
}
| function_call {
    // Pass through function call expressions
    $$ = $1;
};

primary: lvalue {
    // L-value expressions: variables, table elements, etc.
    if ($1->type == tableitem_e) {
        // Table element access: convert to actual value retrieval
        expr* result = emit_iftableitem($1);
        result->original_sym = $1->sym;  // Preserve table symbol
        result->index = $1->index;       // Preserve index expression
        $$ = result;
    } else {
        $$ = $1;
    }
}

| objectdef { 
    // Table/object creation expressions
    $$ = $1; 
}
| LEFT_PAREN funcdef RIGHT_PAREN { 
    // Anonymous function expression: (function() {...})
    $$ = $2;
    $$->type = programfunc_e;
}
| const {
    // Constant literal values: numbers, booleans, strings, nil
    if ($1 == TRUE) {
        $$ = newexpr_constbool(true);
    } else if ($1 == FALSE) {
        $$ = newexpr_constbool(false);
    } else if ($1 == NIL) {
        $$ = newexpr(nil_e);
    } else if ($1 == -1) {
        // String constants are marked with -1 in const rule
        $$ = newexpr_conststring(yytext);
    } else {
        $$ = newexpr_constnum($1);
    }
}
;


assignexpr: lvalue ASSIGN expr {    
    // Check if trying to assign to a function (not allowed)
    if ($1->sym && ($1->sym->type == USER_FUNCTION || $1->sym->type == LIBRARY_FUNCTION)) {
        print_error("Error: Using " + std::string($1->sym->type == USER_FUNCTION ? "ProgramFunc" : "LibFunc") + 
                    " '" + $1->sym->name + "' as an lvalue at line " + std::to_string(yylineno));
        $$ = newexpr(nil_e);
    }
    // Handle table element assignment: table[key] = value
    else if ($1->type == tableitem_e) {
        expr* table = newexpr(var_e);
        table->sym = $1->sym;
        // Set the table element
        emit_if_reachable(tablesetelem, $3, table, $1->index);
        
        // Create result expression that reads back the assigned value
        $$ = newexpr(assignexpr_e);
        $$->sym = newtemp();
        emit_if_reachable(tablegetelem, $$, table, $1->index);  
    }
    // Handle regular variable assignment: var = expr
    else {
        expr* rhs = $3;  // Right-hand side expression

        // Handle boolean expressions that need materialization
        if ($3->type == boolexpr_e && (!$3->truelist.empty() || !$3->falselist.empty())) {
            if (!($3->sym && ($3->sym->type == USER_FUNCTION || istempname($3->sym->name)))) {
                // Convert boolean jumps to concrete true/false value
                rhs = materialize_bool_expr($3, false, nullptr, false, false);
            }
        }

        // Handle direct assignment flag
        if ($3->type == boolexpr_e && $3->is_direct_assign && $3->direct_assign_sym) {
            rhs = lvalue_expr($3->direct_assign_sym);
        }

        // Handle pending false jumps
        if ($3->type == var_e && $3->sym && !$3->falselist.empty()) {
            backpatch($3->falselist, nextquadlabel());
        }

        // Generate the assignment: lvalue = rhs
        emit_if_reachable(assign, $1, rhs, nullptr);

        // Create result expression with the assigned value
        $$ = newexpr(assignexpr_e);
        $$->sym = newtemp();
        emit_if_reachable(assign, $$, $1, nullptr);
    }
}
| lvalue PLUS_ASSIGN expr {
    // Handle compound assignment: lvalue += expr
    if ($1->sym && $1->sym->type == USER_FUNCTION) {
        print_error("Error: Using ProgramFunc '" + $1->sym->name + "' as an lvalue at line " + std::to_string(yylineno));
        $$ = newexpr(nil_e);
    } else if ($1->sym && $1->sym->type == LIBRARY_FUNCTION) {
        print_error("Error: Using LibFunc '" + $1->sym->name + "' as an lvalue at line " + std::to_string(yylineno));
        $$ = newexpr(nil_e);
    } else {
        // Generate: temp = lvalue + expr
        expr* tmp = newexpr(arithexpr_e);
        tmp->sym = newtemp();
        emit_if_reachable(add, tmp, $1, $3);
        
        // Generate: lvalue = temp
        emit_if_reachable(assign, $1, tmp, nullptr);
        
        // Create result expression with the new value
        expr* result_tmp = newexpr(var_e);
        result_tmp->sym = newtemp();
        emit_if_reachable(assign, result_tmp, $1, nullptr);
        $$ = result_tmp;
    }
}
| function_call ASSIGN expr {
    print_error("Error: Function call is not lvalue at line " + std::to_string(yylineno));
    $$ = newexpr(nil_e);
}
;

lvalue: ID {
    // Simple variable name - look up or create if needed
    Symbol* sym = lookup(std::string($1), false, false);
    if (!sym) {
        // Variable doesn't exist, create it
        SymbolType type = (current_scope == 0) ? GLOBAL_VARIABLE : LOCAL_VARIABLE;
        insert($1, type, yylineno);
        sym = lookup(std::string($1), false, false);
    }
    $$ = lvalue_expr(sym);
}
| LOCAL ID {
    // Explicitly local variable: local var
    Symbol* sym;
    if (function_depth == 0 && current_scope == 0) {
        // At global scope, local still creates global variable
        insert($2, GLOBAL_VARIABLE, yylineno);
    } else {
        // Inside function or block, create local variable
        insert($2, LOCAL_VARIABLE, yylineno);
    }
    sym = lookup(std::string($2), false, false);
    $$ = lvalue_expr(sym);
}
| SCOPE_RESOLUTION ID {
    // Global scope resolution: ::var (forces global lookup)
    Symbol* sym = lookup($2, true, true);  
    $$ = lvalue_expr(sym);
}
| member {
    // Member access: obj.field or obj[key] - handled by member rule
    $$ = $1;
};



member: lvalue DOT ID {
    // Property access: obj.field
    $$ = member_item($1, $3);
}
| lvalue LEFT_BRACKET expr RIGHT_BRACKET {
    // Array/table indexing: obj[key]
    expr* lval = emit_iftableitem($1);  // Ensure lvalue is a proper table
    
    $$ = newexpr(tableitem_e);  // Create table item expression
    $$->sym = lval->sym;        // Table symbol
    $$->index = $3;             // Index expression
}
| call DOT ID {
    // Property access on function call result: func().field
    $$ = member_item($1, $3);
}
| call LEFT_BRACKET expr RIGHT_BRACKET {
    // Array indexing on function call result: func()[key]
    $$ = newexpr(tableitem_e);
    $$->sym = $1->sym;
    $$->index = $3;
};

call: call_prefix LEFT_PAREN elist RIGHT_PAREN {
    // Regular function call: func(args)
    current_block_reachable = true;
    
    $$ = emit_iftableitem($1);  // Get the function to call
    expr* func = $$;
    
    // Create result variable to store return value
    expr* result = newexpr(var_e);
    result->sym = newtemp();
    result->is_func_call = true;
    result->original_func = func;
    
    // Emit parameter instructions for each argument
    expr* param_expr = $3;
    while (param_expr) {
        emit(param, nullptr, param_expr, nullptr);
        param_expr = param_expr->next;
    }
    
    // Generate function call and get return value
    emit(call, func, nullptr, nullptr);
    emit(getretval, result, nullptr, nullptr);
    
    // If in boolean context, create boolean comparison
    if (in_boolean_context) {
        current_block_reachable = true;
        
        expr* bool_expr = create_bool_comparison(if_eq, result, newexpr_constbool(true));
        bool_expr->is_func_call = true;
        bool_expr->original_func = func;
        
        $$ = bool_expr;
    } else {
        $$ = result;
    }
}
| call_prefix DOUBLE_DOT ID LEFT_PAREN elist RIGHT_PAREN {
    // Method call with self parameter: obj::method(args)
    // Equivalent to method(obj, args)
    expr* self = emit_iftableitem($1);      // The object (self)
    expr* method = member_item(self, $3);   // Get the method from object
    method = emit_iftableitem(method);
    
    expr* result = newexpr(var_e);
    result->sym = newtemp();

    // First parameter is always 'self' (the object)
    emit(param, nullptr, self, nullptr);

    // Then emit the rest of the parameters
    expr* temp = $5;
    while (temp) {
        emit(param, nullptr, temp, nullptr);
        temp = temp->next;
    }

    // Generate method call and get return value
    emit(call, method, nullptr, nullptr);
    emit(getretval, result, nullptr, nullptr); 
    $$ = result;
};

call_prefix: lvalue { 
    // Variable that holds a function: func_var()
    $$ = $1; 
}
| LEFT_PAREN funcdef RIGHT_PAREN { 
    // Anonymous function call: (function() {...})()
    $$ = $2; 
}
| call { 
    // Chained calls: func()()
    $$ = $1; 
}
;

// Simple wrapper for function calls
function_call: call { 
    $$ = $1; 
}
;

elist: {
    processing_function_arg = true;   // Flag for special boolean handling
} expr {
    // Single parameter
    processing_function_arg = false;
    $$ = $2;
    $$->next = nullptr;  // End of parameter list
}
| elist COMMA {
    processing_function_arg = true;   // Flag for special boolean handling
} expr {
    // Multiple parameters: param1, param2, ...
    processing_function_arg = false;
    
    // Find the end of the current parameter list
    expr* tail = $1;
    while (tail->next) {
        tail = tail->next;
    }
    // Append new parameter to the end
    tail->next = $4;
    $4->next = nullptr;
    $$ = $1;  // Return the whole list
}
| { 
    // Empty parameter list: func()
    $$ = nullptr; 
}
;


objectdef: LEFT_BRACKET elist RIGHT_BRACKET {
    // Array-style table creation: [expr1, expr2, expr3, ...]
    // Creates a table with automatic numeric indices starting from 0
    // Example: [1, 2, "hello"] becomes {0:1, 1:2, 2:"hello"}
    $$ = newexpr(newtable_e);
    $$->sym = newtemp();                     // Create temporary variable for the table
    emit(tablecreate, $$, nullptr, nullptr);  // Generate table creation instruction
    
    // Iterate through expression list and assign each value to numeric index
    expr* temp = $2;  // Start with first expression in list
    int i = 0;      
    while (temp) {
        expr* index_expr = newexpr_constnum(i);           // Create numeric index expression
        emit(tablesetelem, temp, $$, index_expr);        // Set table[i] = expression_value
        temp = temp->next;  // Move to next expression in list
        i++;               // Increment index for next element
    }
}
| LEFT_BRACKET indexed RIGHT_BRACKET {
    // Object-style table creation: [{key1:value1}, {key2:value2}, ...]
    // Creates a table with explicit key-value pairs
    // Example: [{x:10}, {y:20}] becomes {x:10, y:20}
    $$ = newexpr(newtable_e);
    $$->sym = newtemp();                    
    emit(tablecreate, $$, nullptr, nullptr);  
    
    // Iterate through indexed elements and assign each key-value pair
    expr* temp = $2;  
    while (temp) {
        // Each temp already has its index (key) and value set by indexedelem rule
        emit(tablesetelem, temp, $$, temp->index);  // Set table[key] = value
        temp = temp->next; 
    }
}
;

indexed: indexedelem {
    // Single indexed element: {key : value}
    // Just pass through the single element
    $$ = $1;
}
| indexed COMMA indexedelem {
    // Multiple indexed elements: {key1:value1}, {key2:value2}
    // Chain the elements together in a linked list
    expr* temp = $1;  
    
    // Find the end of the current list
    while (temp->next) {
        temp = temp->next;
    }
    
    // Append the new element to the end of the list
    temp->next = $3;
    $3->next = nullptr;  
    $$ = $1;            
}
;

indexedelem: LEFT_BRACE expr COLON expr RIGHT_BRACE {
    // Table element with explicit key-value pair: {key : value}
    // Used in table initialization like: table = [{x:10}, {y:20}]
    $$ = $4;           
    $$->index = $2;    
    $$->next = nullptr; 
}
;

block: LEFT_BRACE {
    // Start of code block: entering new scope
    end_expr_sequence();
    $<boolVal>$ = current_block_reachable;  // Save current reachability state
    
    // Enter new scope only at global level or inside loops
    // (function blocks handle their own scoping)
    if (function_depth == 0 || loop_depth > 0) {
        enterScope();
    } 
} stmt_list RIGHT_BRACE {
    // End of code block: exiting scope and restoring state
    if (function_depth == 0 || loop_depth > 0) {
        exitScope();  // Exit the scope we entered
    }
    $$ = $3;  // Pass up the statement list
    current_block_reachable = $<boolVal>1;  // Restore reachability state
}
| LEFT_BRACE RIGHT_BRACE {
    // Empty block: { }
    end_expr_sequence();
    $$ = new stmt_t();  // Create empty statement
    
    // Even empty blocks need proper scope handling
    if (function_depth == 0 || loop_depth > 0) {
        enterScope();
        exitScope();
    }
};

stmt_list: stmt {
    // Single statement in a list
    $$ = $1;  // Just pass it through
}
| stmt_list stmt {
    // Multiple statements: accumulate jump lists for control flow
    $$ = $1;  // Keep the existing list
    
    // Merge all jump lists from the new statement into the accumulated list
    if ($2) {
        // Accumulate break jumps (for loop exit)
        if (!$2->breaklist.empty()) 
            $$->breaklist = merge($$->breaklist, $2->breaklist);
        
        // Accumulate continue jumps (for loop iteration)
        if (!$2->contlist.empty()) 
            $$->contlist = merge($$->contlist, $2->contlist);
        
        // Accumulate next jumps (for sequential flow)
        if (!$2->nextlist.empty()) 
            $$->nextlist = merge($$->nextlist, $2->nextlist);
        
        // Update reachability based on new statement
        if ($$->reachable) 
            $$->reachable = $2->reachable;
    }
}

funcdef: FUNCTION {
    // Start of function definition
    function_name_stack.push(current_function_name);  // Save outer function name
    
    // Generate jump over function body (functions are not executed inline)
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    $<quadLabel>1 = jumpQuad;  // Save jump for later patching
    
    function_depth++;  // Track nested function depth
    enterScope();      // Functions always create new scope
} opt_id {
    // Process function name (or create anonymous name)
    std::string funcName;
    if ($3) {
        funcName = $3;  // Named function
    } else {
        // Anonymous function: generate unique name
        funcName = "anon_func" + std::to_string(anonymous_function_counter++);
    }
    
    current_function_name = funcName;
    
    // Check if function already exists (allow redefinition)
    Symbol* existing = lookup(funcName, false, false);
    if (!existing || existing->type == USER_FUNCTION) {
        insert(funcName, USER_FUNCTION, yylineno);
    }
    
    // Emit function start marker
    Symbol* func_sym = lookup(funcName, false, false);
    emit(funcstart, lvalue_expr(func_sym), nullptr, nullptr);
} LEFT_PAREN idlist RIGHT_PAREN block {
    // Complete function definition with parameter list and body
    Symbol* func_sym = lookup(current_function_name, false, false);
    
    // Emit function end marker
    unsigned int funcEndLabel = nextquadlabel();
    emit(funcend, lvalue_expr(func_sym), nullptr, nullptr);
    
    // Patch any return jumps to function exit
    if ($8 && !$8->nextlist.empty()) {
        backpatch($8->nextlist, funcEndLabel);
    }
    
    // Patch the initial jump to skip over function body
    if ($<quadLabel>1 > 0) {
        unsigned int nextQuad = nextquadlabel();
        patchlabel($<quadLabel>1, nextQuad);
    }
    
    // Clean up function context
    exitScope();       // Exit function scope
    function_depth--;  // Restore nesting level
    
    // Restore previous function name from stack
    if (!function_name_stack.empty()) {
        current_function_name = function_name_stack.top();
        function_name_stack.pop();
    }
    
    // Create function expression for use in expressions
    $$ = newexpr(programfunc_e);
    $$->sym = func_sym;
};

opt_id: ID { 
    // Named function: function name() {...}
    $$ = $1; 
}
| { 
    // Anonymous function: function() {...}
    $$ = nullptr; 
}
;

const: NUMBER { 
    // Integer constant
    $$ = $1; 
}
| REAL_NUMBER { 
    // Real number constant
    $$ = (int)$1; 
}  
| STRING { 
    // String constant
    $$ = -1;  
}
| NIL { 
    // Nil constant
    $$ = NIL; 
}
| TRUE { 
    // Boolean true constant: true
    $$ = TRUE; 
}
| FALSE { 
    // Boolean false constant: false
    $$ = FALSE; 
}
;

idlist: ID {
    // Single parameter: function(x)
    insert($1, FORMAL_ARGUMENT, yylineno);
}
| idlist COMMA ID {
    // Multiple parameters: function(x, y, z)
    // Add each parameter as formal argument to symbol table
    insert($3, FORMAL_ARGUMENT, yylineno);
}
| {
    // Empty parameter list: function()
    // No action needed
}
;

ifstmt: if_prefix M stmt %prec LOWER_THAN_ELSE {
    // Simple if statement: if (condition) { body }
    $$ = new stmt_t();
    expr* condition = (expr*)$<exprVal>1;  // Get condition from if_prefix
    
    unsigned int bodyStart = $2;  // Where the if body starts (from M marker)
    
    // Patch condition: if true, jump to body
    backpatch_jumps(condition->truelist, bodyStart);
    
    // Patch condition: if false, jump past the if statement
    if (condition->type == boolexpr_e && (!condition->truelist.empty() || !condition->falselist.empty())) {
        unsigned int nextQuad = nextquadlabel();  // Position after if statement
        backpatch(condition->falselist, nextQuad);
    }
    
    // Propagate break/continue lists from the body statement
    if ($3) {
        $$->breaklist = $3->breaklist;  // break statements in body
        $$->contlist = $3->contlist;    // continue statements in body
        $$->nextlist = $3->nextlist;    // other jumps from body
    }
}
| if_prefix M stmt ELSE {
    // First part of if-else: handle the "if" part
    expr* condition = (expr*)$<exprVal>1;  // Get condition from if_prefix
    
    unsigned int ifBodyStart = $2;  // Where the if body starts
    // Patch condition: if true, jump to if body
    backpatch_jumps(condition->truelist, ifBodyStart);
    
    // Save false list for later - we'll need it for the else part
    if_falselist_stack.push(condition->falselist);

    // Generate jump at end of if body to skip over else part
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    $<quadLabel>$ = jumpQuad;  // Save this jump for later patching
    
    current_block_reachable = true;  // Else part is reachable
} M stmt {
    // Second part of if-else: handle the "else" part and finalize
    $$ = new stmt_t();
    
    unsigned int elseBodyStart = $6;  // Where the else body starts (from M marker)
    
    stmt_t* if_stmt = $3;    // The if body statement
    stmt_t* else_stmt = $7;  // The else body statement
    
    // Get the false list we saved earlier
    std::list<unsigned int> current_falselist;
    if (!if_falselist_stack.empty()) {
        current_falselist = if_falselist_stack.top();
        if_falselist_stack.pop();
    }

    // Patch condition: if false, jump to else body
    backpatch(current_falselist, elseBodyStart);

    // Patch the jump from end of if body to skip else body
    unsigned int jumpQuad = $<quadLabel>5;
    if (jumpQuad > 0 && jumpQuad < nextquadlabel()) {
        patchlabel(jumpQuad, nextquadlabel());  // Jump to after else
    }
    
    // Create list with the if-to-after-else jump for merging
    std::list<unsigned> ifJumpList;
    ifJumpList.push_back($<quadLabel>5);
    
    // Merge break/continue lists from if body
    if (if_stmt) {
        $$->breaklist = if_stmt->breaklist;
        $$->contlist = if_stmt->contlist;
        if (!if_stmt->nextlist.empty()) {
            $$->nextlist = if_stmt->nextlist;
        }
    }
    
    // Add the jump from if body to the nextlist
    $$->nextlist = merge($$->nextlist, ifJumpList);
    
    // Merge break/continue lists from else body
    if (else_stmt) {
        $$->breaklist = merge($$->breaklist, else_stmt->breaklist);
        $$->contlist = merge($$->contlist, else_stmt->contlist);
        if (!else_stmt->nextlist.empty()) {
            $$->nextlist = merge($$->nextlist, else_stmt->nextlist);
        }
    }
};


if_prefix: IF LEFT_PAREN expr RIGHT_PAREN {
    // Convert condition to proper boolean format for jumping
    $<exprVal>$ = prepare_condition_expr($3);
} M {
    // Create new boolean expression with proper jump lists
    expr* new_condition = newexpr(boolexpr_e);
    new_condition->truelist = $<exprVal>5->truelist;  // Where to jump if true
    new_condition->falselist = $<exprVal>5->falselist; // Where to jump if false
    $<exprVal>$ = new_condition;
}


whilestmt: WHILE 
{ 
    loop_depth++;  // Track nested loop level
    unsigned int loop_start = nextquadlabel(); // Mark where loop begins
    $<quadLabel>$ = loop_start;
    in_boolean_context = true;   // We're evaluating a condition
    current_block_reachable = true;  // Code can be reached
} 
LEFT_PAREN expr RIGHT_PAREN {
    in_boolean_context = false;  // Done with condition
    // Prepare condition for boolean evaluation
    $<exprVal>$ = prepare_condition_expr($4);
} M stmt { 
    expr* condition = (expr*)$<exprVal>6;
    unsigned int body_start = $7;      // Where loop body starts
    unsigned int loop_start = $<quadLabel>2;  // Where loop condition is
    $$ = new stmt_t();

    // After body execution, jump back to condition check
    emit(jump, nullptr, nullptr, loop_start);

    unsigned int loop_exit = nextquadlabel();  // Where to exit loop

    // Patch condition jumps to correct targets
    backpatch(condition->truelist, body_start);   // If true, enter body
    backpatch(condition->falselist, loop_exit);   // If false, exit loop
    
    // Handle break and continue statements in loop body
    if ($8) {
        if (!$8->breaklist.empty()) {
            backpatch($8->breaklist, loop_exit);    // break exits the loop
        }
        
        if (!$8->contlist.empty()) {
            backpatch($8->contlist, loop_start);    // continue goes to condition
        }
    }
    loop_depth--;  // Exit nested loop level
}


forstmt: FOR {
    loop_depth++; // Track nested loop level
} LEFT_PAREN for_init SEMICOLON M expr SEMICOLON {
    // Process the condition part of for loop
    expr* condition;
    if ($7 && $7->type == boolexpr_e) {
        // Convert boolean expression to concrete value
        condition = materialize_bool_expr($7, false, nullptr, false, false);
    } else if ($7) {
        if ($7->type == constnum_e) {
            condition = $7; // Use number directly
        } else {
            // Convert other expressions to boolean
            condition = convert_to_bool_expr($7);
        }
    } else {
        // No condition means infinite loop (true)
        condition = newexpr_constbool(true);
    }
    
    // Generate condition check jumps
    unsigned int true_jump = nextquadlabel();
    emit(if_eq, nullptr, condition, newexpr_constbool(true));
    
    unsigned int false_jump = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    // Create data structure to track for loop components
    unsigned int update_pos = nextquadlabel();
    expr* for_data = newexpr(var_e);
    for_data->truelist.push_back(true_jump);    // Jump to body if condition true
    for_data->falselist.push_back(false_jump);  // Jump to exit if condition false
    for_data->numConst = $6;                    // Store condition position
    for_data->next = condition;                 // Store condition expression
    for_data->index = newexpr_constnum(update_pos); // Store update position
    
    $<exprVal>$ = for_data; // Pass data to next part
}
for_update RIGHT_PAREN {
    // Handle the update part (i++, etc.)
    expr* for_data = $<exprVal>9;
    unsigned int condition_pos = (unsigned int)for_data->numConst;
    emit(jump, nullptr, nullptr, condition_pos); // Jump back to condition check
} M stmt {
    // Handle the loop body and finalize for loop
    expr* for_data = $<exprVal>9;
    
    unsigned int body_pos = $13;                                    // Where body starts
    unsigned int update_pos = (unsigned int)for_data->index->numConst; // Where update code is
    unsigned int true_jump = for_data->truelist.front();           // Condition true jump
    unsigned int false_jump = for_data->falselist.front();         // Condition false jump
    
    // After body, jump to update section
    emit(jump, nullptr, nullptr, update_pos);
    unsigned int exit_pos = nextquadlabel();
    
    // Patch condition jumps to correct targets
    patchlabel(true_jump, body_pos);    // True condition goes to body
    
    if (false_jump > 0 && false_jump < currQuad) {
        if (quads[false_jump-1].label == 0) {
            patchlabel(false_jump, exit_pos); // False condition exits loop
        }
    }
    
    // Handle break and continue statements in loop body
    if ($14) {
        if (!$14->breaklist.empty()) {
            backpatch($14->breaklist, exit_pos);    // break goes to loop exit
        }
        
        if (!$14->contlist.empty()) {
            backpatch($14->contlist, update_pos);   // continue goes to update
        }
    }
    
    current_block_reachable = true;
    loop_depth--; // Exit nested loop level
    
    $$ = new stmt_t();
};


for_init: expr { 
    $<exprVal>$ = $1; // Single initialization expression
}
| for_init COMMA expr {
    $<exprVal>$ = $3; // Multiple expressions, keep last one
}
| { 
    $<exprVal>$ = nullptr; // Empty initialization
};


for_update: expr {  
    $<exprVal>$ = $1;  // Has update expression (like i++, i+=2)
} | { 
    $<exprVal>$ = nullptr;  // No update expression (empty)
};

returnstmt: RETURN expr SEMICOLON {
    // Check if we're actually inside a function
    if (function_depth == 0) {
        print_error("Error: Use of 'return' while not in a function at line " + std::to_string(yylineno));
    }
    
    // Generate return instruction with the expression value
    emit(return_op, $2, nullptr, nullptr);
    
    // Generate jump to function exit (will be patched later)
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    // Create statement that tracks this return jump for patching
    $$ = new stmt_t(false);  // false = code after return is unreachable
    $$->nextlist = newlist(jumpQuad);  // Track jump for later patching
    
    current_block_reachable = false;  // Nothing after return can execute
}
| RETURN SEMICOLON {
    // Return without value (just "return;")
    if (function_depth == 0) {
        print_error("Error: Use of 'return' while not in a function at line " + std::to_string(yylineno));
    }
    
    // Generate return instruction with no value
    emit(return_op, nullptr, nullptr, nullptr);
    
    // Generate jump to function exit (will be patched later)
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    // Create statement that tracks this return jump for patching
    $$ = new stmt_t(false);  // false = code after return is unreachable
    $$->nextlist = newlist(jumpQuad);  // Track jump for later patching
    
    current_block_reachable = false;  // Nothing after return can execute
};

%%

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
    quads.clear();
    currQuad = 1;
    yyin = fopen(argv[1], "r");
    int parse_result = yyparse();

   if (parse_result == 0 && !has_semantic_errors) {
    print_quads();
    std::ofstream outfile("Quads.txt");
    if (outfile.is_open()) {
        print_quads(outfile);
        outfile.close();
    }
} else {
        if (parse_result != 0) {
            std::cerr << "Parsing failed." << std::endl;
        } else {
            std::cerr << "Parsing completed with semantic errors." << std::endl;
        }
    }
    fclose(yyin);
    return parse_result;
}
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
#include "target_code.h"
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
std::list<unsigned> pending_function_jumps;
std::stack<std::list<unsigned>> nested_function_jumps_stack;


int function_depth = 0;
int loop_depth = 0;
int current_scope = 0;
std::string current_function_name;
bool has_semantic_errors = false;
bool processing_function_arg = false;
 int anonymous_function_counter = 0;
 extern int tempcounter;
bool in_array_literal = false;
bool in_if_condition = false;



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
%type <floatVal> const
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
%left COMMA
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

%%


program: 
    { in_expr_sequence = false; }
| program {
    current_block_reachable = true;
} stmt
    { }
;


stmt: expr SEMICOLON {
if (function_depth == 0 && !pending_function_jumps.empty()) {

    unsigned int patch_target = 0;
    
    for (int i = quads.size() - 1; i >= 0; i--) {
        if (quads[i].op == funcend && quads[i].result && quads[i].result->sym) {
            std::string func_name = quads[i].result->sym->name;
            if (func_name.find("anon_func") != 0) {
                patch_target = i + 2;
                break;
            }
        }
    }
    
    if (patch_target == 0) {
        patch_target = nextquadlabel();
    }

    
    for (unsigned jump : pending_function_jumps) {
        patchlabel(jump, patch_target);
    }
    pending_function_jumps.clear();
}
    if (!$1->pending_true_jumps.empty() || !$1->pending_false_jumps.empty() ||
      ($1->type == boolexpr_e && (!$1->truelist.empty() || !$1->falselist.empty()))) {
          
          expr* temp = newexpr(var_e);
             if ($1->type == boolexpr_e && $1->sym && istempname($1->sym->name)) {
              temp->sym = $1->sym;
          } else {
              temp->sym = newtemp();
          }
          
          unsigned int trueLabel = nextquadlabel();
          emit(assign, temp, newexpr_constbool(true), nullptr);
          
          unsigned int jumpLabel = nextquadlabel();
          emit(jump, nullptr, nullptr, (unsigned int)0);
          
          unsigned int falseLabel = nextquadlabel();
          emit(assign, temp, newexpr_constbool(false), nullptr);
          
          if ($1->type == boolexpr_e) {
              backpatch($1->truelist, trueLabel);
              backpatch($1->falselist, falseLabel);
          }
          
          if (!$1->pending_true_jumps.empty() || !$1->pending_false_jumps.empty()) {
              for (auto quad_num : $1->pending_true_jumps) {
                  if (quad_num > 0 && quad_num <= quads.size()) {
                      if (quad_num == trueLabel) {
                          continue;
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
          
          unsigned int nextQuad = nextquadlabel();
          patchlabel(jumpLabel, nextQuad);
      }
      
    begin_expr_sequence();
    $$ = new stmt_t();
    resettemp();
}

| { 
    $<quadLabel>$ = nextquadlabel(); 
} BREAK SEMICOLON {

    end_expr_sequence();
    if (loop_depth == 0) {
        print_error("Error: Use of 'break' while not in a loop at line " + std::to_string(yylineno));
    }
    $$ = new stmt_t(false);
    $$->breaklist = newlist(nextquadlabel());
    emit(jump, nullptr, nullptr, (unsigned int)0);
}
| { 
    $<quadLabel>$ = nextquadlabel(); 
} CONTINUE SEMICOLON {

    
    end_expr_sequence();
    if (loop_depth == 0) {
        print_error("Error: Use of 'continue' while not in a loop at line " + std::to_string(yylineno));
    } else {
        $$ = new stmt_t(false);
        $$->contlist = newlist(nextquadlabel());
        emit(jump, nullptr, nullptr, (unsigned int)0);
        current_block_reachable = false;
    }
}
|  ifstmt { 
    end_expr_sequence();
    $$ = $1;    
}
| whilestmt { 
    end_expr_sequence();
    $$ = $1; 
}

| forstmt { 
    end_expr_sequence();
    $$ = $1; 
}

| returnstmt { 
    end_expr_sequence();
    $$ = $1; 
}

| block { 
    end_expr_sequence();
    $$ = $1; 
}

| funcdef { 
    end_expr_sequence();
    $$ = new stmt_t(); 
    resettemp();
}

| SEMICOLON { 
    end_expr_sequence();
    $$ = new stmt_t(); 
}

M: { 
    $$ = nextquadlabel();
}



expr: assignexpr { 

}

| expr PLUS expr {
    if ($1->type == constnum_e && $3->type == constnum_e && !in_array_literal) {
        $$ = newexpr_constnum($1->numConst + $3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, add);
    }
}
| expr MINUS expr {
    if ($1->type == constnum_e && $3->type == constnum_e && !in_array_literal) {
        $$ = newexpr_constnum($1->numConst - $3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, sub);
    }
}
| expr STAR expr {
    if ($1->type == constnum_e && $3->type == constnum_e) {
        $$ = newexpr_constnum($1->numConst * $3->numConst);
    } else {
               $$ = emit_binary_op($1, $3, mul);

    }
}
| expr DIV expr {
    if ($1->type == constnum_e && $3->type == constnum_e && $3->numConst != 0) {
        $$ = newexpr_constnum($1->numConst / $3->numConst);
    } else {
        $$ = emit_binary_op($1, $3, division); 
    }
}
| expr MOD expr {
    if ($1->type == constnum_e && $3->type == constnum_e && $3->numConst != 0) {
        $$ = newexpr_constnum((int)$1->numConst % (int)$3->numConst);
    } else {
                $$ = emit_binary_op($1, $3, mod);

    }
}
| expr GREATER expr {
    $$ = create_bool_comparison(if_greater, $1, $3);
}
| expr GREATER_EQUAL expr {
    $$ = create_bool_comparison(if_greatereq, $1, $3);
}
| expr LESS expr {
    $$ = create_bool_comparison(if_less, $1, $3);
}
| expr LESS_EQUAL expr {
    $$ = create_bool_comparison(if_lesseq, $1, $3);
}
| expr EQUAL expr {
    expr* left;
    if ($1->type == boolexpr_e) {
        if ($1->is_not_expr && $1->sym) {
            left = newexpr(var_e);
            left->sym = $1->sym;
        } else if ($1->is_not_expr) {
    left = materialize_bool_expr($1, false, nullptr, false, false);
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


|expr AND {
    in_boolean_context = true;
        $<exprVal>$ = prepare_bool_operand($1);

}M expr {
    in_boolean_context = false;
    expr* left_bool = $<exprVal>3;
    unsigned int m_pos = $4;
    expr* right_operand = $5;

    if (right_operand->type == programfunc_e || 
        (right_operand->type == boolexpr_e && right_operand->is_func_call)) {
        if (right_operand->type == boolexpr_e && right_operand->is_func_call) {
            std::vector<unsigned> param_quads;
            unsigned call_quad = 0;
            unsigned getretval_quad = 0;
            unsigned check_quad_start = (quads.size() > 10) ? quads.size() - 10 : 0;
            
            for (int i = quads.size()-1; i >= (int)check_quad_start; i--) {
                if (quads[i].op == call) {
                    call_quad = i+1;
                }
                if (quads[i].op == getretval) {
                    getretval_quad = i+1;
                }
                if (call_quad > 0 && getretval_quad > 0) break;
            }
            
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
            $$ = handle_bool_function(right_operand, left_bool, m_pos, true);
        }
    } 
    else {
        $$ = handle_bool_operands(left_bool, right_operand, m_pos, true);
    }
}
| expr OR {
    in_boolean_context = true;

        $<exprVal>$ = prepare_bool_operand($1);
    
} M expr {
    in_boolean_context = false;
    expr* left_bool = $<exprVal>3;
    unsigned int m_pos = $4;
    expr* right_operand = $5;

    if (right_operand->type == programfunc_e) {
        $$ = handle_bool_function(right_operand, left_bool, m_pos, false);
    } else {
        $$ = handle_bool_operands(left_bool, right_operand, m_pos, false); 
    }
}
| term {
    $$ = $1;
};



term: LEFT_PAREN expr RIGHT_PAREN { 
    $$ = $2; 
}
|MINUS expr %prec UMINUS {
    $$ = newexpr(arithexpr_e);
    if (istempexpr($2)) {
        $$->sym = $2->sym;  
    } else {
        $$->sym = newtemp();
    }
    emit(uminus, $$, $2, nullptr);
}
|NOT expr {
    if ($2->type == constbool_e) {
        if (in_boolean_context || processing_function_arg || in_if_condition) {
            expr* result = newexpr(boolexpr_e);
            unsigned int ifQuad = nextquadlabel();
            emit(if_eq, nullptr, $2, newexpr_constbool(true));
            result->falselist = newlist(ifQuad); 
            unsigned int jumpQuad = nextquadlabel();
            emit(jump, nullptr, nullptr, (unsigned int)0);
            result->truelist = newlist(jumpQuad);  
            result->is_not_expr = true;
            $$ = result;
        } else {
            $$ = newexpr_constbool(!$2->boolConst);
        }
    } 
    else if ($2->type == boolexpr_e) {
        expr* result = newexpr(boolexpr_e);
        result->truelist = $2->falselist;
        result->falselist = $2->truelist;
        result->is_not_expr = true;
        if ($2->sym) {
            result->original_sym = $2->sym;
        }
        $$ = result;
    }
    else {
        if (in_boolean_context || processing_function_arg) {
            expr* condition = convert_to_bool_expr($2);
            expr* temp = materialize_bool_expr(condition, true, nullptr, false, false);

            expr* result;

            if (in_boolean_context) {
                bool skip_condition_quads = ($2->type == var_e && $2->sym && loop_depth == 0);

                if (!skip_condition_quads) {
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
                result = newexpr(var_e);
                result->sym = temp->sym;
                result->is_not_expr = true;
                result->original_sym = $2->sym;
            }

            $$ = result;
        } else {
            if ($2->type == var_e) {
                expr* result = newexpr(boolexpr_e);
                
                unsigned int ifQuad = nextquadlabel();
                emit(if_eq, nullptr, $2, newexpr_constbool(true));
                result->falselist = newlist(ifQuad);
                
                unsigned int jumpQuad = nextquadlabel();
                emit(jump, nullptr, nullptr, (unsigned int)0);
                result->truelist = newlist(jumpQuad);
                
                result->is_not_expr = true;
                result->original_sym = $2->sym;
                $$ = result;
            } else {
                expr* condition = convert_to_bool_expr($2);
                
                expr* result = newexpr(boolexpr_e);
                result->truelist = condition->falselist;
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
    validateLvalueForIncrementOrDecrement($2);
    
    if ($2->type == tableitem_e) {
        expr* val = emit_iftableitem($2);  
        emit(add, val, val, newexpr_constnum(1));
        expr* table = newexpr(var_e);
        table->sym = $2->sym;
        emit(tablesetelem, val, table, $2->index);
        $$ = val; 
    } else {
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(add, $2, $2, newexpr_constnum(1));
        emit(assign, $$, $2, nullptr);
    }
}
| lvalue PLUS_PLUS { 
    validateLvalueForIncrementOrDecrement($1); 
    
    if ($1->type == tableitem_e) {
        
        expr* table = newexpr(var_e);
        table->sym = $1->sym;
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();

        expr* val = emit_iftableitem($1);
        
        emit(assign, $$, val, nullptr);
        
        emit(add, val, val, newexpr_constnum(1));
        emit(tablesetelem, val, table, $1->index);
    } else {
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(assign, $$, $1, nullptr);
        emit(add, $1, $1, newexpr_constnum(1));
    }
}

| MINUS_MINUS lvalue { 
    validateLvalueForIncrementOrDecrement($2); 
    
    if ($2->type == tableitem_e) {
        expr* val = emit_iftableitem($2);
        emit(sub, val, val, newexpr_constnum(1));
        expr* table = newexpr(var_e);
        table->sym = $2->sym;
        emit(tablesetelem, val, table, $2->index);
        $$ = val;
    } else {
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(sub, $2, $2, newexpr_constnum(1));
        emit(assign, $$, $2, nullptr);
    }
}
| lvalue MINUS_MINUS { 
    validateLvalueForIncrementOrDecrement($1); 
    
    if ($1->type == tableitem_e) {
        
        expr* table = newexpr(var_e);
        table->sym = $1->sym;
        
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();  
        
        expr* val = emit_iftableitem($1);  
        
        emit(assign, $$, val, nullptr);
        
        emit(sub, val, val, newexpr_constnum(1));
        emit(tablesetelem, val, table, $1->index);
    } else {
        $$ = newexpr(arithexpr_e);
        $$->sym = newtemp();
        emit(assign, $$, $1, nullptr);
        emit(sub, $1, $1, newexpr_constnum(1));
    }
}

| primary {
    $$ = $1;
}
| function_call {
    $$ = $1;
};

primary: lvalue {
    if ($1->type == tableitem_e) {
        expr* result = emit_iftableitem($1);
        result->original_sym = $1->sym;
        result->index = $1->index;
        $$ = result;
    } else {
        $$ = $1;
    }
}

| objectdef { $$ = $1; }
| LEFT_PAREN funcdef RIGHT_PAREN { 
    $$ = $2;
    $$->type = programfunc_e;
}
| const {
    if ($1 == TRUE) {
        $$ = newexpr_constbool(true);
    } else if ($1 == FALSE) {
        $$ = newexpr_constbool(false);
    } else if ($1 == NIL) {
        $$ = newexpr(nil_e);
    } else if ($1 == -1) {
        $$ = newexpr_conststring(yytext);
    } else {
        $$ = newexpr_constnum($1);
    }
}
;


assignexpr: lvalue ASSIGN expr {  
    if ($1->sym && ($1->sym->type == USER_FUNCTION || $1->sym->type == LIBRARY_FUNCTION)) {
        print_error("Error: Using " + std::string($1->sym->type == USER_FUNCTION ? "ProgramFunc" : "LibFunc") + 
                    " '" + $1->sym->name + "' as an lvalue at line " + std::to_string(yylineno));
        $$ = newexpr(nil_e);
    }
    else if ($1->type == tableitem_e) {
        expr* table = newexpr(var_e);
        table->sym = $1->sym;
        
        expr* rhs = $3;
        if ($3->type == boolexpr_e && (!$3->truelist.empty() || !$3->falselist.empty())) {
            if (!($3->sym && ($3->sym->type == USER_FUNCTION || istempname($3->sym->name)))) {
                rhs = materialize_bool_expr($3, false, nullptr, false, false);
            }
        }
        
        emit(tablesetelem, rhs, table, $1->index);


patch_anonymous_function_jump($3, PATCH_TABLE_ASSIGNMENT);


        $$ = newexpr(assignexpr_e);
        
        Symbol* result_temp = newtemp();
        if (result_temp == table->sym) {
            result_temp = newtemp();
        }
        $$->sym = result_temp;
        
        if ($3->type != nil_e) {
            emit(tablegetelem, $$, table, $1->index);
        }
    }
   else {
    expr* rhs = $3;

    if ($3->type == boolexpr_e && (!$3->truelist.empty() || !$3->falselist.empty())) {
        if (!($3->sym && ($3->sym->type == USER_FUNCTION || istempname($3->sym->name)))) {
            rhs = materialize_bool_expr($3, false, nullptr, false, false);
        }
    }

    if ($3->type == boolexpr_e && $3->is_direct_assign && $3->direct_assign_sym) {
        rhs = lvalue_expr($3->direct_assign_sym);
    }

    if ($3->type == var_e && $3->sym && !$3->falselist.empty()) {
        backpatch($3->falselist, nextquadlabel());
    }

    emit(assign, $1, rhs, nullptr);

patch_anonymous_function_jump($3, PATCH_REGULAR_ASSIGNMENT);


    $$ = newexpr(assignexpr_e);
    $$->sym = newtemp();
    emit(assign, $$, $1, nullptr);
}
}
| lvalue PLUS_ASSIGN expr {
    if ($1->sym && $1->sym->type == USER_FUNCTION) {
        print_error("Error: Using ProgramFunc '" + $1->sym->name + "' as an lvalue at line " + std::to_string(yylineno));
        $$ = newexpr(nil_e);
    } else if ($1->sym && $1->sym->type == LIBRARY_FUNCTION) {
        print_error("Error: Using LibFunc '" + $1->sym->name + "' as an lvalue at line " + std::to_string(yylineno));
        $$ = newexpr(nil_e);
    } else {
        expr* tmp = newexpr(arithexpr_e);
        tmp->sym = newtemp();
        emit(add, tmp, $1, $3);
        emit(assign, $1, tmp, nullptr);
        
        expr* result_tmp = newexpr(var_e);
        result_tmp->sym = newtemp();
        emit(assign, result_tmp, $1, nullptr);
        $$ = result_tmp;
    }
}
| function_call ASSIGN expr {
    print_error("Error: Function call is not lvalue at line " + std::to_string(yylineno));
    $$ = newexpr(nil_e);
}
;


lvalue: ID {
    Symbol* sym = lookup(std::string($1), false, false);
    
    if (!sym) {
        SymbolType type = (current_scope == 0) ? GLOBAL_VARIABLE : LOCAL_VARIABLE;
        insert($1, type, yylineno);
        sym = lookup(std::string($1), false, false);
        
        if (sym && sym->offset == 0) {
            update_symbol_scope_info(sym);


        }
    } 
    
    $$ = lvalue_expr(sym);
}
| LOCAL ID {
    Symbol* sym;
    if (function_depth == 0 && current_scope == 0) {
        insert($2, GLOBAL_VARIABLE, yylineno);
    } else {
        insert($2, LOCAL_VARIABLE, yylineno);
    }
    sym = lookup(std::string($2), false, false);
    update_symbol_scope_info(sym);
    $$ = lvalue_expr(sym);
}
| SCOPE_RESOLUTION ID {
    Symbol* sym = lookup($2, true, true);
    $$ = lvalue_expr(sym);
}
| member
;




member:lvalue DOT ID {
    $$ = member_item($1, $3);
}
| lvalue LEFT_BRACKET expr RIGHT_BRACKET {
    expr* lval = emit_iftableitem($1);
    
    $$ = newexpr(tableitem_e);
    $$->sym = lval->sym;
    $$->index = $3;
}
| call DOT ID {
    $$ = member_item($1, $3);
}
| call LEFT_BRACKET expr RIGHT_BRACKET {
    $$ = newexpr(tableitem_e);
    $$->sym = $1->sym;
    $$->index = $3;
};


call: call_prefix LEFT_PAREN elist RIGHT_PAREN {
    current_block_reachable = true;
    
    $$ = emit_iftableitem($1);
    expr* func = $$;

    
    expr* result = newexpr(var_e);
    result->sym = newtemp(); 
    result->is_func_call = true;
    result->original_func = func;
    
    expr *current = $3, *prev = NULL, *next = NULL;
    while (current) {
        next = current->next;
        current->next = prev;
        prev = current;
        current = next;
    }
    
    expr* param_expr = prev;
    while (param_expr) {
        emit(param, nullptr, param_expr, nullptr);
        param_expr = param_expr->next;
    }
    
    emit(call, nullptr, func, nullptr);
    emit(getretval, result, nullptr, nullptr);
    
    $$ = result;
}
| call_prefix DOUBLE_DOT ID LEFT_PAREN elist RIGHT_PAREN {
    expr* self = emit_iftableitem($1);
    expr* method = member_item(self, $3);
    method = emit_iftableitem(method);
    
    expr* result = newexpr(var_e);
    result->sym = newtemp();

    expr *current = $5, *prev = NULL, *next = NULL;
    while (current) {
        next = current->next;
        current->next = prev;
        prev = current;
        current = next;
    }

    expr* param_expr = prev;
    while (param_expr) {
        emit(param, nullptr, param_expr, nullptr);
        param_expr = param_expr->next;
    }

    emit(param, nullptr, self, nullptr);

    emit(call, nullptr, method, nullptr);
    emit(getretval, result, nullptr, nullptr); 
    $$ = result;
};



call_prefix: lvalue { $$ = $1; }
| LEFT_PAREN funcdef RIGHT_PAREN { $$ = $2; }
| call { $$ = $1; }
;

function_call: call { $$ = $1; }
;

elist: {
    processing_function_arg = true;  
} expr {
    processing_function_arg = false;
    
    expr* arg_expr = $2;
    
    if (arg_expr->type == boolexpr_e && (!arg_expr->truelist.empty() || !arg_expr->falselist.empty())) {
        expr* materialized = materialize_bool_expr(arg_expr, false, nullptr, false, false);
        arg_expr = materialized;
    }
    
patch_anonymous_function_jump(arg_expr, PATCH_FUNCTION_ARGUMENT);


    
    $$ = arg_expr;
    $$->next = nullptr;
}
|  elist COMMA {
    processing_function_arg = true;  
} expr {
    processing_function_arg = false;
    
    expr* arg_expr = $4;
    
    if (arg_expr->type == boolexpr_e && (!arg_expr->truelist.empty() || !arg_expr->falselist.empty())) {
        expr* materialized = materialize_bool_expr(arg_expr, false, nullptr, false, false);
        arg_expr = materialized;
    }
    
  patch_anonymous_function_jump(arg_expr, PATCH_FUNCTION_ARGUMENT);

    
    expr* tail = $1;
    while (tail->next) {
        tail = tail->next;
    }
    tail->next = arg_expr;
    arg_expr->next = nullptr;
    $$ = $1;
}
| { 
    $$ = nullptr; 
}


objectdef: LEFT_BRACKET {
    in_array_literal = true;
} elist RIGHT_BRACKET {   
    in_array_literal = false;
    
    if (function_depth == 0 && !pending_function_jumps.empty()) {
        for (unsigned jump : pending_function_jumps) {
            patchlabel(jump, nextquadlabel());
        }
        pending_function_jumps.clear();
    }
    
    $$ = newexpr(newtable_e);
    $$->sym = newtemp(); 
    emit(tablecreate, $$, nullptr, nullptr);

    expr* temp = $3;
    int i = 0;
    while (temp) {
        expr* index_expr = newexpr_constnum(i);
        emit(tablesetelem, temp, $$, index_expr);
        temp = temp->next;
        i++;
    }
}
| LEFT_BRACKET {
} indexed RIGHT_BRACKET {
    if (function_depth == 0 && !pending_function_jumps.empty()) {
        
        for (unsigned jump : pending_function_jumps) {
            patchlabel(jump, nextquadlabel());
        }
        pending_function_jumps.clear();
    }
    
    $$ = newexpr(newtable_e);
    $$->sym = newtemp();
    
    emit(tablecreate, $$, nullptr, nullptr);
    
    expr* temp = $3;
    int element_count = 0;
    while (temp) {
        emit(tablesetelem, temp, $$, temp->index);        
        temp = temp->next;
        element_count++;
    }
}


indexed: indexedelem {
    $$ = $1;
}
| indexed COMMA indexedelem {
    expr* temp = $1;
    while (temp->next) {
        temp = temp->next;
    }
    temp->next = $3;
    $$ = $1;
}
;

indexedelem: LEFT_BRACE expr COLON expr RIGHT_BRACE {
    $$ = $4;
    $$->index = $2;
    $$->next = nullptr;
}
;

block: LEFT_BRACE {
    end_expr_sequence();
    $<boolVal>$ = current_block_reachable;
    if (function_depth == 0 || loop_depth > 0) {
        enterScope();
    } 
} stmt_list RIGHT_BRACE {
    if (function_depth == 0 || loop_depth > 0) {
        exitScope();
    }
    $$ = $3;
    current_block_reachable = $<boolVal>1;
}
| LEFT_BRACE RIGHT_BRACE {
    end_expr_sequence();
    $$ = new stmt_t();
    if (function_depth == 0 || loop_depth > 0) {
        enterScope();
        exitScope();
    }
};

stmt_list: stmt {
    $$ = $1;
    resettemp();
}
| stmt_list stmt {
    $$ = $1;
    if ($2) {
        if (!$2->breaklist.empty()) $$->breaklist = merge($$->breaklist, $2->breaklist);
        if (!$2->contlist.empty()) $$->contlist = merge($$->contlist, $2->contlist);
        if (!$2->nextlist.empty()) $$->nextlist = merge($$->nextlist, $2->nextlist);
        if ($$->reachable) $$->reachable = $2->reachable;
        resettemp();
    }
}

funcdef: FUNCTION {
    tempstack.push(tempcounter);
    
    function_name_stack.push(current_function_name);
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    if (function_depth == 0) {
        pending_function_jumps.push_back(jumpQuad);
    } else {
        $<quadLabel>1 = jumpQuad;
    }
    
    function_depth++;
    enterScope();
    
    reset_formal_arg_offset();
    reset_function_local_offset();  
    
} opt_id {
    std::string funcName;
    if ($3) funcName = $3;
    else {
        funcName = "anon_func" + std::to_string(anonymous_function_counter++);
    }
    
    current_function_name = funcName;
    Symbol* existing = lookup(funcName, false, false);
    if (!existing || existing->type == USER_FUNCTION) {
        insert(funcName, USER_FUNCTION, yylineno);
    }
    Symbol* func_sym = lookup(funcName, false, false);
    update_symbol_scope_info(func_sym);
    emit(funcstart, lvalue_expr(func_sym), nullptr, nullptr);

}LEFT_PAREN idlist RIGHT_PAREN block {
    
    Symbol* func_sym = lookup(current_function_name, false, false);
    unsigned int funcEndLabel = nextquadlabel();
    emit(funcend, lvalue_expr(func_sym), nullptr, nullptr);
    
    if ($8 && !$8->nextlist.empty()) {
        backpatch($8->nextlist, funcEndLabel);
    }
    
    if (function_depth > 1) {
        unsigned int jumpQuad = $<quadLabel>1;
        unsigned int patch_target = nextquadlabel();

        patchlabel(jumpQuad, patch_target);
    }
    
    if (!tempstack.empty()) {
        tempcounter = tempstack.top();
        tempstack.pop();

    }
    
    exitScope();
    function_depth--;
    if (!function_name_stack.empty()) {
        current_function_name = function_name_stack.top();
        function_name_stack.pop();
    }
    
    $$ = newexpr(programfunc_e);
    $$->sym = func_sym;
};



opt_id: ID { $$ = $1; }
      | { $$ = nullptr; }
;

const: NUMBER { $$ = $1; }
     | REAL_NUMBER { $$ = $1; } 
     | STRING { $$ = -1; }  
     | NIL { $$ = NIL; }
     | TRUE { $$ = TRUE; }
     | FALSE { $$ = FALSE; }
     ;

idlist: ID {
    
    insert($1, FORMAL_ARGUMENT, yylineno);
    Symbol* sym = lookup(std::string($1), false, false);
    
    if (sym) {
        sym->type = FORMAL_ARGUMENT;    
        sym->space = Symbol::FORMAL_ARG; 
        sym->offset = formal_arg_offset++;
    }
}

| idlist COMMA ID {
    insert($3, FORMAL_ARGUMENT, yylineno);
    Symbol* sym = lookup(std::string($3), false, false);
    
    if (sym) {
        sym->type = FORMAL_ARGUMENT;     
        sym->space = Symbol::FORMAL_ARG; 
        sym->offset = formal_arg_offset++;

    }
}
|  
;



ifstmt: if_prefix M stmt %prec LOWER_THAN_ELSE {
    $$ = new stmt_t();
    expr* condition = (expr*)$<exprVal>1;
    
    unsigned int bodyStart = $2;
    
    backpatch_jumps(condition->truelist, bodyStart);
    
    if (condition->type == boolexpr_e && (!condition->truelist.empty() || !condition->falselist.empty())) {
        unsigned int nextQuad = nextquadlabel();
        backpatch(condition->falselist, nextQuad);
    }
    
    if ($3) {
        $$->breaklist = $3->breaklist;
        $$->contlist = $3->contlist;
        $$->nextlist = $3->nextlist;
    }
}
|if_prefix M stmt ELSE {
    expr* condition = (expr*)$<exprVal>1;
    
    unsigned int ifBodyStart = $2;
    backpatch_jumps(condition->truelist, ifBodyStart);
    
    if_falselist_stack.push(condition->falselist);

    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    $<quadLabel>$ = jumpQuad;
    
    current_block_reachable = true;
} M stmt {
    $$ = new stmt_t();
    
    unsigned int markerPos = $<quadLabel>6;
    
    stmt_t* if_stmt = $3;
    stmt_t* else_stmt = $7;
    
std::list<unsigned int> current_falselist;
if (!if_falselist_stack.empty()) {
    current_falselist = if_falselist_stack.top();
    if_falselist_stack.pop();
}

backpatch(current_falselist, markerPos);

    unsigned int jumpQuad = $<quadLabel>5;
    if (jumpQuad > 0 && jumpQuad < nextquadlabel()) {
        patchlabel(jumpQuad, nextquadlabel());
    }
    
    std::list<unsigned> ifJumpList;
    ifJumpList.push_back($<quadLabel>5);
    
    if (if_stmt) {
        $$->breaklist = if_stmt->breaklist;
        $$->contlist = if_stmt->contlist;
        if (!if_stmt->nextlist.empty()) {
            $$->nextlist = if_stmt->nextlist;
        }
    }
    
    $$->nextlist = merge($$->nextlist, ifJumpList);
    
    if (else_stmt) {
        $$->breaklist = merge($$->breaklist, else_stmt->breaklist);
        $$->contlist = merge($$->contlist, else_stmt->contlist);
        if (!else_stmt->nextlist.empty()) {
            $$->nextlist = merge($$->nextlist, else_stmt->nextlist);
        }
    }
};



if_prefix: IF {
    in_if_condition = true;  
} LEFT_PAREN expr RIGHT_PAREN {
    in_if_condition = false;
    $<exprVal>$ = prepare_condition_expr($4);
} M {
    expr* new_condition = newexpr(boolexpr_e);
    new_condition->truelist = $<exprVal>6->truelist;
    new_condition->falselist = $<exprVal>6->falselist;
    $<exprVal>$ = new_condition;
}


whilestmt: WHILE 
{ 
    loop_depth++; 
    unsigned int loop_start = nextquadlabel();
    $<quadLabel>$ = loop_start;
    in_boolean_context = true;
    current_block_reachable = true;  

} 
LEFT_PAREN expr RIGHT_PAREN {
    in_boolean_context = false;
    $<exprVal>$ = prepare_condition_expr($4);
} M stmt { 
    expr* condition = (expr*)$<exprVal>6;
    unsigned int body_start = $7;
    unsigned int loop_start = $<quadLabel>2;
    $$ = new stmt_t();

    emit(jump, nullptr, nullptr, loop_start);

    unsigned int loop_exit = nextquadlabel();

backpatch(condition->truelist, body_start);


    
   backpatch(condition->falselist, loop_exit);
    
if ($8) {
    if (!$8->breaklist.empty()) {
        backpatch($8->breaklist, loop_exit);
    }
    
    if (!$8->contlist.empty()) {
        backpatch($8->contlist, loop_start);
    }
}
    loop_depth--;
}


forstmt: FOR {
    loop_depth++;
} LEFT_PAREN for_init SEMICOLON M expr SEMICOLON {
    expr* condition;
    if ($7 && $7->type == boolexpr_e) {
        condition = materialize_bool_expr($7, false, nullptr, false, false);
    } else if ($7) {
        if ($7->type == constnum_e) {
            condition = $7;
        } else {
            condition = convert_to_bool_expr($7);
        }
    } else {
        condition = newexpr_constbool(true);
    }
    
    unsigned int true_jump = nextquadlabel();
    emit(if_eq, nullptr, condition, newexpr_constbool(true));
    
    unsigned int false_jump = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    unsigned int update_pos = nextquadlabel();
    expr* for_data = newexpr(var_e);
    for_data->truelist.push_back(true_jump);
    for_data->falselist.push_back(false_jump);
    for_data->numConst = $6;  
    for_data->next = condition;
    for_data->index = newexpr_constnum(update_pos);
    
    $<exprVal>$ = for_data;
}
for_update RIGHT_PAREN {
    expr* for_data = $<exprVal>9;
    unsigned int condition_pos = (unsigned int)for_data->numConst;
    emit(jump, nullptr, nullptr, condition_pos);
} M stmt {
    expr* for_data = $<exprVal>9;
    
    unsigned int body_pos = $13;
    unsigned int update_pos = (unsigned int)for_data->index->numConst;
    unsigned int true_jump = for_data->truelist.front();
    unsigned int false_jump = for_data->falselist.front();
    
    emit(jump, nullptr, nullptr, update_pos);
    unsigned int exit_pos = nextquadlabel();
    
    patchlabel(true_jump, body_pos);
    
    if (false_jump > 0 && false_jump < currQuad) {
        if (quads[false_jump-1].label == 0) {
            patchlabel(false_jump, exit_pos);
        }
    }
    
    if ($14) {
        if (!$14->breaklist.empty()) {
            backpatch($14->breaklist, exit_pos);
        }
        
        if (!$14->contlist.empty()) {
            backpatch($14->contlist, update_pos);
        }
    }
    
    current_block_reachable = true;
    loop_depth--;
    
    $$ = new stmt_t();
    
if ($14 && !$14->nextlist.empty()) {
        std::list<unsigned> return_jumps;
        
        for (unsigned jump_quad : $14->nextlist) {
            if (jump_quad > 0 && jump_quad <= quads.size()) {
                unsigned prev_quad_index = jump_quad - 2; 
                if (prev_quad_index < quads.size() && quads[prev_quad_index].op == return_op) {
                    return_jumps.push_back(jump_quad);
                } 
            }
        }
        
        if (!return_jumps.empty()) {
            $$->nextlist = return_jumps;
        }
    }
};
for_init: expr { 
    $<exprVal>$ = $1;
}
| for_init COMMA expr {
    $<exprVal>$ = $3;
}
| { 
    $<exprVal>$ = nullptr;
};



for_update: expr {  $<exprVal>$ = $1;} | { $<exprVal>$ = nullptr; } ;


returnstmt: RETURN expr SEMICOLON {
    if (function_depth == 0) {
        print_error("Error: Use of 'return' while not in a function at line " + std::to_string(yylineno));
    }
    
    expr* return_expr = $2;
    
    if (return_expr->type == boolexpr_e && (!return_expr->truelist.empty() || !return_expr->falselist.empty())) {
        return_expr = materialize_bool_expr(return_expr, false, nullptr, false, false);
    }
    
    emit(return_op, return_expr, nullptr, nullptr);
    
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    $$ = new stmt_t(false);
    $$->nextlist = newlist(jumpQuad);
    current_block_reachable = false;
        resettemp();

}
| RETURN SEMICOLON {
    if (function_depth == 0) {
        print_error("Error: Use of 'return' while not in a function at line " + std::to_string(yylineno));
    }
    
    emit(return_op, nullptr, nullptr, nullptr);
    
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    $$ = new stmt_t(false);
    $$->nextlist = newlist(jumpQuad);
    current_block_reachable = false;
};

%%

void yyerror(const char* s) {
    extern int yylineno;
    extern char* yytext;
    print_error(std::string("Error: ") + s + " at line " + std::to_string(yylineno) + ", near token '" + yytext + "'");
}
int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <input_file>" << std::endl;
        std::cerr << "Alpha Compiler - Phases 3 & 4 (Intermediate + Target Code Generation)" << std::endl;
        return 1;
    }
    
    while (!tempstack.empty()) {
        tempstack.pop();
    }
    
    pending_function_jumps.clear();
    
    initializeSymbolTable();
    current_scope = 0; 
    quads.clear();
    currQuad = 1;
    
    program_var_offset = 0;
    function_local_offset = 0;
    formal_arg_offset = 0;
    scope_space_counter = 0;
    
    yyin = fopen(argv[1], "r");
    if (!yyin) {
        std::cerr << "Error: Cannot open file " << argv[1] << std::endl;
        return 1;
    }
    
    int parse_result = yyparse();

    if (!pending_function_jumps.empty()) {
        unsigned int last_funcend_pos = 0;
        for (unsigned i = 0; i < quads.size(); i++) {
            if (quads[i].op == funcend) {
                last_funcend_pos = i + 1; 
            }
        }
        
        unsigned int main_program_start = nextquadlabel(); 
        for (unsigned i = last_funcend_pos; i < quads.size(); i++) {
            const quad& q = quads[i]; 
            if (q.op == assign || q.op == call || q.op == tablecreate || 
                q.op == tablesetelem || q.op == if_eq) {
                main_program_start = i + 1;
                break;
            }
        }
        
        for (unsigned jump : pending_function_jumps) {
            patchlabel(jump, main_program_start);
        }
        
        pending_function_jumps.clear();
    }

    if (parse_result == 0 && !has_semantic_errors) {
        print_quads();
        generate_target_code();
        

        std::string base_filename = argv[1];
        size_t dot_pos = base_filename.find_last_of('.');
        if (dot_pos != std::string::npos) {
            base_filename = base_filename.substr(0, dot_pos);
        }
        
        std::string binary_file = base_filename + ".abc";  
        std::string text_file = base_filename + ".txt";    



        write_binary_file(binary_file);
        write_text_file(text_file);
        
    } else {
        if (parse_result != 0) {
            std::cerr << "Syntax errors detected." << std::endl;
        } else {
            std::cerr << "Semantic errors detected." << std::endl;
        }
        
        if (!quads.empty()) {
            print_quads();
        }
    }
    
    fclose(yyin);
    return parse_result;
}
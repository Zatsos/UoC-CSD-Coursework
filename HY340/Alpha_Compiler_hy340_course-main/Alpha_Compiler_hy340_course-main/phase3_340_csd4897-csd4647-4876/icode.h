#ifndef ICODE_H
#define ICODE_H

#include <vector>
#include <string>
#include <iostream>
#include <list> 

enum SymbolType { 
    GLOBAL_VARIABLE = 0, 
    LOCAL_VARIABLE = 1, 
    FORMAL_ARGUMENT = 2, 
    USER_FUNCTION = 3, 
    LIBRARY_FUNCTION = 4
};

struct Symbol {
    std::string name;
    int type;  
    int scope;
    int line;
    bool active;
};

extern  bool in_expr_sequence;

extern int function_depth;
extern int current_scope;
extern bool current_block_reachable;
void begin_expr_sequence();
void end_expr_sequence();



void print_error(const std::string& message);

Symbol* lookup(const std::string& name, bool isGlobal = false, bool reportError = false);
void insert(const std::string& name, int type, int line);

enum iopcode {
    assign,            
    add, sub, mul, division, mod, 
    uminus,            
    and_op, or_op,      
    not_op,             
    if_eq, if_noteq,   
    if_lesseq, if_greatereq, if_less, if_greater,  
    jump,              
    call, param, return_op, getretval,  
    funcstart, funcend, 
    tablecreate, tablegetelem, tablesetelem  
};


enum expr_t { 
    var_e,             
    tableitem_e,        
    programfunc_e,      
    libraryfunc_e,     
    arithexpr_e,        
    boolexpr_e,     
    assignexpr_e,      
    newtable_e,        
    constnum_e,         
    constbool_e,       
    conststring_e,     
    nil_e             
};


struct expr {
    expr_t type;
    Symbol* sym;
    Symbol* original_sym;
    expr* index;
    double numConst;
    std::string strConst;
    bool boolConst;
    expr* next;
    std::list<unsigned> truelist;
    std::list<unsigned> falselist;  
    bool is_not_expr;
    bool is_direct_assign;
    Symbol* direct_assign_sym;
    bool is_func_call;
    expr* original_func;

    std::list<unsigned> pending_true_jumps;  
    std::list<unsigned> pending_false_jumps; 
    
    expr(expr_t t);
};

struct quad {
    iopcode op;
    expr* result;
    expr* arg1;
    expr* arg2;
    unsigned label;
    unsigned line;
    quad(iopcode op, expr* result, expr* arg1, expr* arg2, unsigned line);
};


struct stmt_t {
    std::list<unsigned int> breaklist;    
    std::list<unsigned int> contlist;   
    std::list<unsigned int> nextlist;   
    bool reachable;
    stmt_t() : breaklist(), contlist(), nextlist(), reachable(true) {}
    explicit stmt_t(bool is_reachable) : breaklist(), contlist(), nextlist(), reachable(is_reachable) {}
};


expr* newexpr(expr_t t);
expr* newexpr_constnum(double val);
expr* newexpr_constbool(bool val);
expr* newexpr_conststring(const std::string& val);
unsigned int istempname(const std::string& s);
unsigned int istempexpr(expr* e);
Symbol* newtemp();
void resettemp();
unsigned nextquadlabel();

void emit(iopcode op, expr* result, expr* arg1, expr* arg2);
void emit(iopcode op, expr* result, expr* arg1, unsigned label);
void patchlabel(unsigned quadNo, unsigned label);
void print_quads(std::ostream& out = std::cout);expr* lvalue_expr(Symbol* sym);
expr* member_item(expr* lv, const std::string& name);
expr* emit_iftableitem(expr* e);
void initializeSymbolTable();

void validateLvalueForIncrementOrDecrement(expr* e);
void emit_if_reachable(iopcode op, expr* result, expr* arg1, expr* arg2);
void emit_if_reachable(iopcode op, expr* result, expr* arg1, unsigned label);
expr* materialize_bool_expr(expr* condition, bool invert = false, 
    expr* second_condition = nullptr, 
    bool is_materialized_temp = false,
    bool is_direct_assign = false);
expr* create_bool_comparison(iopcode op, expr* left, expr* right);
expr* convert_to_bool_expr(expr* e);
expr* emit_binary_op(expr* left, expr* right, iopcode op);


void hideSymbols(int scope);
void enterScope();
void exitScope();
void printSymbolTable();


expr* handle_bool_function(expr* func, expr* left_operand, unsigned int marker_pos, bool is_and);
expr* handle_bool_operands(expr* left_bool, expr* right_operand, unsigned int marker_pos, bool is_and);
expr* prepare_bool_operand(expr* e);
expr* prepare_condition_expr(expr* condition);

void backpatch_jumps(std::list<unsigned>& jumps, unsigned target);

extern std::vector<quad> quads;
extern unsigned int currQuad;


#endif
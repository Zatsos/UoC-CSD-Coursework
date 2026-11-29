#include "icode.h"
#include <sstream>
#include <iomanip>
#include <set>
#include <cmath>
#include <algorithm>

extern int yylineno;
std::vector<quad> quads;
unsigned int currQuad = 0;
unsigned int tempcounter = 0;
bool current_block_reachable = true;
bool in_expr_sequence = false;
std::stack<unsigned int> tempstack;

unsigned int program_var_offset = 0;
unsigned int function_local_offset = 0; 
unsigned int formal_arg_offset = 0;
unsigned int scope_space_counter = 0;

std::stack<unsigned int> scope_offset_stack;
std::vector<FunctionInfo> function_table;
std::vector<std::string> string_table;
std::map<std::string, unsigned int> string_indices;
std::vector<double> number_table;
std::map<double, unsigned int> number_indices;
std::vector<unsigned int> user_function_table;
std::vector<std::string> library_function_table = {
    "print", "typeof", "totalarguments", "argument",
    "objectcopy", "objecttotalmembers", "objectmemberkeys", "strtonum", "input"
};

unsigned int add_string_constant(const std::string& str) {
    auto it = string_indices.find(str);
    if (it != string_indices.end()) {
        return it->second;
    }
    
    unsigned int index = string_table.size();
    string_table.push_back(str);
    string_indices[str] = index;
    return index;
}

unsigned int add_number_constant(double num) {
    auto it = number_indices.find(num);
    if (it != number_indices.end()) {
        return it->second;
    }
    
    unsigned int index = number_table.size();
    number_table.push_back(num);
    number_indices[num] = index;
    return index;
}

void enter_scope_space() {
    scope_offset_stack.push(function_local_offset);
    function_local_offset = 0;
}

void exit_scope_space() {
    if (!scope_offset_stack.empty()) {
        function_local_offset = scope_offset_stack.top();
        scope_offset_stack.pop();
    }
}

unsigned int current_scope_offset() {
    return function_local_offset;
}

void reset_formal_arg_offset() {
    formal_arg_offset = 0;
        std::cerr << "DEBUG: Reset formal_arg_offset to 0" << std::endl;

}

void reset_function_local_offset() {
    function_local_offset = 0;
}

void increase_current_scope_offset() {
    function_local_offset++;
}



void update_symbol_scope_info(Symbol* sym) {
    if (!sym) return;
    
    if (sym->type == FORMAL_ARGUMENT || sym->space == Symbol::FORMAL_ARG) {
        return;
    }
    
    if (function_depth > 0) {
        bool looks_like_formal_arg = (
            sym->scope == current_scope &&          
            sym->offset <= 10 &&                     
            sym->line == yylineno &&                
            sym->active                              
        );
        
        if (looks_like_formal_arg) {
            return;
        }
    }
    
    if (sym->offset != 0 && sym->space != Symbol::PROGRAM_VAR) {
        return;
    }
    
    if (current_scope == 0) {
        sym->space = Symbol::PROGRAM_VAR;
        if (sym->offset == 0) {
            sym->offset = program_var_offset++;
        }
    } else {
        sym->space = Symbol::FUNCTION_LOCAL;
        if (sym->offset == 0) {
            sym->offset = function_local_offset++;
        }
    }
}

expr::expr(expr_t t) : type(t), sym(nullptr), original_sym(nullptr), index(nullptr), 
                  numConst(0), boolConst(false), next(nullptr),
                  is_not_expr(false), is_direct_assign(false), direct_assign_sym(nullptr),
                  is_func_call(false), original_func(nullptr) {}
                   
quad::quad(iopcode _op, expr* _result, expr* _arg1, expr* _arg2, unsigned _line) 
                  : op(_op), result(_result), arg1(_arg1), arg2(_arg2), label(0), line(_line) {}


expr* newexpr(expr_t t) {
    return new expr(t);
}


expr* newexpr_constnum(double val) {
    expr* e = newexpr(constnum_e);
    e->numConst = val;
    return e;
}

expr* newexpr_constbool(bool val) {
    expr* e = newexpr(constbool_e);
    e->boolConst = val;
    return e;
}

expr* newexpr_conststring(const std::string& val) {
    expr* e = newexpr(conststring_e);
    e->strConst = val;
    return e;
}

unsigned int istempname(const std::string& s) {
    return s.rfind("temp", 0) == 0; 
}

unsigned int istempexpr(expr* e) {
    return e && e->sym && istempname(e->sym->name);
}

void resettemp() {
    tempcounter = 0;

}

std::string newtempname() {

    std::string name = "temp" + std::to_string(tempcounter++);

    return name;
}

void begin_expr_sequence() {
    if (!in_expr_sequence) {
        in_expr_sequence = true;
    }
}

void end_expr_sequence() {
    in_expr_sequence = false;
}

Symbol* newtemp() {
    std::string name = newtempname();
    
    Symbol* sym = lookup(name, false, false);
    if (sym) {
        if (sym->type != FORMAL_ARGUMENT && sym->space != Symbol::FORMAL_ARG) {
            update_symbol_scope_info(sym);
        }
        return sym;
    }
    
    SymbolType type;
    if (function_depth == 0 && current_scope == 0) {
        type = GLOBAL_VARIABLE;
    } else {
        type = LOCAL_VARIABLE;
    }
    
    insert(name, type, 0); 
    Symbol* result = lookup(std::string(name), false, false);
    
    if (result && result->type != FORMAL_ARGUMENT && result->space != Symbol::FORMAL_ARG) {
        update_symbol_scope_info(result);
    }
    
    return result;
}


Symbol* safe_lookup_for_lvalue(const std::string& name) {
    Symbol* sym = lookup(name, false, false);
    
    if (!sym) {
        SymbolType type = (current_scope == 0) ? GLOBAL_VARIABLE : LOCAL_VARIABLE;
        insert(name, type, yylineno);
        sym = lookup(name, false, false);
        
        if (sym && sym->offset == 0 && sym->type != FORMAL_ARGUMENT && sym->space != Symbol::FORMAL_ARG) {
            update_symbol_scope_info(sym);
        }
    } 
    
    return sym;
}

void debug_symbol_enums() {
    std::cerr << "DEBUG Symbol space enums:" << std::endl;
    std::cerr << "  PROGRAM_VAR=" << (int)Symbol::PROGRAM_VAR << std::endl;
    std::cerr << "  FUNCTION_LOCAL=" << (int)Symbol::FUNCTION_LOCAL << std::endl;
    std::cerr << "  FORMAL_ARG=" << (int)Symbol::FORMAL_ARG << std::endl;
}

std::list<unsigned> newlist(unsigned quad) {
    std::list<unsigned> list;
    list.push_back(quad);
    return list;
}


std::list<unsigned> merge(std::list<unsigned>& list1, const std::list<unsigned>& list2) {
    for (auto item : list2) {
        list1.push_back(item);
    }
    return list1;
}


unsigned nextquadlabel() {
    return currQuad;
}


void emit(iopcode op, expr* result, expr* arg1, expr* arg2) {
    bool should_emit = true;
    if (!current_block_reachable) {
        if (op != funcstart && op != funcend && op != jump && 
            op != return_op && op != call && op != param && op != getretval && op != assign &&
            op != add && op != sub && op != mul && op != division && op != mod &&
            op != tablecreate && op != tablesetelem && op != tablegetelem && 
            op != if_eq && op != if_noteq && op != if_less && op != if_lesseq && 
            op != if_greater && op != if_greatereq) {
            should_emit = false;
        }
    }    
    
    if (should_emit) {
        quad q(op, result, arg1, arg2, yylineno);
        quads.push_back(q);
        currQuad++;
    }
}

void emit(iopcode op, expr* result, expr* arg1, unsigned label) {
    bool should_emit = true;
    if (!current_block_reachable) {
        if (op != funcstart && op != funcend && op != jump && 
            op != return_op && op != call && op != param && op != getretval && op != assign &&
            op != add && op != sub && op != mul && op != division && op != mod &&
            op != tablecreate && op != tablesetelem && op != tablegetelem && 
            op != if_eq && op != if_noteq && op != if_less && op != if_lesseq && 
            op != if_greater && op != if_greatereq) {
            should_emit = false;
        }
    }
    
    if (should_emit) {
        quad q(op, result, arg1, nullptr, yylineno);
        q.label = label;
        quads.push_back(q);
        currQuad++;
    }
}


void patchlabel(unsigned quadNo, unsigned label) {
   unsigned arrayIndex = quadNo - 1;
    quads[arrayIndex].label = label;
}


bool patch_anonymous_function_jump(expr* func_expr, PatchContext context, unsigned int explicit_target) {
    if (!func_expr || func_expr->type != programfunc_e || !func_expr->sym || 
        func_expr->sym->name.find("anon_func") != 0) {
        return false;
    }
    
    bool found_and_patched = false;
    unsigned int function_start_quad = 0;
    unsigned int patched_jump_quad = 0;
    

    for (unsigned i = 0; i < quads.size(); i++) {
        if (quads[i].op == funcstart && quads[i].result && 
            quads[i].result->sym && 
            quads[i].result->sym->name == func_expr->sym->name) {
            function_start_quad = i + 1;
            break;
        }
    }
    
    if (function_start_quad > 0) {
        unsigned array_start = function_start_quad - 1;
        
        for (int i = array_start - 1; i >= 0; i--) {
            if (quads[i].op == jump && quads[i].label == 0) {
                bool is_our_jump = true;
                
                for (unsigned j = i + 1; j < array_start; j++) {
                    if (quads[j].op == funcstart && quads[j].result && 
                        quads[j].result->sym && 
                        quads[j].result->sym->name != func_expr->sym->name) {
                        is_our_jump = false;
                        break;
                    }
                }
                
                if (is_our_jump) {
                    unsigned int patch_target;
                    
                    if (explicit_target > 0) {
                        patch_target = explicit_target;
                    } else {
                        switch (context) {
                            case PATCH_TABLE_ASSIGNMENT:
                                patch_target = nextquadlabel() - 1;
                                break;
                            case PATCH_REGULAR_ASSIGNMENT:
                                patch_target = nextquadlabel();
                                for (unsigned k = function_start_quad; k < quads.size(); k++) {
                                    if (quads[k].op == funcend && quads[k].result && 
                                        quads[k].result->sym && 
                                        quads[k].result->sym->name == func_expr->sym->name) {
                                        patch_target = k + 2; 
                                        break;
                                    }
                                }
                                break;
                            case PATCH_FUNCTION_ARGUMENT:
                            default:
                                patch_target = nextquadlabel();
                                break;
                        }
                    }
                    
                    patchlabel(i + 1, patch_target);
                    patched_jump_quad = i + 1;
                    found_and_patched = true;
                    break;
                }
            }
        }
    }
    
    if (found_and_patched && patched_jump_quad > 0) {
        auto it = std::find(pending_function_jumps.begin(), 
                           pending_function_jumps.end(), patched_jump_quad);
        if (it != pending_function_jumps.end()) {
            pending_function_jumps.erase(it);
        }
    }
    
    return found_and_patched;
}

std::string iopcode_to_string(iopcode op) {
    switch(op) {
        case assign: return "assign";
        case add: return "add";
        case sub: return "sub";
        case mul: return "mul";
        case division: return "div";
        case mod: return "mod";
        case uminus: return "uminus";
        case and_op: return "and";
        case or_op: return "or";
        case not_op: return "not";
        case if_eq: return "if_eq";
        case if_noteq: return "if_noteq";
        case if_lesseq: return "if_lesseq";
        case if_greatereq: return "if_greatereq";
        case if_less: return "if_less";
        case if_greater: return "if_greater";
        case jump: return "jump";
        case call: return "call";
        case param: return "param";
        case return_op: return "ret";
        case getretval: return "getretval";
        case funcstart: return "funcstart";
        case funcend: return "funcend";
        case tablecreate: return "tablecreate";
        case tablegetelem: return "tablegetelem";
        case tablesetelem: return "tablesetelem";
        default: return "unknown";
    }
}


void print_expr(const expr* e, int width, std::ostream& out) {
    std::string str = "";
    
    if (!e) {
        str = "";
    } else {
        try {
            if (e->type == constnum_e) {
                if (e->numConst == std::floor(e->numConst)) {
                    str = std::to_string(static_cast<int>(e->numConst));
                } else {
                    std::ostringstream ss;
                    ss << std::fixed << std::setprecision(6) << e->numConst;
                    str = ss.str();
                }
            } else if (e->type == constbool_e) {
                str = e->boolConst ? "true" : "false";
            } else if (e->type == conststring_e) {
                std::string content = e->strConst;
                if (content.size() >= 2 && content.front() == '\"' && content.back() == '\"') {
                    content = content.substr(1, content.size() - 2);
                }
                str = "\"" + content + "\"";
            } else if (e->type == nil_e) {
                str = "nil";  
            } 
            else if (e->type == libraryfunc_e || e->type == programfunc_e) {
                if (e->sym && !e->sym->name.empty()) {
                    str = e->sym->name;
                } else {
                    str = (e->type == libraryfunc_e) ? "(libfunc)" : "(progfunc)";
                }
            }
            else if (e->sym && !e->sym->name.empty()) {
                str = e->sym->name;
            } else {
                switch (e->type) {
                    case tableitem_e: str = "(tableitem)"; break;
                    case programfunc_e: str = "(func)"; break;
                    case libraryfunc_e: str = "(libfunc)"; break;
                    case arithexpr_e: str = "(arith)"; break;
                    case boolexpr_e: str = "(bool)"; break;
                    case assignexpr_e: str = "(assign)"; break;
                    case newtable_e: str = "(table)"; break;
                    case var_e: str = "(var)"; break;
                    default: str = "(expr)"; break;
                }
            }
        } catch (const std::exception& e) {
            str = "(error)";
        }
    }
    
    out << std::setw(width) << str;
}

void print_quads(std::ostream& out) {
    auto print_field = [&out](const expr* e, int width) {
        print_expr(e, width, out);  
        out << "| ";
    };

    out << std::left << std::setw(11) << "Quad#" << "| "
        << std::left << std::setw(15) << "opcode" << "| "
        << std::setw(20) << "arg1" << "| " 
        << std::setw(20) << "arg2" << "| " 
        << std::setw(20) << "result" << "| " 
        << std::setw(10) << "label" << "| "
        << "line" << std::endl;
    out << "--------------------------------------------------------------------------------------------------------------" << std::endl;
    
    for (unsigned i = 0; i < quads.size(); i++) {
   
        try {
            const quad& q = quads[i];
            
           out << std::left << std::setw(9) << (i+1) << ": | ";
            out << std::setw(15) << iopcode_to_string(q.op) << "| ";
            
            switch(q.op) {
                case if_eq: case if_noteq: case if_less: case if_lesseq: 
                case if_greater: case if_greatereq:
                    print_field(q.arg1, 20);
                    print_field(q.arg2, 20);
                    print_field(nullptr, 20);
                    break;
                
                case jump:
                    print_field(nullptr, 20);
                    print_field(nullptr, 20);
                    print_field(nullptr, 20);
                    break;
                    
                case assign:
                    print_field(q.arg1, 20);
                    print_field(q.arg2, 20);
                    print_field(q.result, 20);
                    break;

                    case call:
                    print_field(q.arg1, 20);     
                    print_field(nullptr, 20);     
                    print_field(nullptr, 20);     
                    break;
                
                case tablecreate: case funcstart: case funcend:
                    print_field(q.result, 20);
                    print_field(nullptr, 20);
                    print_field(nullptr, 20);
                    break;
                
                case param:
                    print_field(q.arg1, 20);
                    print_field(nullptr, 20);
                    print_field(nullptr, 20);
                    break;
                
                case getretval: case return_op:
                    print_field(nullptr, 20);
                    print_field(nullptr, 20);
                    print_field(q.result, 20);
                    break;
                
                default:
                    print_field(q.arg1, 20);
                    print_field(q.arg2, 20);
                    print_field(q.result, 20);
                    break;
            }
            
            out << std::setw(10) << (q.label & 0x7FFFFFFF) << "| ";
            out << q.line << std::endl;
        } 
        catch (const std::exception& e) {
            std::cerr << "ERROR printing quad #" << (i+1) << ": " << e.what() << std::endl;
        }
        catch (...) {
            std::cerr << "UNKNOWN ERROR printing quad #" << (i+1) << std::endl;
        }
    }
    
    out << "\n";
}


expr* lvalue_expr(Symbol* sym) {
    if (!sym) {
        expr* e = newexpr(var_e);
        return e;
    }
    
    expr_t exprType;
    switch(sym->type) {
        case LIBRARY_FUNCTION:
            exprType = libraryfunc_e;
            break;
        case USER_FUNCTION:
            exprType = programfunc_e;
            break;
        case GLOBAL_VARIABLE:
        case LOCAL_VARIABLE:
        case FORMAL_ARGUMENT:
        default:
            exprType = var_e;
            break;
    }
    
    expr* e = newexpr(exprType);
    e->sym = sym;
    return e;
}



expr* emit_binary_op(expr* left, expr* right, iopcode op) {
    
    if (!left || !right) {
        return nullptr;
    }
    
    expr* result = newexpr(arithexpr_e);
    
    if (istempexpr(left)) {
        result->sym = left->sym;    
    } else if (istempexpr(right)) {
        result->sym = right->sym; 
    } else {
        result->sym = newtemp();
    }
    

    emit(op, result, left, right);

    return result;
}

expr* create_bool_comparison(iopcode op, expr* left, expr* right) {
    expr* result = newexpr(boolexpr_e);
    
   
    unsigned int ifQuad = nextquadlabel();
    emit(op, nullptr, left, right);
    result->truelist = newlist(ifQuad);    
    
   
    unsigned int jumpQuad = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    result->falselist = newlist(jumpQuad); 
    
    return result;
}


expr* convert_to_bool_expr(expr* e) {
    if (!e) {
        return nullptr;
    }

    if (e->type == boolexpr_e) {
        return e;
    }

    return create_bool_comparison(if_eq, e, newexpr_constbool(true));
}


expr* member_item(expr* lv, const std::string& name) {
    if (!lv) {
        return nullptr;
    }
    
    
    expr* table = emit_iftableitem(lv);
    
   
    expr* ti = newexpr(tableitem_e);
    ti->sym = table->sym;                     
    ti->index = newexpr_conststring(name);    
    return ti;
}


expr* emit_iftableitem(expr* e) {
    if (!e) return nullptr;

    if (e->type != tableitem_e) {
        if (e->type == libraryfunc_e || e->type == programfunc_e) {
            return e;
        }
        return e;
    }

    expr* result = newexpr(var_e);
    result->sym = newtemp();
    
    expr* table = newexpr(var_e);
    table->sym = e->sym;
    
    emit(tablegetelem, result, table, e->index);
    
    return result;
}

void backpatch(std::list<unsigned>& list, unsigned label) {
    static const std::set<iopcode> jump_ops = {
        jump, if_eq, if_noteq, if_less, if_lesseq, if_greater, if_greatereq
    };
    
    for (unsigned quad_index : list) {
        if (quad_index < 1 || quad_index > quads.size()) continue;
        
        unsigned array_index = quad_index - 1;
        quad& q = quads[array_index];
        
        if (jump_ops.find(q.op) == jump_ops.end()) continue;
        
        bool is_or_marker = (q.label & 0x80000000) != 0;
        q.label = (label & 0x7FFFFFFF) | (is_or_marker ? 0x80000000 : 0);
    }
}


void backpatch_jumps(std::list<unsigned>& jumps, unsigned target) {
    for (auto jump : jumps) {
        patchlabel(jump, target); 
    }
}


void validateLvalueForIncrementOrDecrement(expr* e) {
    if (!e || !e->sym) return;
    
    Symbol* entry = e->sym;
    if (entry && (entry->type == USER_FUNCTION || entry->type == LIBRARY_FUNCTION)) {
        print_error("Error: Using " + std::string(entry->type == USER_FUNCTION ? "ProgramFunc" : "LibFunc") + 
                    " '" + entry->name + "' as an lvalue at line " + std::to_string(yylineno));
    }
}


expr* materialize_bool_expr(expr* condition, bool invert, 
    expr* second_condition, 
    bool is_materialized_temp,
    bool is_direct_assign) {
    
    expr* temp = nullptr;

    if (!is_direct_assign) {

        temp = newexpr(var_e);
        temp->sym = newtemp();


        unsigned int trueLabel = nextquadlabel();
        emit(assign, temp, newexpr_constbool(true), nullptr);

        unsigned int jumpLabel = nextquadlabel();
        emit(jump, nullptr, nullptr, (unsigned int)0);

        unsigned int falseLabel = nextquadlabel();
        emit(assign, temp, newexpr_constbool(false), nullptr);

        if (second_condition == nullptr) {

            if (invert) {
               
                backpatch(condition->truelist, falseLabel);
                backpatch(condition->falselist, trueLabel);
            } else {
                backpatch(condition->truelist, trueLabel);
                backpatch(condition->falselist, falseLabel);
            }
        } else {
            backpatch(condition->truelist, trueLabel);

            if (is_materialized_temp) {
                unsigned int checkQuad = nextquadlabel();
                emit(if_eq, nullptr, second_condition, newexpr_constbool(true));
                unsigned int jumpFalseQuad = nextquadlabel();
                emit(jump, nullptr, nullptr, (unsigned int)0);

                patchlabel(checkQuad, trueLabel);
                patchlabel(jumpFalseQuad, falseLabel);
            } else {
                backpatch(second_condition->truelist, trueLabel);
                backpatch(second_condition->falselist, falseLabel);
            }
        }

        unsigned int nextQuad = nextquadlabel();
        patchlabel(jumpLabel, nextQuad);
    }

    return temp;
}



expr* prepare_bool_operand(expr* e) {
    if (!e) {
        return nullptr;
    }
    
    if (e->type == boolexpr_e) {
        return e;
    }
    
    unsigned int if_pos = nextquadlabel();
    emit(if_eq, nullptr, e, newexpr_constbool(true));
    
    unsigned int jump_pos = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    expr* new_bool = newexpr(boolexpr_e);
    new_bool->truelist = newlist(if_pos);   
    new_bool->falselist = newlist(jump_pos); 
    
    return new_bool;
}



expr* handle_bool_function(expr* func, expr* left_operand, unsigned int marker_pos, bool is_and) {
    Symbol* func_sym = func->sym;
    std::vector<quad> func_quads;
    bool found_func = false;
    unsigned int func_start_idx = 0;
    unsigned int func_end_idx = 0;
    int removed_quads = 0;
    

    for (unsigned i = 0; i < quads.size(); i++) {
        if (quads[i].op == funcstart && quads[i].result && quads[i].result->sym == func_sym) {
            func_start_idx = i;
            func_end_idx = i;
            
            while (func_end_idx < quads.size() && 
                  !(quads[func_end_idx].op == funcend && quads[func_end_idx].result && 
                    quads[func_end_idx].result->sym == func_sym)) {
                func_end_idx++;
            }
            
            if (func_end_idx < quads.size()) {
                for (unsigned j = func_start_idx; j <= func_end_idx; j++) {
                    func_quads.push_back(quads[j]);
                }
                
                removed_quads = func_end_idx - func_start_idx + 1;
                quads.erase(quads.begin() + func_start_idx, quads.begin() + func_end_idx + 1);
                currQuad -= removed_quads;
                
                found_func = true;
                break;
            }
        }
    }
    
    current_block_reachable = true;
    
    if (found_func) {
        for (const auto& q : func_quads) {
            quads.push_back(q);
            currQuad++;
        }
    } else {
        emit(funcstart, lvalue_expr(func_sym), nullptr, nullptr);
        emit(funcend, lvalue_expr(func_sym), nullptr, nullptr);
    }
    
    unsigned int func_check_pos = nextquadlabel();
    emit(if_eq, nullptr, func, newexpr_constbool(true));
    
    unsigned int func_jump_pos = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    unsigned int true_assign_pos = nextquadlabel();
    emit(assign, func, newexpr_constbool(true), nullptr);
    
    unsigned int after_true_pos = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    unsigned int false_assign_pos = nextquadlabel();
    emit(assign, func, newexpr_constbool(false), nullptr);

    if (is_and) {
        backpatch(left_operand->truelist, marker_pos);
        backpatch(left_operand->falselist, false_assign_pos);
    } else {
        backpatch(left_operand->truelist, true_assign_pos);
        backpatch(left_operand->falselist, marker_pos);
    }

    for (unsigned i = 0; i < quads.size(); i++) {
        if (quads[i].op == if_eq && quads[i].arg1 && quads[i].arg1->sym && 
            istempname(quads[i].arg1->sym->name)) {
            
            unsigned if_eq_quad = i + 1;
            
            if (if_eq_quad != true_assign_pos) {
                patchlabel(if_eq_quad, is_and ? false_assign_pos : true_assign_pos);
                if (i+1 < quads.size() && quads[i+1].op == jump) {
                    patchlabel(i+2, marker_pos);
                }
                break;
            }
        }
    }
    
    if (!left_operand->pending_true_jumps.empty()) {
        std::list<unsigned> temp_list;
        for (auto quad_num : left_operand->pending_true_jumps) {
            temp_list.push_back(quad_num);
        }
        backpatch(temp_list, is_and ? marker_pos : true_assign_pos);
    }

    if (!left_operand->pending_false_jumps.empty()) {
        std::list<unsigned> temp_list;
        for (auto quad_num : left_operand->pending_false_jumps) {
            temp_list.push_back(quad_num);
        }
        backpatch(temp_list, is_and ? false_assign_pos : marker_pos);
    }
    
    patchlabel(func_check_pos, is_and ? marker_pos : true_assign_pos);
    patchlabel(func_jump_pos, false_assign_pos);
    
    unsigned int next_quad = nextquadlabel();
    patchlabel(after_true_pos, next_quad);
    
    return func;
}


expr* handle_bool_operands(expr* left_bool, expr* right_operand, unsigned int marker_pos, bool is_and) {
    expr* result = newexpr(boolexpr_e);
    
    if (right_operand->type == boolexpr_e) {
        if (is_and) {
            backpatch(left_bool->truelist, marker_pos);
            result->truelist = right_operand->truelist;  
            result->falselist = merge(left_bool->falselist, right_operand->falselist);
        } else {
            backpatch(left_bool->falselist, marker_pos); 
            
            std::list<unsigned> temp_truelist = newlist(0);
            temp_truelist.pop_back();
            for (auto item : left_bool->truelist) {
                temp_truelist.push_back(item);
            }
            for (auto item : right_operand->truelist) {
                temp_truelist.push_back(item);
            }
            result->truelist = temp_truelist;         
            result->falselist = right_operand->falselist;
        }
    } else {
    
        if (is_and) {
            backpatch(left_bool->truelist, marker_pos); 
        } else {
            backpatch(left_bool->falselist, marker_pos); 
        }
        
        unsigned int if_quad = nextquadlabel();
        emit(if_eq, nullptr, right_operand, newexpr_constbool(true));
        
        unsigned int jump_quad = nextquadlabel();
        emit(jump, nullptr, nullptr, (unsigned int)0);
        
        if (is_and) {
            result->truelist = newlist(if_quad);
            result->falselist = merge(left_bool->falselist, newlist(jump_quad));
        } else {
            std::list<unsigned> temp_list = newlist(if_quad);
            std::list<unsigned> temp_truelist = newlist(0);
            temp_truelist.pop_back();
            
           
            for (auto item : left_bool->truelist) {
                temp_truelist.push_back(item);
            }
            for (auto item : temp_list) {
                temp_truelist.push_back(item);
            }
            
            result->truelist = temp_truelist;
            result->falselist = newlist(jump_quad);  
        }
    }
    
    return result;
}




expr* prepare_condition_expr(expr* condition) {
    if (condition->type == boolexpr_e) {
        if (condition->truelist.size() > 1) {
            expr* temp;
            if (condition->sym && istempname(condition->sym->name)) {
                temp = newexpr(var_e);
                temp->sym = condition->sym;
            } else {
                temp = materialize_bool_expr(condition, false, nullptr, false, false);
            }
            return create_bool_comparison(if_eq, temp, newexpr_constbool(true));
        }
        else if (condition->truelist.size() == 1 && condition->falselist.size() == 1 && !condition->sym) {
            expr* temp = materialize_bool_expr(condition, false, nullptr, false, false);
            return create_bool_comparison(if_eq, temp, newexpr_constbool(true));
        }
        else if (condition->truelist.size() == 1 && condition->falselist.size() >= 2 && !condition->sym) {
            expr* temp = materialize_bool_expr(condition, false, nullptr, false, false);
            return create_bool_comparison(if_eq, temp, newexpr_constbool(true));
        }
        return condition;
    }
    else if (condition->type == constbool_e) {
        return create_bool_comparison(if_eq, condition, newexpr_constbool(true));
    } 
    else if (condition->type != boolexpr_e) {
        return convert_to_bool_expr(condition);
    }
    return condition;
}
 
extern Symbol* lookup(const std::string& name);
extern void insert(const std::string& name, int type, int line);
extern int function_depth;
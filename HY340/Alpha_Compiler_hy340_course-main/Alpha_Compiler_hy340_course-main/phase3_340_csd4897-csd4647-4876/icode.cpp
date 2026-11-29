#include "icode.h"
#include <cassert>
#include <sstream>
#include <iomanip>
#include <set>
#include <map>

extern int yylineno;
std::vector<quad> quads;
unsigned int currQuad = 0;
unsigned int tempcounter = 0;
bool current_block_reachable = true;
bool in_expr_sequence = false;
unsigned int expr_sequence_start = 0;



expr::expr(expr_t t) : type(t), sym(nullptr), original_sym(nullptr), index(nullptr), 
                  numConst(0), boolConst(false), next(nullptr),
                  is_not_expr(false), is_direct_assign(false), direct_assign_sym(nullptr),
                  is_func_call(false), original_func(nullptr) {}
                   
quad::quad(iopcode _op, expr* _result, expr* _arg1, expr* _arg2, unsigned _line) 
                  : op(_op), result(_result), arg1(_arg1), arg2(_arg2), label(0), line(_line) {}


/* Creates a new expression node of the specified type */
expr* newexpr(expr_t t) {
    return new expr(t);
}


/* Creates a constant number expression  */
expr* newexpr_constnum(double val) {
    expr* e = newexpr(constnum_e);
    e->numConst = val;
    return e;
}

/* Creates a constant boolean expression (true/false) */
expr* newexpr_constbool(bool val) {
    expr* e = newexpr(constbool_e);
    e->boolConst = val;
    return e;
}

/* Creates a constant string expression */
expr* newexpr_conststring(const std::string& val) {
    expr* e = newexpr(conststring_e);
    e->strConst = val;
    return e;
}

/* Checks if a string is a temporary variable name (starts with "temp") */
unsigned int istempname(const std::string& s) {
    return s.rfind("temp", 0) == 0; 
}

/* Checks if an expression uses a temporary variable for intermediate results */
unsigned int istempexpr(expr* e) {
    return e && e->sym && istempname(e->sym->name);
}

/* makes a new temporary variable name */
std::string newtempname() {
    std::string name = "temp" + std::to_string(tempcounter++);
    return name;
}

/* resets the temp variable counter */
void resettemp() {
    tempcounter = 0;
}

/* Starts tracking an expression sequence and saves current temp counter */
void begin_expr_sequence() {
    if (!in_expr_sequence) {
        in_expr_sequence = true;
        expr_sequence_start = tempcounter;
    }
}

/* Ends the expression sequence tracking */
void end_expr_sequence() {
    in_expr_sequence = false;
}

/* Creates a new temporary variable and adds it to symbol table */
Symbol* newtemp() {
    std::string name = newtempname();
    Symbol* sym = lookup(name, false, false);
    if (sym) {
        return sym;
    }
    insert(name, 1, 0); 
    
    return lookup(name, false, false);
}


/* Creates a new list containing a single quad number for backpatching jump targets */
std::list<unsigned> newlist(unsigned quad) {
    std::list<unsigned> list;
    list.push_back(quad);
    return list;
}



/*  Merges two lists of unsigned integers into one. The second list is appended to the end of the first list.*/
std::list<unsigned> merge(std::list<unsigned>& list1, const std::list<unsigned>& list2) {
    for (auto item : list2) {
        list1.push_back(item);
    }
    return list1;
}


/* Returns the next available quad index in the intermediate code sequence.
   Used to get a reference to the next instruction that will be generated. */
unsigned nextquadlabel() {
    return currQuad;
}


/* Creates and emits a new quad instruction with operation and up to three operands.
   Skips instruction generation in unreachable blocks except for special instructions like jumps and function-related operations. */
void emit(iopcode op, expr* result, expr* arg1, expr* arg2) {
    bool should_emit = true;
    if (!current_block_reachable) {
        if (op != funcstart && op != funcend && op != jump && 
            op != return_op && op != call && op != param && op != getretval && op != assign &&
            op != add &&
            op != tablecreate && op != tablesetelem) {
            should_emit = false;
        }
    }    
    if (should_emit) {
        quad q(op, result, arg1, arg2, yylineno);
        quads.push_back(q);
        currQuad++;
    }
}


/* Overloaded version of emit that takes a label parameter instead of arg2.
   Used specifically for instructions that need jump target labels like conditional and unconditional jumps. */
void emit(iopcode op, expr* result, expr* arg1, unsigned label) {
    bool should_emit = true;
    if (!current_block_reachable) {
        if (op != funcstart && op != funcend && op != jump && 
            op != return_op && op != call && op != param && op != getretval && op != assign &&
            op != tablecreate && op != tablesetelem) {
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

/* Updates the jump target label of a previously generated quad instruction.
   Converts from 1-based quad numbering to 0-based array indexing when applying the patch. */
void patchlabel(unsigned quadNo, unsigned label) {
   unsigned arrayIndex = quadNo - 1;
    quads[arrayIndex].label = label;
}


/* Converts an iopcode to a string representation */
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



void print_expr(const expr* e, int width, std::ostream& out = std::cout) {
    std::string str = "";
    
    if (!e) {
        str = "";
    } else {
        try {
            if (e->type == constnum_e) {
                str = std::to_string(static_cast<int>(e->numConst));
            } else if (e->type == constbool_e) {
                str = e->boolConst ? "true" : "false";
            } else if (e->type == conststring_e) {
                std::string content = e->strConst;
                if (content.size() >= 2 && content.front() == '\"' && content.back() == '\"') {
                    content = content.substr(1, content.size() - 2);
                }
                str = "\"" + content + "\"";
            } else if (e->sym && !e->sym->name.empty()) {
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
                    default: str = "(expr)"; break;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "EXCEPTION" << e.what() << std::endl;
            str = "(error)";
        }
    }
    
    out << std::setw(width) << str;
}

/* Prints the quads in a formatted way */
void print_quads(std::ostream& out) {
    auto print_field = [&out](const expr* e, int width) {
        print_expr(e, width, out);  // Make sure to pass the output stream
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
                    // Using q.arg2 directly as it represents the second argument in the 'assign' case
                    print_field(q.arg2, 20);
                    print_field(q.result, 20);
                    break;
                
                case tablecreate: case call: case funcstart: case funcend:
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

/* Creates a variable expression from a symbol table entry
   Used to convert symbols into usable expression nodes */
expr* lvalue_expr(Symbol* sym) {
    if (!sym) {
        // Create empty variable expression for null symbols
        expr* e = newexpr(var_e);
        return e;
    }
    
    // Create variable expression linked to the symbol
    expr* e = newexpr(var_e);
    e->sym = sym;
    return e;
}

/* Generates binary arithmetic operations with temporary variable optimization
   Used for +, -, *, /, % operations between expressions */
expr* emit_binary_op(expr* left, expr* right, iopcode op) {
    expr* result = newexpr(arithexpr_e);
    
    // Optimize temporary variable usage by reusing existing temps when possible
    if (istempexpr(left) && left->type == arithexpr_e) {
        result->sym = left->sym;    // Reuse left operand's temporary
    } else if (istempexpr(right) && right->type == arithexpr_e) {
        result->sym = right->sym;   // Reuse right operand's temporary
    } else {
        result->sym = newtemp();    // Create new temporary variable
    }
    
    // Generate the binary operation: result = left op right
    emit_if_reachable(op, result, left, right);
    return result;
}

/* Creates boolean comparison expressions with jump lists for short-circuit evaluation
   Used for ==, !=, <, <=, >, >= operations that produce boolean results */
expr* create_bool_comparison(iopcode op, expr* left, expr* right) {
    expr* result = newexpr(boolexpr_e);
    
    // Generate conditional jump: if (left op right) goto true_target
    unsigned int ifQuad = nextquadlabel();
    emit_if_reachable(op, nullptr, left, right);
    result->truelist = newlist(ifQuad);    // Jump here if comparison is true
    
    // Generate unconditional jump for false case: goto false_target
    unsigned int jumpQuad = nextquadlabel();
    emit_if_reachable(jump, nullptr, nullptr, (unsigned int)0);
    result->falselist = newlist(jumpQuad); // Jump here if comparison is false
    
    return result;
}

/* Converts any expression to boolean format for use in conditional contexts
   Used when expressions need to be evaluated as true/false in if/while statements */
expr* convert_to_bool_expr(expr* e) {
    if (!e) {
        return nullptr;
    }
    
    // If already a boolean expression, return as-is
    if (e->type == boolexpr_e) {
        return e;
    }
    
    // Convert to boolean by comparing with true: (expr == true)
    return create_bool_comparison(if_eq, e, newexpr_constbool(true));
}


/* Creates table member access expression: obj.field
   Used for property access like table.property or object.method */
expr* member_item(expr* lv, const std::string& name) {
    if (!lv) {
        return nullptr;
    }
    
    // Ensure the left-hand side is a proper table reference
    expr* table = emit_iftableitem(lv);
    
    // Create table item expression with string index
    expr* ti = newexpr(tableitem_e);
    ti->sym = table->sym;                      // Table symbol
    ti->index = newexpr_conststring(name);     // Property name as string index
    return ti;
}

/* Converts table item expressions to actual value retrieval
   Used to get the actual value from table[index] expressions */
expr* emit_iftableitem(expr* e) {
    if (!e) return nullptr;
    
    // If not a table item, return as-is (already a value)
    if (e->type != tableitem_e) {
        return e;
    }

    // Create temporary to store retrieved table value
    expr* result = newexpr(var_e);
    result->sym = newtemp();
    
    // Create table reference expression
    expr* table = newexpr(var_e);
    table->sym = e->sym;
    
    // Generate table element retrieval: result = table[index]
    emit(tablegetelem, result, table, e->index);
    
    return result;
}

/* Patches jump targets in quad instructions for control flow
   Used to fill in jump destinations after target addresses are known */
void backpatch(std::list<unsigned>& list, unsigned label) {
    // Define which opcodes are valid jump instructions
    static const std::set<iopcode> jump_ops = {
        jump, if_eq, if_noteq, if_less, if_lesseq, if_greater, if_greatereq
    };
    
    // Patch each quad in the list with the target label
    for (unsigned quad_index : list) {
        // Validate quad index is within bounds
        if (quad_index < 1 || quad_index > quads.size()) continue;
        
        // Convert from 1-based to 0-based indexing
        unsigned array_index = quad_index - 1;
        quad& q = quads[array_index];
        
        // Only patch actual jump instructions
        if (jump_ops.find(q.op) == jump_ops.end()) continue;
        
        // Preserve OR operation marker in high bit while setting new label
        bool is_or_marker = (q.label & 0x80000000) != 0;
        q.label = (label & 0x7FFFFFFF) | (is_or_marker ? 0x80000000 : 0);
    }
}

/* Simple wrapper for patching jump lists to target addresses
   Used for straightforward jump target patching */
void backpatch_jumps(std::list<unsigned>& jumps, unsigned target) {
    for (auto jump : jumps) {
        patchlabel(jump, target);  // Patch each individual jump
    }
}

/* Validates that expressions can be used as lvalues in increment/decrement operations
   Used to prevent operations like ++function_name or --library_function */
void validateLvalueForIncrementOrDecrement(expr* e) {
    if (!e || !e->sym) return;
    
    Symbol* entry = e->sym;
    // Check if trying to increment/decrement a function (not allowed)
    if (entry && (entry->type == USER_FUNCTION || entry->type == LIBRARY_FUNCTION)) {
        print_error("Error: Using " + std::string(entry->type == USER_FUNCTION ? "ProgramFunc" : "LibFunc") + 
                    " '" + entry->name + "' as an lvalue at line " + std::to_string(yylineno));
    }
}

/* Conditionally emits quad instructions only if code is reachable
   Used to avoid generating dead code after return statements or unreachable blocks */
void emit_if_reachable(iopcode op, expr* result, expr* arg1, expr* arg2) {
    if (current_block_reachable) {
        emit(op, result, arg1, arg2);
    } 
}

/* Conditionally emits quad instructions with labels only if code is reachable
   Overloaded version for instructions that include jump targets */
void emit_if_reachable(iopcode op, expr* result, expr* arg1, unsigned label) {
    if (current_block_reachable) {
        emit(op, result, arg1, label);
    }
}

/* Converts boolean expressions into actual true/false values stored in variables 
   Used when you need concrete boolean values rather than just jump lists */
expr* materialize_bool_expr(expr* condition, bool invert, 
    expr* second_condition, 
    bool is_materialized_temp,
    bool is_direct_assign) {
    
    expr* temp = nullptr;

    if (!is_direct_assign) {
        // Create temporary variable to hold the boolean result
        temp = newexpr(var_e);
        temp->sym = newtemp();

        // Generate code to assign true value
        unsigned int trueLabel = nextquadlabel();
        emit(assign, temp, newexpr_constbool(true), nullptr);

        // Jump over false assignment when true path is taken
        unsigned int jumpLabel = nextquadlabel();
        emit(jump, nullptr, nullptr, (unsigned int)0);

        // Generate code to assign false value
        unsigned int falseLabel = nextquadlabel();
        emit(assign, temp, newexpr_constbool(false), nullptr);

        if (second_condition == nullptr) {
            // Simple case: single condition to materialize
            if (invert) {
                // Inverted logic: true jumps go to false assignment, false jumps go to true
                backpatch(condition->truelist, falseLabel);
                backpatch(condition->falselist, trueLabel);
            } else {
                // Normal logic: true jumps go to true assignment, false jumps go to false
                backpatch(condition->truelist, trueLabel);
                backpatch(condition->falselist, falseLabel);
            }
        } else {
            // Complex case: two conditions to handle
            backpatch(condition->truelist, trueLabel);

            if (is_materialized_temp) {
                // Handle already materialized temporary variable
                unsigned int checkQuad = nextquadlabel();
                emit(if_eq, nullptr, second_condition, newexpr_constbool(true));
                unsigned int jumpFalseQuad = nextquadlabel();
                emit(jump, nullptr, nullptr, (unsigned int)0);

                patchlabel(checkQuad, trueLabel);
                patchlabel(jumpFalseQuad, falseLabel);
            } else {
                // Handle second condition's jump lists
                backpatch(second_condition->truelist, trueLabel);
                backpatch(second_condition->falselist, falseLabel);
            }
        }

        // Patch the jump after true assignment to continue execution
        unsigned int nextQuad = nextquadlabel();
        patchlabel(jumpLabel, nextQuad);
    }

    return temp;
}


/* Converts expressions into boolean format with true/false jump lists 
 Used for preparing operands in AND/OR operations */
expr* prepare_bool_operand(expr* e) {
    // If already a boolean expression with jump lists, use as-is
    if (e->type == boolexpr_e) {
        return e;
    }
    
    // Generate conditional jump: if (e == true) goto true_target
    unsigned int if_pos = nextquadlabel();
    emit(if_eq, nullptr, e, newexpr_constbool(true));
    
    // Generate unconditional jump for false case: goto false_target
    unsigned int jump_pos = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    // Create boolean expression with proper jump lists for short-circuit evaluation
    expr* new_bool = newexpr(boolexpr_e);
    new_bool->truelist = newlist(if_pos);    // Jump here if expression is true
    new_bool->falselist = newlist(jump_pos); // Jump here if expression is false
    return new_bool;
}


/* Handles function calls in boolean expressions with short-circuit evaluation 
 Used for cases like "a && func()" or "a || func()" */
expr* handle_bool_function(expr* func, expr* left_operand, unsigned int marker_pos, bool is_and) {
    Symbol* func_sym = func->sym;
    std::vector<quad> func_quads;
    bool found_func = false;
    unsigned int func_start_idx = 0;
    unsigned int func_end_idx = 0;
    int removed_quads = 0;
    
    // Search for existing function definition in quad list
    // Need to relocate function body for proper short-circuit evaluation
    for (unsigned i = 0; i < quads.size(); i++) {
        if (quads[i].op == funcstart && quads[i].result && quads[i].result->sym == func_sym) {
            func_start_idx = i;
            func_end_idx = i;
            
            // Find the matching funcend instruction
            while (func_end_idx < quads.size() && 
                  !(quads[func_end_idx].op == funcend && quads[func_end_idx].result && 
                    quads[func_end_idx].result->sym == func_sym)) {
                func_end_idx++;
            }
            
            // Extract function body quads for relocation
            if (func_end_idx < quads.size()) {
                for (unsigned j = func_start_idx; j <= func_end_idx; j++) {
                    func_quads.push_back(quads[j]);
                }
                
                // Remove function body from current position
                removed_quads = func_end_idx - func_start_idx + 1;
                quads.erase(quads.begin() + func_start_idx, quads.begin() + func_end_idx + 1);
                currQuad -= removed_quads;
                
                found_func = true;
                break;
            }
        }
    }
    
    current_block_reachable = true;
    
    // Re-emit function body at current position (after short-circuit check)
    if (found_func) {
        for (const auto& q : func_quads) {
            quads.push_back(q);
            currQuad++;
        }
    } else {
        // Function not found, emit minimal function wrapper
        emit(funcstart, lvalue_expr(func_sym), nullptr, nullptr);
        emit(funcend, lvalue_expr(func_sym), nullptr, nullptr);
    }
    
    // Generate boolean evaluation of function return value
    unsigned int func_check_pos = nextquadlabel();
    emit(if_eq, nullptr, func, newexpr_constbool(true));
    
    unsigned int func_jump_pos = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    // Code paths for true and false results
    unsigned int true_assign_pos = nextquadlabel();
    emit(assign, func, newexpr_constbool(true), nullptr);
    
    unsigned int after_true_pos = nextquadlabel();
    emit(jump, nullptr, nullptr, (unsigned int)0);
    
    unsigned int false_assign_pos = nextquadlabel();
    emit(assign, func, newexpr_constbool(false), nullptr);

    // Patch left operand jumps based on AND/OR operation
    if (is_and) {
        // AND: left_true -> evaluate_function, left_false -> result_false
        backpatch(left_operand->truelist, marker_pos);
        backpatch(left_operand->falselist, false_assign_pos);
    } else {
        // OR: left_true -> result_true, left_false -> evaluate_function
        backpatch(left_operand->truelist, true_assign_pos);
        backpatch(left_operand->falselist, marker_pos);
    }

    // Find and patch function result evaluation jumps
    for (unsigned i = 0; i < quads.size(); i++) {
        if (quads[i].op == if_eq && quads[i].arg1 && quads[i].arg1->sym && 
            istempname(quads[i].arg1->sym->name)) {
            
            unsigned if_eq_quad = i + 1;
            
            // Patch function result conditional jump
            if (if_eq_quad != true_assign_pos) {
                patchlabel(if_eq_quad, is_and ? false_assign_pos : true_assign_pos);
                // Patch following unconditional jump if present
                if (i+1 < quads.size() && quads[i+1].op == jump) {
                    patchlabel(i+2, marker_pos);
                }
                break;
            }
        }
    }
    
    // Handle pending jumps from complex boolean expressions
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
    
    // Final jump target patching
    patchlabel(func_check_pos, is_and ? marker_pos : true_assign_pos);
    patchlabel(func_jump_pos, false_assign_pos);
    
    // Patch jump after true assignment to continue execution
    unsigned int next_quad = nextquadlabel();
    patchlabel(after_true_pos, next_quad);
    
    return func;
}

/* Handles boolean AND/OR operations with short-circuit evaluation 
 Used for expressions like "a && b" or "a || b" */
expr* handle_bool_operands(expr* left_bool, expr* right_operand, unsigned int marker_pos, bool is_and) {
    expr* result = newexpr(boolexpr_e);
    
    if (right_operand->type == boolexpr_e) {
        // Both operands are boolean expressions with jump lists
        if (is_and) {
            // AND: left_true -> evaluate_right, result_true = right_true, result_false = left_false + right_false
            backpatch(left_bool->truelist, marker_pos);  // If left is true, evaluate right
            result->truelist = right_operand->truelist;   // Result is true only if right is true
            result->falselist = merge(left_bool->falselist, right_operand->falselist); // False if either is false
        } else {
            // OR: left_false -> evaluate_right, result_true = left_true + right_true, result_false = right_false
            backpatch(left_bool->falselist, marker_pos);  // If left is false, evaluate right
            
            // Merge true lists from both operands
            std::list<unsigned> temp_truelist = newlist(0);
            temp_truelist.pop_back();
            for (auto item : left_bool->truelist) {
                temp_truelist.push_back(item);
            }
            for (auto item : right_operand->truelist) {
                temp_truelist.push_back(item);
            }
            result->truelist = temp_truelist;           // True if either is true
            result->falselist = right_operand->falselist; // False only if right is false (left already checked)
        }
    } else {
        // Right operand is not a boolean expression, convert it
        if (is_and) {
            backpatch(left_bool->truelist, marker_pos);  // If left is true, evaluate right
        } else {
            backpatch(left_bool->falselist, marker_pos); // If left is false, evaluate right
        }
        
        // Generate boolean evaluation for right operand
        unsigned int if_quad = nextquadlabel();
        emit(if_eq, nullptr, right_operand, newexpr_constbool(true));
        
        unsigned int jump_quad = nextquadlabel();
        emit(jump, nullptr, nullptr, (unsigned int)0);
        
        // Set up result jump lists based on operation type
        if (is_and) {
            // AND: result is true only if right is true, false if left was false OR right is false
            result->truelist = newlist(if_quad);
            result->falselist = merge(left_bool->falselist, newlist(jump_quad));
        } else {
            // OR: result is true if left was true OR right is true, false only if right is false
            std::list<unsigned> temp_list = newlist(if_quad);
            std::list<unsigned> temp_truelist = newlist(0);
            temp_truelist.pop_back();
            
            // Merge left true list with right true jump
            for (auto item : left_bool->truelist) {
                temp_truelist.push_back(item);
            }
            for (auto item : temp_list) {
                temp_truelist.push_back(item);
            }
            
            result->truelist = temp_truelist;
            result->falselist = newlist(jump_quad);  // False only if right is false
        }
    }
    
    return result;
}

/* Converts any expression into a proper boolean condition for if/while statements 
   Used when expressions need to be evaluated as true/false */
expr* prepare_condition_expr(expr* condition) {
    // Handle complex boolean expressions with multiple jump targets
    if (condition->type == boolexpr_e && condition->truelist.size() > 1) {
        expr* temp;
        // Reuse existing temporary if available
        if (condition->sym && istempname(condition->sym->name)) {
            temp = newexpr(var_e);
            temp->sym = condition->sym;
        } else {
            // Materialize boolean expression into concrete true/false value
            temp = materialize_bool_expr(condition, false, nullptr, false, false);
        }
        // Create fresh boolean comparison for clean jump list management
        return create_bool_comparison(if_eq, temp, newexpr_constbool(true));
    }
    // Handle constant boolean values
    else if (condition->type == constbool_e) {
        return create_bool_comparison(if_eq, condition, newexpr_constbool(true));
    } 
    // Convert non-boolean expressions to boolean format
    else if (condition->type != boolexpr_e) {
        return convert_to_bool_expr(condition);
    }
    // Expression is already a proper boolean condition
    return condition;
}
 
extern Symbol* lookup(const std::string& name);
extern void insert(const std::string& name, int type, int line);
extern int function_depth;
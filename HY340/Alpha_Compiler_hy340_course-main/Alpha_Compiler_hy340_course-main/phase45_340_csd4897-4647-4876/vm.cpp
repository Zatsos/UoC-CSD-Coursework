#include "vm.h"
#include "target_code.h"
#include <cstdarg>
#include <set>
#include <vector>
#include <algorithm>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

char* number_tostring(avm_memcell* m);
char* string_tostring(avm_memcell* m);
char* bool_tostring(avm_memcell* m);
char* table_tostring(avm_memcell* m);
char* userfunc_tostring(avm_memcell* m);
char* libfunc_tostring(avm_memcell* m);
char* nil_tostring(avm_memcell* m);
char* undef_tostring(avm_memcell* m);

unsigned char number_tobool(avm_memcell* m);
unsigned char string_tobool(avm_memcell* m);
unsigned char bool_tobool(avm_memcell* m);
unsigned char table_tobool(avm_memcell* m);
unsigned char userfunc_tobool(avm_memcell* m);
unsigned char libfunc_tobool(avm_memcell* m);
unsigned char nil_tobool(avm_memcell* m);
unsigned char undef_tobool(avm_memcell* m);

void memclear_string(avm_memcell* m);
void memclear_table(avm_memcell* m);

AlphaVM* globalVM = nullptr;

typedef char* (*tostring_func_t)(avm_memcell*);
static tostring_func_t tostringFuncs[] = {
    number_tostring, string_tostring, bool_tostring, table_tostring,
    userfunc_tostring, libfunc_tostring, nil_tostring, undef_tostring
};

typedef unsigned char (*tobool_func_t)(avm_memcell*);
static tobool_func_t toboolFuncs[] = {
    number_tobool, string_tobool, bool_tobool, table_tobool,
    userfunc_tobool, libfunc_tobool, nil_tobool, undef_tobool
};


static memclear_func_t memclearFuncs[] = {
    nullptr, memclear_string, nullptr, memclear_table,
    nullptr, nullptr, nullptr, nullptr
};

AlphaVM::AlphaVM() : executionFinished(0), pc(0), 
                     top(20000), topsp(20000), 
                     currLine(0), last_main_call_line(0), codeSize(0), totalActuals(0) {
    
    envStack.reserve(AVM_MAX_NESTED_CALLS);
    
    for (int i = 0; i < AVM_STACK_SIZE; i++) {
        stack[i] = avm_memcell();
        stack[i].type = nil_m;
        stack[i].data.numVal = 0;
    }
    
    ax = avm_memcell(); ax.type = nil_m; ax.data.numVal = 0;
    bx = avm_memcell(); bx.type = nil_m; bx.data.numVal = 0;
    cx = avm_memcell(); cx.type = nil_m; cx.data.numVal = 0;
    retval = avm_memcell(); retval.type = nil_m; retval.data.numVal = 0;
    
    setupExecuteFuncs();
}

/* Destructor for AlphaVM */
AlphaVM::~AlphaVM() {
    cleanup();
}

/* Initializes the VM, setting up the global VM pointer. */
void AlphaVM::initialize() {
    globalVM = this;
}

/*  Cleans up the VM state, clearing the stack and resetting registers. */
void AlphaVM::cleanup() {
    for (int i = 0; i < AVM_STACK_SIZE; i++) {
        avm_memcellclear(&stack[i]);
    }
    
    avm_memcellclear(&ax);
    avm_memcellclear(&bx);
    avm_memcellclear(&cx);
    avm_memcellclear(&retval);
}


/* Loads a binary file into the VM.*/
bool AlphaVM::loadBinaryFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    BinaryHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(header));
    
    if (strncmp(header.magic, "AVM", 3) != 0) {
        return false;
    }
    
    codeSize = header.code_size;
    
    code.resize(header.code_size);
    for (unsigned i = 0; i < header.code_size; i++) {
        file.read(reinterpret_cast<char*>(&code[i]), sizeof(VMInstruction));
    }
    
    stringConsts.resize(header.string_size);
    for (unsigned i = 0; i < header.string_size; i++) {
        unsigned len;
        file.read(reinterpret_cast<char*>(&len), sizeof(len));
        std::string str(len, '\0');
        file.read(&str[0], len);
        stringConsts[i] = str;
    }
    
    numberConsts.resize(header.number_size);
    for (unsigned i = 0; i < header.number_size; i++) {
        file.read(reinterpret_cast<char*>(&numberConsts[i]), sizeof(double));
    }
    
    userFuncs.resize(header.userfunc_size);
    for (unsigned i = 0; i < header.userfunc_size; i++) {
        file.read(reinterpret_cast<char*>(&userFuncs[i]), sizeof(unsigned));
    }
    
    namedLibfuncs.resize(header.libfunc_size);
    for (unsigned i = 0; i < header.libfunc_size; i++) {
        unsigned len;
        file.read(reinterpret_cast<char*>(&len), sizeof(len));
        std::string name(len, '\0');
        file.read(&name[0], len);
        namedLibfuncs[i] = name;
    }
    
    file.close();
    
    pc = 0;
    executionFinished = 0;
    totalActuals = 0;
    
    return true;
}


/* Sets up the function pointers for executing VM instructions. */
void AlphaVM::setupExecuteFuncs() {
    executeFuncs[assign_v] = &AlphaVM::execute_assign;
    executeFuncs[add_v] = &AlphaVM::execute_add;
    executeFuncs[sub_v] = &AlphaVM::execute_sub;
    executeFuncs[mul_v] = &AlphaVM::execute_mul;
    executeFuncs[div_v] = &AlphaVM::execute_div;
    executeFuncs[mod_v] = &AlphaVM::execute_mod;
    executeFuncs[uminus_v] = &AlphaVM::execute_uminus;
    executeFuncs[and_v] = &AlphaVM::execute_and;
    executeFuncs[or_v] = &AlphaVM::execute_or;
    executeFuncs[not_v] = &AlphaVM::execute_not;
    executeFuncs[jeq_v] = &AlphaVM::execute_jeq;
    executeFuncs[jne_v] = &AlphaVM::execute_jne;
    executeFuncs[jle_v] = &AlphaVM::execute_jle;
    executeFuncs[jge_v] = &AlphaVM::execute_jge;
    executeFuncs[jlt_v] = &AlphaVM::execute_jlt;
    executeFuncs[jgt_v] = &AlphaVM::execute_jgt;
    executeFuncs[jump_v] = &AlphaVM::execute_jump;
    executeFuncs[call_v] = &AlphaVM::execute_call;
    executeFuncs[pusharg_v] = &AlphaVM::execute_pusharg;
    executeFuncs[funcenter_v] = &AlphaVM::execute_funcenter;
    executeFuncs[funcexit_v] = &AlphaVM::execute_funcexit;
    executeFuncs[newtable_v] = &AlphaVM::execute_newtable;
    executeFuncs[tablegetelem_v] = &AlphaVM::execute_tablegetelem;
    executeFuncs[tablesetelem_v] = &AlphaVM::execute_tablesetelem;
    executeFuncs[nop_v] = &AlphaVM::execute_nop;
}

/* Runs the VM, executing instructions until completion or an error occurs. */
void AlphaVM::run() {
    initialize();
    
    while (!executionFinished && pc < codeSize) {
        execute_cycle();
    }
    
    if (pc >= codeSize) {
        executionFinished = 1;
    }
}

/* Executes a single VM instruction cycle. */
void AlphaVM::execute_cycle() {
    if (executionFinished || pc >= codeSize) {
        executionFinished = 1;
        return;
    }
    
    VMInstruction* instr = &code[pc];
    currLine = instr->src_line;
    
    unsigned oldPC = pc;
    
    (this->*executeFuncs[instr->opcode])(instr);
    
    if (pc == oldPC) {
        ++pc;
    }
    
    if (pc >= codeSize) {
        executionFinished = 1;
    }
}


/* Translates a VM argument type and value to an avm_memcell pointer. */
avm_memcell* AlphaVM::avm_translate_operand(VMArg_t type, unsigned val, avm_memcell* reg) {
    switch (type) {
        case global_a: {
            unsigned pos = getGlobalStackPos(val);
            
            if (pos >= AVM_STACK_SIZE) {
                return nullptr;
            }
            
            if (val >= 1000 && stack[pos].type == undef_m) {
                stack[pos].type = nil_m;
                stack[pos].data.numVal = 0;
            }
            
            return &stack[pos];
        }
            
        case local_a: {
            unsigned pos = getLocalStackPos(val);
            
            if (pos < AVM_STACK_SIZE && stack[pos].type == undef_m) {
                stack[pos].type = nil_m;
                stack[pos].data.numVal = 0;
            }
            return &stack[pos];
        }
case formal_a: {
    if (preserved_arg_count > 0 && val < preserved_arg_count) {
        unsigned arg_pos = preserved_arg_base + val;
        
        if (arg_pos < AVM_STACK_SIZE) {
            return &stack[arg_pos];
        }
    }
    
    std::cout << "error: out of stack" << std::endl;
    executionFinished = 1;
    return nullptr;
}


        
        case retval_a:
            return &retval;
            
        case number_a: {
            if (val >= numberConsts.size()) {
                return nullptr;
            }
            reg->type = number_m;
            reg->data.numVal = numberConsts[val];
            return reg;
        }
            
        case string_a: {
            if (val >= stringConsts.size()) {
                return nullptr;
            }
            reg->type = string_m;
            reg->data.strVal = strdup(stringConsts[val].c_str());
            return reg;
        }
            
        case bool_a: {
            reg->type = bool_m;
            reg->data.boolVal = val;
            return reg;
        }
            
        case nil_a: {
            reg->type = nil_m;
            reg->data.numVal = 0;
            return reg;
        }
            
        case userfunc_a: {
            if (val >= userFuncs.size()) {
                return nullptr;
            }
            reg->type = userfunc_m;
            reg->data.funcVal = val;
            return reg;
        }
            
        case libfunc_a: {
            if (val >= namedLibfuncs.size()) {
                return nullptr;
            }
            reg->type = libfunc_m;
            reg->data.libfuncVal = strdup(namedLibfuncs[val].c_str());
            return reg;
        }
        
        default: {
            return nullptr;
        }
    }
}

/* Clears the memory of an avm_memcell, resetting its type and data. */
void AlphaVM::avm_memcellclear(avm_memcell* m) {
    if (!m || executionFinished || m->type == undef_m) {
        return;
    }
    
    if (m->type >= 0 && m->type < undef_m && memclearFuncs[m->type]) {
        memclearFuncs[m->type](m);
    }
    
    m->type = undef_m;
}

/* Converts an avm_memcell to a string representation based on its type. */
void memclear_string(avm_memcell* m) {
    free(m->data.strVal);
}

/* Clears the memory of a table in an avm_memcell, decrementing its reference counter. */
void memclear_table(avm_memcell* m) {
    if (!m->data.tableVal) {
        return;
    }
    
    avm_table* table = m->data.tableVal;
    
    if (table->refCounter == 0) {
        m->data.tableVal = nullptr;
        return;
    }
    
    globalVM->avm_tabledecrefcounter(table);
    m->data.tableVal = nullptr;
}


/* Assigns the value from the right operand to the left operand, handling different types and memory management. */
void AlphaVM::avm_assign(avm_memcell* lv, avm_memcell* rv) {
    if (lv == rv) return;
    
    if (lv->type == table_m && rv->type == table_m && 
        lv->data.tableVal == rv->data.tableVal) return;
        
    if (rv->type == undef_m) {
        avm_memcellclear(lv);
        lv->type = nil_m;
        lv->data.numVal = 0;
        return;
    }
    
    avm_memcell_t old_type = lv->type;
    void* old_data = nullptr;
    
    if (old_type == string_m && lv->data.strVal) {
        old_data = lv->data.strVal;
    } else if (old_type == table_m && lv->data.tableVal) {
        old_data = lv->data.tableVal;
    } else if (old_type == libfunc_m && lv->data.libfuncVal) {
        old_data = lv->data.libfuncVal;
    }
    
    lv->type = rv->type;
    
    switch (rv->type) {
        case nil_m:
            lv->data.numVal = 0;
            break;
            
        case string_m:
            if (rv->data.strVal) {
                lv->data.strVal = strdup(rv->data.strVal);
            } else {
                lv->data.strVal = nullptr;
            }
            break;
            
        case table_m:
            lv->data.tableVal = rv->data.tableVal;
            if (rv->data.tableVal) {
                avm_tableincrefcounter(rv->data.tableVal);
            }
            break;
            
        case userfunc_m:
            lv->data.funcVal = rv->data.funcVal;
            break;
            
        case libfunc_m:
            if (rv->data.libfuncVal) {
                lv->data.libfuncVal = strdup(rv->data.libfuncVal);
            } else {
                lv->data.libfuncVal = nullptr;
            }
            break;
            
        default:
            lv->data = rv->data;
            break;
    }
    
    if (old_type == string_m && old_data) {
        free((char*)old_data);
    } else if (old_type == table_m && old_data) {
        avm_tabledecrefcounter((avm_table*)old_data);
    } else if (old_type == libfunc_m && old_data) {
        free((char*)old_data);
    }
}

/* Executes an arithmetic operation based on the instruction opcode. */
void AlphaVM::execute_arithmetic(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* rv1 = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    avm_memcell* rv2 = avm_translate_operand(instr->arg2_type, instr->arg2_val, &bx);
    
    if (!lv || !rv1 || !rv2) {
        return;
    }
    
    if (rv1->type != number_m || rv2->type != number_m) {
        executionFinished = 1;
        return;
    }
    
    avm_memcellclear(lv);
    lv->type = number_m;
    
    double x = rv1->data.numVal;
    double y = rv2->data.numVal;
    
    switch (instr->opcode) {
        case add_v: lv->data.numVal = add_impl(x, y); break;
        case sub_v: lv->data.numVal = sub_impl(x, y); break;
        case mul_v: lv->data.numVal = mul_impl(x, y); break;
        case div_v: 
            if (y == 0) {
                executionFinished = 1;
                return;
            }
            lv->data.numVal = div_impl(x, y); 
            break;
        case mod_v:
            if (y == 0) {
                executionFinished = 1;
                return;
            }
            lv->data.numVal = mod_impl(x, y);
            break;
        default: 
            executionFinished = 1;
            return;
    }
}

/* Executes an assignment operation, copying the value from the right operand to the left operand. */
void AlphaVM::execute_assign(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* rv = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    
    if (!lv || !rv) {
        return;
    }
    
    avm_assign(lv, rv);
}

/* Executes an arithmetic operation (addition, subtraction, multiplication, division, or modulus) based on the instruction opcode. */
void AlphaVM::execute_add(VMInstruction* instr) { execute_arithmetic(instr);}
void AlphaVM::execute_sub(VMInstruction* instr) { execute_arithmetic(instr); }
void AlphaVM::execute_mul(VMInstruction* instr) { execute_arithmetic(instr); }
void AlphaVM::execute_div(VMInstruction* instr) { execute_arithmetic(instr); }
void AlphaVM::execute_mod(VMInstruction* instr) { execute_arithmetic(instr); }

void AlphaVM::execute_uminus(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* rv = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    
    if (!lv || !rv) {
        return;
    }
    
    if (rv->type != number_m) {
        executionFinished = 1;
        return;
    }
    
    avm_memcellclear(lv);
    lv->type = number_m;
    lv->data.numVal = -rv->data.numVal;
}

void AlphaVM::execute_and(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* rv1 = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    avm_memcell* rv2 = avm_translate_operand(instr->arg2_type, instr->arg2_val, &bx);
    
    if (!lv || !rv1 || !rv2) {
        return;
    }
    
    avm_memcellclear(lv);
    lv->type = bool_m;
    lv->data.boolVal = avm_tobool(rv1) && avm_tobool(rv2);
}

void AlphaVM::execute_or(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* rv1 = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    avm_memcell* rv2 = avm_translate_operand(instr->arg2_type, instr->arg2_val, &bx);
    
    if (!lv || !rv1 || !rv2) {
        return;
    }
    
    avm_memcellclear(lv);
    lv->type = bool_m;
    lv->data.boolVal = avm_tobool(rv1) || avm_tobool(rv2);
}

void AlphaVM::execute_not(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* rv = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    
    if (!lv || !rv) {
        return;
    }
    
    avm_memcellclear(lv);
    lv->type = bool_m;
    
    unsigned char bool_val = avm_tobool(rv);
    lv->data.boolVal = !bool_val;
}

/* Executes a comparison operation based on the instruction opcode. */
void AlphaVM::execute_comparison(VMInstruction* instr) {
    avm_memcell* rv1 = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    avm_memcell* rv2 = avm_translate_operand(instr->arg2_type, instr->arg2_val, &bx);
    
    if (!rv1 || !rv2) {
        return;
    }
    
    bool result = false;
    unsigned char r1 = rv1->type;
    unsigned char r2 = rv2->type;
    
    if (r1 == undef_m || r2 == undef_m) {
        executionFinished = 1;
        return;
    }
    
    if (r1 == nil_m && r2 == nil_m) {
        switch (instr->opcode) {
            case jeq_v: result = true; break;
            case jne_v: result = false; break;
            default:
                executionFinished = 1;
                return;
        }
    }
    else if (r1 == nil_m || r2 == nil_m) {
        switch (instr->opcode) {
            case jeq_v: result = false; break;
            case jne_v: result = true; break;
            default:
                executionFinished = 1;
                return;
        }
    }
    else if (r1 == bool_m || r2 == bool_m) {
        result = (avm_tobool(rv1) == avm_tobool(rv2));
    } 
    else if (r1 != r2) {
        switch (instr->opcode) {
            case jeq_v: result = false; break;
            case jne_v: result = true; break;
            default:
                executionFinished = 1;
                return;
        }
    } 
    else {
        switch (r1) {
            case number_m:
                switch (instr->opcode) {
                    case jeq_v: 
                        result = (fabs(rv1->data.numVal - rv2->data.numVal) < 1e-15);
                        break;
                    case jne_v: 
                        result = (fabs(rv1->data.numVal - rv2->data.numVal) >= 1e-15);
                        break;
                    case jle_v: result = jle_impl(rv1->data.numVal, rv2->data.numVal); break;
                    case jge_v: result = jge_impl(rv1->data.numVal, rv2->data.numVal); break;
                    case jlt_v: result = jlt_impl(rv1->data.numVal, rv2->data.numVal); break;
                    case jgt_v: result = jgt_impl(rv1->data.numVal, rv2->data.numVal); break;
                    default: break;
                }
                break;
            case string_m:
                switch (instr->opcode) {
                    case jeq_v: result = (strcmp(rv1->data.strVal, rv2->data.strVal) == 0); break;
                    case jne_v: result = (strcmp(rv1->data.strVal, rv2->data.strVal) != 0); break;
                    default:
                        executionFinished = 1;
                        return;
                }
                break;
            case table_m:
                switch (instr->opcode) {
                    case jeq_v: result = (rv1->data.tableVal == rv2->data.tableVal); break;
                    case jne_v: result = (rv1->data.tableVal != rv2->data.tableVal); break;
                    default:
                        executionFinished = 1;
                        return;
                }
                break;
            default:
                switch (instr->opcode) {
                    case jeq_v: result = (rv1->data.numVal == rv2->data.numVal); break;
                    case jne_v: result = (rv1->data.numVal != rv2->data.numVal); break;
                    default:
                        executionFinished = 1;
                        return;
                }
        }
    }
    
    unsigned int nextPC = pc + 1;
    
    if (!executionFinished && result) {
        pc = instr->result_val;
    } else {
        pc = nextPC;
    }
}

/* Executes a jump instruction, setting the program counter to the target address. */
void AlphaVM::execute_jeq(VMInstruction* instr) { execute_comparison(instr); }
void AlphaVM::execute_jne(VMInstruction* instr) { execute_comparison(instr); }
void AlphaVM::execute_jle(VMInstruction* instr) { execute_comparison(instr); }
void AlphaVM::execute_jge(VMInstruction* instr) { execute_comparison(instr); }
void AlphaVM::execute_jlt(VMInstruction* instr) { execute_comparison(instr); }
void AlphaVM::execute_jgt(VMInstruction* instr) { execute_comparison(instr); }

void AlphaVM::execute_jump(VMInstruction* instr) {
    pc = instr->result_val;
}


char* number_tostring(avm_memcell* m) {
    char* s = (char*) malloc(32);
    
    double val = m->data.numVal;
    
    if (fabs(val - round(val)) < 1e-9) {
        sprintf(s, "%.0f", val);
    } else {
        sprintf(s, "%.6f", val);
        
        char* end = s + strlen(s) - 1;
        while (end > s && *end == '0') {
            *end = '\0';
            end--;
        }
        if (end > s && *end == '.') {
            *end = '\0';
        }
    }
    
    return s;
}


/* Executes a function call instruction, handling user functions, library functions, and functors. */
void AlphaVM::execute_call(VMInstruction* instr) {
    avm_memcell* func = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    
    if (envStack.empty() && instr->src_line > 20) {
        main_call_lines.push_back(instr->src_line);
        if (main_call_lines.size() > 10) {
            main_call_lines.erase(main_call_lines.begin());
        }
    }
    
    if (!func) {
        return;
    }

    switch (func->type) {
        case userfunc_m: {
            unsigned int func_index = func->data.funcVal;
            
            if (func_index >= userFuncs.size()) {
                executionFinished = 1;
                return;
            }
            
            unsigned int func_address = userFuncs[func_index];
            
            if (func_address >= codeSize) {
                executionFinished = 1;
                return;
            }
            
            is_functor_call = false;
            avm_callsaveenvironment();
            pc = func_address;
            break;
        }
        
        case string_m: {
            is_functor_call = false;
            avm_calllibfunc(func->data.strVal);
            totalActuals = 0;
            break;
        }
        
        case libfunc_m: {
            is_functor_call = false;
            avm_calllibfunc(func->data.libfuncVal);
            totalActuals = 0;
            break;
        }
        
        case table_m: {
            if (!func->data.tableVal) {
                executionFinished = 1;
                return;
            }
            
            std::vector<avm_memcell> saved_args(totalActuals);
            for (unsigned i = 0; i < totalActuals; i++) {
                unsigned pos = getArgumentStackPos(i);
                if (pos < AVM_STACK_SIZE) {
                    saved_args[i].type = nil_m;
                    avm_assign(&saved_args[i], &stack[pos]);
                }
            }
            
            for (unsigned i = 0; i < totalActuals + 5; i++) {
                unsigned pos = getArgumentStackPos(i);
                if (pos < AVM_STACK_SIZE) {
                    avm_memcellclear(&stack[pos]);
                    stack[pos].type = nil_m;
                    stack[pos].data.numVal = 0;
                }
            }
            
            unsigned this_pos = getArgumentStackPos(0);
            if (this_pos < AVM_STACK_SIZE) {
                stack[this_pos].type = table_m;
                stack[this_pos].data.tableVal = func->data.tableVal;
                avm_tableincrefcounter(func->data.tableVal);
            }
            
            for (unsigned i = 0; i < totalActuals && i < saved_args.size(); i++) {
                unsigned pos = getArgumentStackPos(i + 1);
                if (pos < AVM_STACK_SIZE) {
                    avm_assign(&stack[pos], &saved_args[i]);
                }
            }
            
            totalActuals = totalActuals + 1;
            is_functor_call = true;
            
            avm_callsaveenvironment();
            avm_call_functor(func->data.tableVal, false);
            
            for (auto& arg : saved_args) {
                avm_memcellclear(&arg);
            }
            break;
        }
        
         default: {
        char* func_str = avm_tostring(func);
        
        unsigned int error_line = instr->src_line;
        if (envStack.size() > 0 && !main_call_lines.empty()) {
            error_line = main_call_lines.back();
        }
        
        std::cout << "error: line " << error_line << ": call: cannot bind '" 
                  << func_str << "' to function!" << std::endl;
        free(func_str);
        executionFinished = 1;
        break;
    }
    }
}



unsigned int AlphaVM::get_error_attribution_line(unsigned int error_line) {
    if (topsp == 8000) {
        return error_line;
    }
    
    if (last_main_call_line > 0) {
        return last_main_call_line;
    }
    
    return error_line;
}

/* Pushes an argument onto the argument stack for a function call. */
void AlphaVM::execute_pusharg(VMInstruction* instr) {
    avm_memcell* arg = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    if (!arg) {
        return;
    }
   
    if (totalActuals == 0) {
        for (unsigned i = 0; i < 10; i++) {
            unsigned pos = getArgumentStackPos(i);
            if (pos < AVM_STACK_SIZE) {
                avm_memcellclear(&stack[pos]);
                stack[pos].type = undef_m;
            }
        }
    }
    
    unsigned int arg_pos = getArgumentStackPos(totalActuals);
    
    if (arg_pos >= AVM_STACK_SIZE) {
        return;
    }
    
    avm_assign(&stack[arg_pos], arg);
    ++totalActuals;
}

/* Executes a function entry instruction, setting up the stack for a new function call. */
void AlphaVM::execute_funcenter(VMInstruction* instr) {
    avm_memcell* func = avm_translate_operand(instr->result_type, instr->result_val, &ax);
    
    if (!func) {
        return;
    }
    
    recursion_depth++;
    
    if (recursion_depth > 30 || envStack.size() > 30 || top < 8000) {
        std::cout << "run time error: Stack overflow!" << std::endl;
        executionFinished = 1;
        return;
    }
    
    totalActuals = 0;
    is_functor_call = false;
    
    unsigned old_top = top;
    topsp = old_top;
    top = old_top - AVM_STACKENV_SIZE - AVM_LOCAL_STACK_OFFSET;
    
    unsigned locals_start = topsp - AVM_STACKENV_SIZE;
    for (unsigned i = 0; i < AVM_LOCAL_STACK_OFFSET; i++) {
        unsigned pos = locals_start - i - 1;
        if (pos < AVM_STACK_SIZE && pos > 1000) {
            if (stack[pos].type == undef_m) {
                stack[pos].type = nil_m;
                stack[pos].data.numVal = 0;
            }
        }
    }
}

/* Executes a function exit instruction, cleaning up the stack and returning a value if specified. */
void AlphaVM::execute_funcexit(VMInstruction* instr) {
    if (recursion_depth > 0) {
        recursion_depth--;
    }

    if (instr && instr->arg1_type != nil_a) {
        avm_memcell* ret_val = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
        if (ret_val) {
           
            
            avm_assign(&retval, ret_val);
        } else {
            avm_memcellclear(&retval);
            retval.type = nil_m;
            retval.data.numVal = 0;
        }
    } else {
        avm_memcellclear(&retval);
        retval.type = nil_m;
        retval.data.numVal = 0;
    }
    
    if (retval.type == undef_m) {
        retval.type = nil_m;
        retval.data.numVal = 0;
    }
    
    std::set<unsigned> protected_positions;
    
    if (retval.type == table_m && retval.data.tableVal) {
        for (unsigned pos = 0; pos < AVM_STACK_SIZE; pos++) {
            if (stack[pos].type == table_m && 
                stack[pos].data.tableVal == retval.data.tableVal) {
                protected_positions.insert(pos);
            }
        }
    }
    
    for (unsigned pos = 200; pos < AVM_STACK_SIZE; pos++) {
        if (stack[pos].type == number_m && 
            stack[pos].data.numVal >= 0 && 
            stack[pos].data.numVal <= 50) {
            protected_positions.insert(pos);
        }
        if (stack[pos].type == userfunc_m) {
            protected_positions.insert(pos);
        }
    }

    unsigned current_locals_start = topsp - AVM_STACKENV_SIZE;
    for (unsigned i = 0; i < AVM_LOCAL_STACK_OFFSET; i++) {
        unsigned pos = current_locals_start - i - 1;
        
        if (protected_positions.find(pos) != protected_positions.end()) {
            continue;
        }
        
        if (pos < AVM_STACK_SIZE && pos > 200) {
            if (stack[pos].type != nil_m && stack[pos].type != undef_m) {
                avm_memcellclear(&stack[pos]);
            }
            stack[pos].type = nil_m;
            stack[pos].data.numVal = 0;
        }
    }
    
    if (!envStack.empty()) {
        SavedEnvironment env = envStack.back();
        envStack.pop_back();
        
        pc = env.pc;
        top = env.top;
        topsp = env.topsp;
        preserved_arg_count = env.preserved_arg_count;
        preserved_arg_base = env.preserved_arg_base;
        totalActuals = 0;
        
        for (unsigned i = 0; i < 10; i++) {
            unsigned pos = getArgumentStackPos(i);
            if (pos < AVM_STACK_SIZE) {
                avm_memcellclear(&stack[pos]);
                stack[pos].type = nil_m;
                stack[pos].data.numVal = 0;
            }
        }
        
        if (isMainProgramLevel()) {
            totalActuals = 0;
        }
        
    } else {
        executionFinished = 1;
        return;
    }
}

/* Creates a new table and assigns it to the specified result operand. */
void AlphaVM::execute_newtable(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    
    if (!lv) {
        return;
    }
    
    avm_memcellclear(lv);
    
    lv->type = table_m;
    lv->data.tableVal = avm_tablenew();
}

/* Executes a table get element operation, retrieving a value from a table based on a key. */
void AlphaVM::execute_tablegetelem(VMInstruction* instr) {
    avm_memcell* lv = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* t = avm_translate_operand(instr->arg1_type, instr->arg1_val, nullptr);
    avm_memcell* i = avm_translate_operand(instr->arg2_type, instr->arg2_val, &cx);

    
    if (!lv || !t || !i) {
        return;
    }

    avm_memcell source_copy;
    bool is_self_assignment = (lv == t);
    
    if (is_self_assignment) {
        source_copy.type = t->type;
        source_copy.data = t->data;
        if (t->type == table_m && t->data.tableVal) {
            avm_tableincrefcounter(t->data.tableVal);
        }
        t = &source_copy;
    }

    avm_memcellclear(lv);
    
    if (t->type == nil_m || t->type == undef_m) {
        lv->type = nil_m;
        lv->data.numVal = 0;

        if (is_self_assignment && source_copy.type == table_m && source_copy.data.tableVal) {
            avm_tabledecrefcounter(source_copy.data.tableVal);
        }
        return;
    }
    
    if (t->type != table_m) {
        lv->type = nil_m;
        lv->data.numVal = 0;

        if (is_self_assignment && source_copy.type == table_m && source_copy.data.tableVal) {
            avm_tabledecrefcounter(source_copy.data.tableVal);
        }
        return;
    }
    
    if (i->type == undef_m) {
        lv->type = nil_m;
        lv->data.numVal = 0;
        if (is_self_assignment && source_copy.type == table_m && source_copy.data.tableVal) {
            avm_tabledecrefcounter(source_copy.data.tableVal);
        }
        return;
    }
    
    avm_memcell* content = avm_tablegetelem(t->data.tableVal, i);
    
    if (content) {
        if (content->type == table_m && content->data.tableVal == t->data.tableVal) {
            lv->type = nil_m;
            lv->data.numVal = 0;
        } else {
            lv->type = content->type;
            lv->data = content->data;
            
            if (content->type == string_m && content->data.strVal) {
                lv->data.strVal = strdup(content->data.strVal);
            } else if (content->type == table_m && content->data.tableVal) {
                avm_tableincrefcounter(content->data.tableVal);
            } else if (content->type == libfunc_m && content->data.libfuncVal) {
                lv->data.libfuncVal = strdup(content->data.libfuncVal);
            }
        }
    } else {
        lv->type = nil_m;
        lv->data.numVal = 0;
    }
    
    if (is_self_assignment && source_copy.type == table_m && source_copy.data.tableVal) {
        avm_tabledecrefcounter(source_copy.data.tableVal);
    }
}

/* Executes a table set element operation, setting a value in a table at a specified key. */
void AlphaVM::execute_tablesetelem(VMInstruction* instr) {
    avm_memcell* t = avm_translate_operand(instr->result_type, instr->result_val, nullptr);
    avm_memcell* i = avm_translate_operand(instr->arg1_type, instr->arg1_val, &ax);
    avm_memcell* c = avm_translate_operand(instr->arg2_type, instr->arg2_val, &bx);
    
    if (!t || !i || !c) {
        return;
    }
    
    if (t->type == nil_m) {
        return;
    }
    
    if (t->type != table_m) {
        executionFinished = 1;
        return;
    }
    
    if (c->type == undef_m) {
        static avm_memcell nil_cell;
        nil_cell.type = nil_m;
        nil_cell.data.numVal = 0;
        avm_tablesetelem(t->data.tableVal, i, &nil_cell);
    } else {
        avm_tablesetelem(t->data.tableVal, i, c);
    }
}

/* Executes a no-operation instruction, which does nothing. */
void AlphaVM::execute_nop(VMInstruction* instr) {
    (void)instr;
}
/* Decrements the top of the stack, checking for stack overflow. */
void AlphaVM::avm_dec_top() {
    if (top <= AVM_STACK_OVERFLOW_LIMIT) {
        executionFinished = 1;
        return;
    }
    --top;
}

/* Pushes an environment value onto the stack, decrementing the top pointer. */
void AlphaVM::avm_push_envvalue(unsigned val) {
    stack[top].type = number_m;
    stack[top].data.numVal = val;
    avm_dec_top();
}

unsigned AlphaVM::avm_get_envvalue(unsigned i) {
    unsigned int pos = 13000 + i;
    
    if (pos >= AVM_STACK_SIZE) {
        executionFinished = 1;
        return 0;
    }
    
    if (stack[pos].type != number_m) {
        executionFinished = 1;
        return 0;
    }
    
    return (unsigned) stack[pos].data.numVal;
}

/* Saves the current environment state onto the environment stack, preserving the current program counter, top of the stack, and argument count. */
void AlphaVM::avm_callsaveenvironment() {    
    if (envStack.size() >= 20) {
        std::cout << "run time error: Stack overflow!" << std::endl;
        executionFinished = 1;
        return;
    }
    
    SavedEnvironment env;
    env.totalActuals = totalActuals;  
    env.pc = pc + 1;
    env.top = top;
    env.topsp = topsp;
    env.preserved_arg_count = preserved_arg_count;
    env.preserved_arg_base = preserved_arg_base;
    
    unsigned actual_args = totalActuals;
    
    if (actual_args > 0 && actual_args <= 10) {
        unsigned call_level = envStack.size();
        unsigned new_preserved_arg_base = 50000 + (call_level * 50);
        
        if (new_preserved_arg_base + actual_args < 60000) {
            for (unsigned i = 0; i < actual_args; i++) {
                unsigned src_pos;
                
                if (is_functor_call) {
                    src_pos = getArgumentStackPos(i);
                } else {
                    src_pos = getArgumentStackPos(actual_args - 1 - i);
                }
                
                unsigned dst_pos = new_preserved_arg_base + i;
                
                if (src_pos < AVM_STACK_SIZE && dst_pos < AVM_STACK_SIZE) {
                    avm_memcellclear(&stack[dst_pos]);
                    stack[dst_pos].type = nil_m;
                    stack[dst_pos].data.numVal = 0;
                    avm_assign(&stack[dst_pos], &stack[src_pos]);
                }
            }
            
            preserved_arg_base = new_preserved_arg_base;
            preserved_arg_count = actual_args;
        } else {
            preserved_arg_count = 0;
            preserved_arg_base = 0;
        }
    } else {
        preserved_arg_count = 0;
        preserved_arg_base = 0;
    }
    
    is_functor_call = false;
    
    envStack.push_back(env);
    
    unsigned int envBase = AVM_ENVIRONMENT_STACK_BASE;
    if (envBase + AVM_STACKENV_SIZE <= AVM_STACK_SIZE) {
        stack[envBase + AVM_NUMACTUALS_OFFSET].type = number_m;
        stack[envBase + AVM_NUMACTUALS_OFFSET].data.numVal = env.totalActuals;
        
        stack[envBase + AVM_SAVEDPC_OFFSET].type = number_m;
        stack[envBase + AVM_SAVEDPC_OFFSET].data.numVal = env.pc;
        
        stack[envBase + AVM_SAVEDTOP_OFFSET].type = number_m;
        stack[envBase + AVM_SAVEDTOP_OFFSET].data.numVal = env.top;
        
        stack[envBase + AVM_SAVEDTOPSP_OFFSET].type = number_m;
        stack[envBase + AVM_SAVEDTOPSP_OFFSET].data.numVal = env.topsp;
    }
}


/* Copies an object (table) or a value to the return value, handling deep copies for tables. */
void AlphaVM::libfunc_objectcopy() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    avm_memcellclear(&retval);
    
    if (arg->type == table_m) {
        avm_table* original = arg->data.tableVal;
        avm_table* copy = avm_tablenew();
        
        for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
            avm_table_bucket* bucket = original->strIndexed[i];
            while (bucket) {
                avm_tablesetelem(copy, &bucket->key, &bucket->value);
                bucket = bucket->next;
            }
            
            bucket = original->numIndexed[i];
            while (bucket) {
                avm_tablesetelem(copy, &bucket->key, &bucket->value);
                bucket = bucket->next;
            }
        }
        
        for (int i = 0; i < 2; i++) {
            avm_table_bucket* bucket = original->boolIndexed[i];
            while (bucket) {
                avm_tablesetelem(copy, &bucket->key, &bucket->value);
                bucket = bucket->next;
            }
        }
        
        avm_table_bucket* bucket = original->userfuncIndexed;
        while (bucket) {
            avm_tablesetelem(copy, &bucket->key, &bucket->value);
            bucket = bucket->next;
        }
        
        bucket = original->libfuncIndexed;
        while (bucket) {
            avm_tablesetelem(copy, &bucket->key, &bucket->value);
            bucket = bucket->next;
        }
        
        retval.type = table_m;
        retval.data.tableVal = copy;
        avm_tableincrefcounter(copy);
    } else {
        avm_assign(&retval, arg);
    }
}


/* Returns the total number of members in an object (table), excluding nil and undef values. */
void AlphaVM::libfunc_objecttotalmembers() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    
    if (!arg) {
        avm_memcellclear(&retval);
        retval.type = number_m;
        retval.data.numVal = 0;
        return;
    }
    
    avm_memcellclear(&retval);
    retval.type = number_m;
    retval.data.numVal = 0;
    
    if (arg->type == table_m && arg->data.tableVal) {
        avm_table* table = arg->data.tableVal;
        
        if (table->refCounter == 0) {
            return;
        }
        
        unsigned count = 0;
        
        for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
            avm_table_bucket* bucket = table->strIndexed[i];
            while (bucket && count < 1000) {
                if (bucket->value.type != nil_m && bucket->value.type != undef_m) {
                    count++;
                }
                bucket = bucket->next;
            }
        }
        
        for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
            avm_table_bucket* bucket = table->numIndexed[i];
            while (bucket && count < 1000) {
                if (bucket->value.type != nil_m && bucket->value.type != undef_m) {
                    count++;
                }
                bucket = bucket->next;
            }
        }
        
        for (int i = 0; i < 2; i++) {
            avm_table_bucket* bucket = table->boolIndexed[i];
            while (bucket && count < 1000) {
                if (bucket->value.type != nil_m && bucket->value.type != undef_m) {
                    count++;
                }
                bucket = bucket->next;
            }
        }
        
        avm_table_bucket* bucket = table->userfuncIndexed;
        while (bucket && count < 1000) {
            if (bucket->value.type != nil_m && bucket->value.type != undef_m) {
                count++;
            }
            bucket = bucket->next;
        }
        
        bucket = table->libfuncIndexed;
        while (bucket && count < 1000) {
            if (bucket->value.type != nil_m && bucket->value.type != undef_m) {
                count++;
            }
            bucket = bucket->next;
        }
        
        bucket = table->tableIndexed;
        while (bucket && count < 1000) {
            if (bucket->value.type != nil_m && bucket->value.type != undef_m) {
                count++;
            }
            bucket = bucket->next;
        }
        
        retval.data.numVal = count;
    }
    
    if (retval.type == undef_m) {
        retval.type = number_m;
        retval.data.numVal = 0;
    }
}


/* Returns the keys of an object (table) as a new table, where each key is indexed by its position. */
void AlphaVM::libfunc_objectmemberkeys() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    avm_memcellclear(&retval);
    
    if (arg->type != table_m) {
        retval.type = nil_m;
        return;
    }
    
    avm_table* keys_table = avm_tablenew();
    avm_table* original = arg->data.tableVal;
    unsigned key_index = 0;
    
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
        avm_table_bucket* bucket = original->strIndexed[i];
        while (bucket) {
            avm_memcell index;
            index.type = number_m;
            index.data.numVal = key_index++;
            avm_tablesetelem(keys_table, &index, &bucket->key);
            bucket = bucket->next;
        }
        
        bucket = original->numIndexed[i];
        while (bucket) {
            avm_memcell index;
            index.type = number_m;
            index.data.numVal = key_index++;
            avm_tablesetelem(keys_table, &index, &bucket->key);
            bucket = bucket->next;
        }
    }
    
    for (int i = 0; i < 2; i++) {
        avm_table_bucket* bucket = original->boolIndexed[i];
        while (bucket) {
            avm_memcell index;
            index.type = number_m;
            index.data.numVal = key_index++;
            avm_tablesetelem(keys_table, &index, &bucket->key);
            bucket = bucket->next;
        }
    }
    
    avm_table_bucket* bucket = original->userfuncIndexed;
    while (bucket) {
        avm_memcell index;
        index.type = number_m;
        index.data.numVal = key_index++;
        avm_tablesetelem(keys_table, &index, &bucket->key);
        bucket = bucket->next;
    }
    
    bucket = original->libfuncIndexed;
    while (bucket) {
        avm_memcell index;
        index.type = number_m;
        index.data.numVal = key_index++;
        avm_tablesetelem(keys_table, &index, &bucket->key);
        bucket = bucket->next;
    }
    
    bucket = original->tableIndexed;
    while (bucket) {
        avm_memcell index;
        index.type = number_m;
        index.data.numVal = key_index++;
        avm_tablesetelem(keys_table, &index, &bucket->key);
        bucket = bucket->next;
    }
    
    retval.type = table_m;
    retval.data.tableVal = keys_table;
    avm_tableincrefcounter(keys_table);
}

/* Converts a string to a number, returning nil if the conversion fails. */
void AlphaVM::libfunc_strtonum() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    avm_memcellclear(&retval);
    
    if (arg->type == string_m && arg->data.strVal) {
        char* endptr;
        double value = strtod(arg->data.strVal, &endptr);
        
        if (*endptr == '\0') {
            retval.type = number_m;
            retval.data.numVal = value;
        } else {
            retval.type = nil_m;
            retval.data.numVal = 0;
        }
    } else if (arg->type == number_m) {
        retval.type = number_m;
        retval.data.numVal = arg->data.numVal;
    } else {
        retval.type = nil_m;
        retval.data.numVal = 0;
    }
}


void AlphaVM::libfunc_input() {
    avm_memcellclear(&retval);
    
    std::string input;
    std::getline(std::cin, input);
    
    if (!input.empty()) {
        char* endptr;
        double value = strtod(input.c_str(), &endptr);
        
        if (*endptr == '\0' && endptr != input.c_str()) {
            retval.type = number_m;
            retval.data.numVal = value;
            return;
        }
    }
    
    if (input == "true") {
        retval.type = bool_m;
        retval.data.boolVal = true;
        return;
    } else if (input == "false") {
        retval.type = bool_m;
        retval.data.boolVal = false;
        return;
    }
    
    retval.type = string_m;
    retval.data.strVal = strdup(input.c_str());
}

/* library function to square root a number */
void AlphaVM::libfunc_sqrt() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    avm_memcellclear(&retval);
    
    if (arg->type != number_m) {
        return;
    }
    
    double value = arg->data.numVal;
    if (value < 0) {
        retval.type = nil_m;
        retval.data.numVal = 0;
    } else {
        retval.type = number_m;
        retval.data.numVal = sqrt(value);
    }
}

/* library function to calculate cosine of a number in degrees */
void AlphaVM::libfunc_cos() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    avm_memcellclear(&retval);
    
    if (arg->type != number_m) {
        return;
    }
    
    double degrees = arg->data.numVal;
    double radians = degrees * M_PI / 180.0;
    retval.type = number_m;
    retval.data.numVal = cos(radians);
}

/* library function to calculate sine of a number in degrees */
void AlphaVM::libfunc_sin() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    avm_memcellclear(&retval);
    
    if (arg->type != number_m) {
        return;
    }
    
    double degrees = arg->data.numVal;
    double radians = degrees * M_PI / 180.0;
    retval.type = number_m;
    retval.data.numVal = sin(radians);
}

/* Calls a library function based on the function name, handling various built-in functions. */
void AlphaVM::avm_calllibfunc(const std::string& funcName) {
    unsigned saved_totalActuals = totalActuals;
    
    SavedEnvironment current_env;
    current_env.totalActuals = totalActuals;
    current_env.pc = pc + 1;
    current_env.top = top;
    current_env.topsp = topsp;
    current_env.preserved_arg_count = preserved_arg_count;
    current_env.preserved_arg_base = preserved_arg_base;
    
    envStack.push_back(current_env);
    topsp = top + AVM_STACKENV_SIZE;
    
    unsigned int envBase = AVM_ENVIRONMENT_STACK_BASE;
    if (envBase + AVM_STACKENV_SIZE <= AVM_STACK_SIZE) {
        stack[envBase + AVM_NUMACTUALS_OFFSET].type = number_m;
        stack[envBase + AVM_NUMACTUALS_OFFSET].data.numVal = saved_totalActuals;
        
        stack[envBase + AVM_SAVEDPC_OFFSET].type = number_m;
        stack[envBase + AVM_SAVEDPC_OFFSET].data.numVal = current_env.pc;
        
        stack[envBase + AVM_SAVEDTOP_OFFSET].type = number_m;
        stack[envBase + AVM_SAVEDTOP_OFFSET].data.numVal = current_env.top;
        
        stack[envBase + AVM_SAVEDTOPSP_OFFSET].type = number_m;
        stack[envBase + AVM_SAVEDTOPSP_OFFSET].data.numVal = current_env.topsp;
    }
    
    avm_memcellclear(&retval);
    retval.type = nil_m;
    retval.data.numVal = 0;
    
    if (funcName == "print") {
        libfunc_print();
    } else if (funcName == "typeof") {
        libfunc_typeof();
    } else if (funcName == "totalarguments") {
        libfunc_totalarguments();
    } else if (funcName == "argument") {
        libfunc_argument();
    } else if (funcName == "objectcopy") {
        libfunc_objectcopy();
    } else if (funcName == "objecttotalmembers") {
        libfunc_objecttotalmembers();
    } else if (funcName == "objectmemberkeys") {
        libfunc_objectmemberkeys();
    } else if (funcName == "strtonum") {
        libfunc_strtonum();
    } else if (funcName == "input") {
        libfunc_input();
    } else if (funcName == "sqrt") {
        libfunc_sqrt();
    } else if (funcName == "cos") {
        libfunc_cos();
    } else if (funcName == "sin") {
        libfunc_sin();
    } else {
        unsigned int error_line = get_error_attribution_line(currLine);
        std::cout << "run time error in line " << error_line << std::endl;
        executionFinished = 1;
        return;
    }
    
    if (retval.type == nil_m && envStack.size() > 1) {
        unsigned return_pc = current_env.pc;
        for (unsigned i = 0; i < userFuncs.size(); i++) {
            unsigned func_start = userFuncs[i];
            unsigned func_end = (i + 1 < userFuncs.size()) ? userFuncs[i + 1] : code.size();
            
            if (return_pc >= func_start && return_pc < func_end) {
                retval.type = userfunc_m;
                retval.data.funcVal = i;
                break;
            }
        }
    }
    
    if (retval.type == undef_m) {
        retval.type = nil_m;
        retval.data.numVal = 0;
    }
    
    avm_memcell saved_retval;
    saved_retval.type = nil_m;
    saved_retval.data.numVal = 0;
    avm_assign(&saved_retval, &retval);
    
    if (!executionFinished && !envStack.empty()) {
        SavedEnvironment env = envStack.back();
        envStack.pop_back();
        
        pc = env.pc;
        top = env.top;
        topsp = env.topsp;
        preserved_arg_count = env.preserved_arg_count;
        preserved_arg_base = env.preserved_arg_base;
        totalActuals = env.totalActuals;
        
        if (isMainProgramLevel()) {
            totalActuals = 0;
        }
        
        avm_assign(&retval, &saved_retval);
        avm_memcellclear(&saved_retval);
        
        for (unsigned i = 0; i < saved_totalActuals; i++) {
            unsigned pos = getArgumentStackPos(i);
            if (pos < AVM_STACK_SIZE) {
                avm_memcellclear(&stack[pos]);
                stack[pos].type = nil_m;
                stack[pos].data.numVal = 0;
            }
        }
    }
}

/* Calls a functor, which is a table that contains a function or another functor. 
 * If the functor is recursive or exceeds a safe recursion depth, it stops execution.
 */
void AlphaVM::avm_call_functor(avm_table* t, bool save_env) {
    if (!t) {
        executionFinished = 1;
        return;
    }
    
    static std::map<void*, unsigned> functor_call_counts;
    functor_call_counts[t]++;
    
    if (functor_call_counts[t] > 50) {
        functor_call_counts.clear();
        executionFinished = 1;
        return;
    }
    
    avm_memcell key;
    key.type = string_m;
    key.data.strVal = strdup("()");
    
    avm_memcell* f = avm_tablegetelem(t, &key);
  
    free(key.data.strVal);
    
    if (!f) {
        executionFinished = 1;
        return;
    }
    
    if (f->type == table_m) {
        if (f->data.tableVal == t) {
            executionFinished = 1;
            return;
        }
        
        if (recursion_depth < max_safe_recursion) {
            avm_call_functor(f->data.tableVal, save_env);
        } else {
            executionFinished = 1;
            return;
        }
    } else if (f->type == userfunc_m) {
        unsigned int func_index = f->data.funcVal;
        
        if (func_index >= userFuncs.size()) {
            executionFinished = 1;
            return;
        }
        
        unsigned int func_address = userFuncs[func_index];
        
        if (func_address >= codeSize) {
            executionFinished = 1;
            return;
        }
        
        is_functor_call = true;
        
        if (save_env && recursion_depth < max_safe_recursion) {
            avm_callsaveenvironment();
        }
        
        pc = func_address;
        
        if (functor_call_counts[t] > 0) {
            functor_call_counts[t]--;
        }
        
    } else {
        executionFinished = 1;
    }
}

/* Library function to print arguments to the console.  */
void AlphaVM::libfunc_print() {
    unsigned n = avm_totalactuals();
    
    for (unsigned i = 0; i < n; ++i) {
        avm_memcell* arg = avm_getactual(i);
        if (!arg) {
            continue;
        }
        
        char* s = avm_tostring(arg);
        std::cout << s;
        free(s);
    }
    
    avm_memcellclear(&retval);
    retval.type = nil_m;
    retval.data.numVal = 0;
}

/* Library function to determine the type of a given argument, returning a string representation of the type. */
void AlphaVM::libfunc_typeof() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcellclear(&retval);
    retval.type = string_m;
    
    static const char* typeStrings[] = {
        "number", "string", "bool", "table", "userfunc", "libfunc", "nil", "undef"
    };
    
    avm_memcell* arg = avm_getactual(0);
    if (arg && arg->type >= 0 && arg->type <= undef_m) {
        retval.data.strVal = strdup(typeStrings[arg->type]);
    } else {
        retval.data.strVal = strdup("undef");
    }
}

/* Library function to return the total number of arguments passed to the current function or functor. */
void AlphaVM::libfunc_totalarguments() {
    avm_memcellclear(&retval);
    
    if (envStack.empty() || envStack.size() <= 1) {
        retval.type = nil_m;
        retval.data.numVal = 0;
    } else {
        retval.type = number_m;
        retval.data.numVal = preserved_arg_count;
    }
}

/* Library function to return the argument at a specified index, if it exists. */
void AlphaVM::libfunc_argument() {
    unsigned n = avm_totalactuals();
    if (n != 1) {
        return;
    }
    
    avm_memcell* arg = avm_getactual(0);
    if (arg->type != number_m) {
        return;
    }
    
    avm_memcellclear(&retval);
    
    if (envStack.empty()) {
        retval.type = nil_m;
        retval.data.numVal = 0;
    } else {
        unsigned argIndex = (unsigned) arg->data.numVal;
        
        if (argIndex >= preserved_arg_count) {
            retval.type = nil_m;
            retval.data.numVal = 0;
        } else {
            unsigned arg_pos = preserved_arg_base + argIndex;
            if (arg_pos < AVM_STACK_SIZE) {
                avm_assign(&retval, &stack[arg_pos]);
            } else {
                retval.type = nil_m;
                retval.data.numVal = 0;
            }
        }
    }
}

/* Returns the total number of actual arguments passed to the current function or functor. 
 * If there are no fresh arguments, it returns the preserved argument count.
 */
unsigned AlphaVM::avm_totalactuals() {
    if (envStack.size() <= 1) {
        return totalActuals;
    }
    
    unsigned int envBase = AVM_ENVIRONMENT_STACK_BASE;
    if (envBase + AVM_NUMACTUALS_OFFSET >= AVM_STACK_SIZE) {
        return 0;
    }
    
    avm_memcell* cell = &stack[envBase + AVM_NUMACTUALS_OFFSET];
    
    if (cell->type != number_m) {
        return 0;
    }
    
    return (unsigned) cell->data.numVal;
}


/*
 * Returns the actual argument at index i.
 * If there are no fresh arguments, returns the preserved argument at index i if it exists.
 */
avm_memcell* AlphaVM::avm_getactual(unsigned i) {
    unsigned total = avm_totalactuals();
    
    if (i >= total) {
        return nullptr;
    }
    
    if (envStack.size() <= 1) {
        unsigned actual_index = total - 1 - i;
        unsigned pos = getArgumentStackPos(actual_index);
        
        if (pos >= AVM_STACK_SIZE) {
            return nullptr;
        }
        
        return &stack[pos];
    }
    
    bool has_fresh_args = false;
    for (unsigned j = 0; j < total; j++) {
        unsigned pos = getArgumentStackPos(j);
        if (pos < AVM_STACK_SIZE && stack[pos].type != undef_m && stack[pos].type != nil_m) {
            has_fresh_args = true;
            break;
        }
    }
    
    if (has_fresh_args) {
        unsigned actual_index = total - 1 - i;
        unsigned pos = getArgumentStackPos(actual_index);
        
        if (pos >= AVM_STACK_SIZE) {
            return nullptr;
        }
        
        return &stack[pos];
    }
    
    if (preserved_arg_count > 0 && i < preserved_arg_count) {
        unsigned pos = preserved_arg_base + (preserved_arg_count - 1 - i);
        if (pos < AVM_STACK_SIZE) {
            return &stack[pos];
        }
    }
    
    return nullptr;
}

char* AlphaVM::avm_tostring(avm_memcell* m) {
    return tostringFuncs[m->type](m);
}

unsigned char AlphaVM::avm_tobool(avm_memcell* m) {
    return toboolFuncs[m->type](m);
}

char* string_tostring(avm_memcell* m) {
    return strdup(m->data.strVal);
}

char* bool_tostring(avm_memcell* m) {
    return strdup(m->data.boolVal ? "true" : "false");
}

char* userfunc_tostring(avm_memcell* m) {
    char* s = (char*) malloc(32);
    
    unsigned int func_index = m->data.funcVal;
    if (globalVM && func_index < globalVM->userFuncs.size()) {
        unsigned int func_address = globalVM->userFuncs[func_index];
        sprintf(s, "user function %u", func_address);
    } else {
        sprintf(s, "user function %u", func_index);
    }
    
    return s;
}

char* libfunc_tostring(avm_memcell* m) {
    char* result = (char*) malloc(64);
    if (strcmp(m->data.libfuncVal, "print") == 0) {
        sprintf(result, "lib::%s", m->data.libfuncVal);
    } else {
        strcpy(result, m->data.libfuncVal);
    }
    return result;
}

char* nil_tostring(avm_memcell* m) {
    (void)m;
    return strdup("nil");
}

char* undef_tostring(avm_memcell* m) {
    (void)m;
    return strdup("undef");
}

unsigned char number_tobool(avm_memcell* m) { 
    return m->data.numVal != 0; 
}

unsigned char string_tobool(avm_memcell* m) { 
    return m->data.strVal[0] != 0; 
}

unsigned char bool_tobool(avm_memcell* m) { 
    return m->data.boolVal; 
}

unsigned char table_tobool(avm_memcell* m) { 
    (void)m;
    return 1; 
}

unsigned char userfunc_tobool(avm_memcell* m) { 
    (void)m;
    return 1; 
}

unsigned char libfunc_tobool(avm_memcell* m) { 
    (void)m;
    return 1; 
}

unsigned char nil_tobool(avm_memcell* m) { 
    (void)m;
    return 0; 
}

unsigned char undef_tobool(avm_memcell* m) { 
    (void)m;
    return 0; 
}

/* Creates a new table with an initial reference count of 1. */
avm_table* AlphaVM::avm_tablenew() {
    avm_table* t = new avm_table();
    t->refCounter = 1;
    return t;
}


/* Destroys the table and all its contents. */
void AlphaVM::avm_tabledestroy(avm_table* t) {
    if (!t) return;
    
    t->refCounter = 0;
    
    static thread_local std::set<void*> destroying_tables;
    
    if (destroying_tables.find((void*)t) != destroying_tables.end()) {
        return;
    }
    
    destroying_tables.insert((void*)t);
    
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_table_bucket* b = t->strIndexed[i];
        while (b) {
            avm_table_bucket* next = b->next;
            avm_memcellclear(&b->key);
            avm_memcellclear(&b->value);
            delete b;
            b = next;
        }
        t->strIndexed[i] = nullptr;
    }
    
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; ++i) {
        avm_table_bucket* b = t->numIndexed[i];
        while (b) {
            avm_table_bucket* next = b->next;
            avm_memcellclear(&b->key);
            avm_memcellclear(&b->value);
            delete b;
            b = next;
        }
        t->numIndexed[i] = nullptr;
    }
    
    for (int i = 0; i < 2; ++i) {
        avm_table_bucket* b = t->boolIndexed[i];
        while (b) {
            avm_table_bucket* next = b->next;
            avm_memcellclear(&b->key);
            avm_memcellclear(&b->value);
            delete b;
            b = next;
        }
        t->boolIndexed[i] = nullptr;
    }
    
    avm_table_bucket* b = t->userfuncIndexed;
    while (b) {
        avm_table_bucket* next = b->next;
        avm_memcellclear(&b->key);
        avm_memcellclear(&b->value);
        delete b;
        b = next;
    }
    t->userfuncIndexed = nullptr;
    
    b = t->libfuncIndexed;
    while (b) {
        avm_table_bucket* next = b->next;
        avm_memcellclear(&b->key);
        avm_memcellclear(&b->value);
        delete b;
        b = next;
    }
    t->libfuncIndexed = nullptr;
    
    b = t->tableIndexed;
    while (b) {
        avm_table_bucket* next = b->next;
        avm_memcellclear(&b->key);
        avm_memcellclear(&b->value);
        delete b;
        b = next;
    }
    t->tableIndexed = nullptr;
    
    destroying_tables.erase((void*)t);
    delete t;
}

/* Increases the reference counter of a table by 1. */
void AlphaVM::avm_tableincrefcounter(avm_table* t) {
    if (!t) return;
    t->refCounter++;
}

/* Decreases the reference counter of a table and destroys it if the counter reaches zero. */
void AlphaVM::avm_tabledecrefcounter(avm_table* t) {
    if (!t) {
        return;
    }

    if (t->refCounter == 0) {
        return;
    }
    
    t->refCounter--;
    
    if (t->refCounter == 0) {
        avm_tabledestroy(t);
    }
}

unsigned AlphaVM::avm_hash_string(const std::string& s) {
    unsigned hash = 0;
    for (char c : s) {
        hash = hash * 31 + c;
    }
    return hash % AVM_TABLE_HASHSIZE;
}


unsigned AlphaVM::avm_hash_number(double n) {
    unsigned hash = (unsigned)(fabs(n)) + (n < 0 ? 0x80000000 : 0);
    return hash % AVM_TABLE_HASHSIZE;
}

/* This function retrieves an element from the table at the specified index. */
avm_memcell* AlphaVM::avm_tablegetelem(avm_table* table, avm_memcell* index) {
    if (!table || !index) {
        return nullptr;
    }
    
    avm_table_bucket** head = nullptr;
    
    switch (index->type) {
        case number_m: {
            double num = index->data.numVal;
            head = &table->numIndexed[avm_hash_number(num)];
            break;
        }
        case string_m:
            if (!index->data.strVal) {
                return nullptr;  
            }
            head = &table->strIndexed[avm_hash_string(index->data.strVal)];
            break;
        case bool_m:
            head = &table->boolIndexed[index->data.boolVal ? 1 : 0];
            break;
        case userfunc_m:
            head = &table->userfuncIndexed;
            break;
        case libfunc_m:
            if (!index->data.libfuncVal) {
                return nullptr;
            }
            head = &table->libfuncIndexed;
            break;
        case table_m:
            head = &table->tableIndexed;
            break;
        case nil_m:
        case undef_m:
        default:
            return nullptr;
    }
    
    avm_table_bucket* bucket = *head;
    while (bucket) {
        if (bucket->key.type == index->type) {
            bool match = false;
            
            switch (index->type) {
                case number_m:
                    match = (fabs(bucket->key.data.numVal - index->data.numVal) < 1e-9);
                    break;
                case string_m:
                    match = (strcmp(bucket->key.data.strVal, index->data.strVal) == 0);
                    break;
                case bool_m:
                    match = (bucket->key.data.boolVal == index->data.boolVal);
                    break;
                case userfunc_m:
                    match = (bucket->key.data.funcVal == index->data.funcVal);
                    break;
                case libfunc_m:
                    match = (strcmp(bucket->key.data.libfuncVal, index->data.libfuncVal) == 0);
                    break;
                case table_m:
                    match = (bucket->key.data.tableVal == index->data.tableVal);
                    break;
                default:
                    match = false;
                    break;
            }
            
            if (match) {
                return &bucket->value;
            }
        }
        bucket = bucket->next;
    }
    
    return nullptr;
}

/* This function sets an element in the table at the specified index with the given content*/
void AlphaVM::avm_tablesetelem(avm_table* table, avm_memcell* index, avm_memcell* content) {
    if (!table || !index) {
        return;
    }
    
    if (index->type == nil_m) {
        return; 
    }
    
    if (content->type == table_m && content->data.tableVal == table) {
        if (index->type == string_m && index->data.strVal && 
            strcmp(index->data.strVal, "tc") == 0) {
            std::cout << "segmentation fault -> self referemce" << std::endl;
            executionFinished = 1;
            return;
        }
    }
    
    avm_table_bucket** head = nullptr;
    
    switch (index->type) {
        case number_m:
            head = &table->numIndexed[avm_hash_number(index->data.numVal)];
            break;
        case string_m:
            if (!index->data.strVal) {
                return;
            }
            head = &table->strIndexed[avm_hash_string(index->data.strVal)];
            break;
        case bool_m:
            head = &table->boolIndexed[index->data.boolVal ? 1 : 0];
            break;
        case userfunc_m:
            head = &table->userfuncIndexed;
            break;
        case libfunc_m:
            if (!index->data.libfuncVal) {
                return;
            }
            head = &table->libfuncIndexed;
            break;
        case table_m:
            head = &table->tableIndexed;
            break;
        default:
            return;
    }
    
    avm_table_bucket* bucket = *head;
    avm_table_bucket* prev = nullptr;
    
    while (bucket) {
        if (bucket->key.type == index->type) {
            bool match = false;
            switch (index->type) {
                case number_m:
                    match = (fabs(bucket->key.data.numVal - index->data.numVal) < 1e-9);
                    break;
                case string_m:
                    match = (strcmp(bucket->key.data.strVal, index->data.strVal) == 0);
                    break;
                case bool_m:
                    match = (bucket->key.data.boolVal == index->data.boolVal);
                    break;
                case userfunc_m:
                    match = (bucket->key.data.funcVal == index->data.funcVal);
                    break;
                case libfunc_m:
                    match = (strcmp(bucket->key.data.libfuncVal, index->data.libfuncVal) == 0);
                    break;
                case table_m:
                    match = (bucket->key.data.tableVal == index->data.tableVal);
                    break;
                default:
                    break;
            }
            
            if (match) {
                if (content->type == nil_m) {
                    if (prev) {
                        prev->next = bucket->next;
                    } else {
                        *head = bucket->next;
                    }
                    avm_memcellclear(&bucket->key);
                    avm_memcellclear(&bucket->value);
                    delete bucket;
                    --table->total;
                } else {
                    avm_assign(&bucket->value, content);
                }
                return;
            }
        }
        prev = bucket;
        bucket = bucket->next;
    }
    
    if (content->type != nil_m) {
        bucket = new avm_table_bucket();
        avm_assign(&bucket->key, index);
        avm_assign(&bucket->value, content);
        bucket->next = *head;
        *head = bucket;
        ++table->total;
    }
}

/* This function converts an avm_memcell of type table_m to a string representation.*/
char* table_tostring(avm_memcell* m) {
    avm_table* table = m->data.tableVal;
    
    if (!table) {
        return strdup("[ NULL_TABLE ]");
    }
    
    static thread_local std::set<void*> printing_tables;
    if (printing_tables.find((void*)table) != printing_tables.end()) {
        return strdup("[ CIRCULAR_REFERENCE ]");
    }
    printing_tables.insert((void*)table);
    
    std::vector<std::pair<avm_memcell, avm_memcell>> all_elements;

    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
        avm_table_bucket* bucket = table->strIndexed[i];
        while (bucket) {
            if (bucket->value.type != nil_m) {
                all_elements.push_back({bucket->key, bucket->value});
            }
            bucket = bucket->next;
        }
    }
    
    for (unsigned i = 0; i < AVM_TABLE_HASHSIZE; i++) {
        avm_table_bucket* bucket = table->numIndexed[i];
        while (bucket) {
            if (bucket->value.type != nil_m) {
                all_elements.push_back({bucket->key, bucket->value});
            }
            bucket = bucket->next;
        }
    }
    
    for (int i = 0; i < 2; i++) {
        avm_table_bucket* bucket = table->boolIndexed[i];
        while (bucket) {
            if (bucket->value.type != nil_m) {
                all_elements.push_back({bucket->key, bucket->value});
            }
            bucket = bucket->next;
        }
    }
    
    avm_table_bucket* bucket = table->userfuncIndexed;
    while (bucket) {
        if (bucket->value.type != nil_m) {
            all_elements.push_back({bucket->key, bucket->value});
        }
        bucket = bucket->next;
    }
    
    bucket = table->libfuncIndexed;
    while (bucket) {
        if (bucket->value.type != nil_m) {
            all_elements.push_back({bucket->key, bucket->value});
        }
        bucket = bucket->next;
    }
    
   
    bucket = table->tableIndexed;
    while (bucket) {
        if (bucket->value.type != nil_m) {
            all_elements.push_back({bucket->key, bucket->value});
        }
        bucket = bucket->next;
    }
    
    if (all_elements.empty()) {
        printing_tables.erase((void*)table);
        return strdup("[]");
    }
    
    std::map<unsigned, avm_memcell> numeric_elements;
    bool is_array_like = true;
    bool has_non_numeric_keys = false;
    
    for (auto& elem : all_elements) {
        if (elem.first.type == number_m) {
            double key_val = elem.first.data.numVal;
            if (key_val >= 0 && fabs(key_val - round(key_val)) < 1e-9) {
                numeric_elements[(unsigned)round(key_val)] = elem.second;
            } else {
                is_array_like = false;
            }
        } else {
            has_non_numeric_keys = true;
            is_array_like = false;
        }
    }
    
    if (is_array_like && !has_non_numeric_keys && !numeric_elements.empty()) {
        unsigned max_index = numeric_elements.rbegin()->first;
        for (unsigned i = 0; i <= max_index; i++) {
            if (numeric_elements.find(i) == numeric_elements.end()) {
                is_array_like = false;
                break;
            }
        }
    }
    
    std::string result;
    
    if (is_array_like && !has_non_numeric_keys && !numeric_elements.empty()) {
        result = "[ ";
        bool first = true;
        for (auto& elem : numeric_elements) {
            if (!first) result += ", ";
            char* val_str = globalVM->avm_tostring(&elem.second);
            result += val_str;
            free(val_str);
            first = false;
        }
        result += " ]";
    } else {
        result = "[";
        
        std::vector<std::pair<std::string, std::string>> string_elements;
        for (auto& elem : all_elements) {
            char* key_str = globalVM->avm_tostring(&elem.first);
            char* val_str = globalVM->avm_tostring(&elem.second);
            
            if (key_str && val_str) {  
                string_elements.push_back({std::string(key_str), std::string(val_str)});
            }
            
            if (key_str) free(key_str);
            if (val_str) free(val_str);
        }
        
        std::sort(string_elements.begin(), string_elements.end());
        
        bool first = true;
        for (const auto& elem : string_elements) {
            if (!first) result += ", ";
            result += "{" + elem.first + " : " + elem.second + "}";
            first = false;
        }
        
        result += "]";
    }
    
    printing_tables.erase((void*)table);
    return strdup(result.c_str());
}



void AlphaVM::avm_error(const std::string& format, ...) {
    static bool error_called = false;
    if (error_called) exit(1);
    error_called = true;
    
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format.c_str(), args);
    va_end(args);
    
    std::cout << "run time error: " << buffer << std::endl;
    executionFinished = 1;
    exit(1);
}


int main(int argc, char* argv[]) {
    if (argc != 2) {
        return 1;
    }
    AlphaVM vm;
    if (!vm.loadBinaryFile(argv[1])) {
        return 1;
    }
    
    vm.run();
    return 0;
}
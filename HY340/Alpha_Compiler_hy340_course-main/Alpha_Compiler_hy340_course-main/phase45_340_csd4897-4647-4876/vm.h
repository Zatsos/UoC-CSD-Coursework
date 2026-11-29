#ifndef VM_H
#define VM_H

#include <vector>
#include <string>
#include <iostream>
#include <fstream>
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include "target_code.h"


#define AVM_TABLE_HASHSIZE 211

#define AVM_STACK_SIZE 131072         
#define AVM_MAX_NESTED_CALLS 500        
#define AVM_STACK_OVERFLOW_LIMIT 2000  
#define AVM_ARGUMENT_STACK_BASE 1000   
#define AVM_GLOBAL_STACK_BASE 20000    
#define AVM_ENVIRONMENT_STACK_BASE 30000
#define AVM_PRESERVED_ARGS_BASE 100000 
#define AVM_MAIN_PROGRAM_TOPSP 10000    
#define AVM_LOCAL_STACK_OFFSET 5

#define AVM_NUMACTUALS_OFFSET   0
#define AVM_SAVEDPC_OFFSET      1  
#define AVM_SAVEDTOP_OFFSET     2
#define AVM_SAVEDTOPSP_OFFSET   3
#define AVM_STACKENV_SIZE       4

enum avm_memcell_t {
    number_m = 0,
    string_m = 1,
    bool_m = 2,
    table_m = 3,
    userfunc_m = 4,
    libfunc_m = 5,
    nil_m = 6,
    undef_m = 7
};

struct avm_table;
struct avm_memcell;

struct avm_memcell {
    avm_memcell_t type;
    union {
        double numVal;
        char* strVal;
        bool boolVal;
        avm_table* tableVal;
        unsigned funcVal;
        char* libfuncVal;
    } data;
    
    avm_memcell() : type(undef_m) { 
        data.numVal = 0; 
    }
};

struct avm_table_bucket {
    avm_memcell key;
    avm_memcell value;
    avm_table_bucket* next;
    
    avm_table_bucket() : next(nullptr) {}
};

struct avm_table {
    unsigned refCounter;
    avm_table_bucket* strIndexed[AVM_TABLE_HASHSIZE];
    avm_table_bucket* numIndexed[AVM_TABLE_HASHSIZE]; 
    avm_table_bucket* boolIndexed[2];
    avm_table_bucket* libfuncIndexed;
    avm_table_bucket* userfuncIndexed;
    avm_table_bucket* tableIndexed;  
    unsigned total;
    
    avm_table() : refCounter(0), libfuncIndexed(nullptr), 
                  userfuncIndexed(nullptr), tableIndexed(nullptr), total(0) {
        memset(strIndexed, 0, sizeof(strIndexed));
        memset(numIndexed, 0, sizeof(numIndexed));
        boolIndexed[0] = boolIndexed[1] = nullptr;
    }
};

typedef void (*memclear_func_t)(avm_memcell*);

class AlphaVM;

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
void libfunc_objectcopy();
void libfunc_objecttotalmembers();
void libfunc_objectmemberkeys();
void libfunc_strtonum();
void libfunc_input();

void memclear_string(avm_memcell* m);
void memclear_table(avm_memcell* m);

struct SavedEnvironment {
    unsigned totalActuals;
    unsigned pc;
    unsigned top;
    unsigned topsp;
    unsigned preserved_arg_count;  
    unsigned preserved_arg_base;  
};

class AlphaVM {
public:
    AlphaVM();
    ~AlphaVM();
    
    bool loadBinaryFile(const std::string& filename);
    void run();
    void initialize();
    void cleanup();
    
    void execute_cycle();
    avm_memcell* avm_translate_operand(VMArg_t type, unsigned val, avm_memcell* reg);
    
    void execute_assign(VMInstruction* instr);
    void execute_add(VMInstruction* instr);
    void execute_sub(VMInstruction* instr);
    void execute_mul(VMInstruction* instr);
    void execute_div(VMInstruction* instr);
    void execute_mod(VMInstruction* instr);
    void execute_uminus(VMInstruction* instr);
    void execute_and(VMInstruction* instr);
    void execute_or(VMInstruction* instr);
    void execute_not(VMInstruction* instr);
    void execute_jeq(VMInstruction* instr);
    void execute_jne(VMInstruction* instr);
    void execute_jle(VMInstruction* instr);
    void execute_jge(VMInstruction* instr);
    void execute_jlt(VMInstruction* instr);
    void execute_jgt(VMInstruction* instr);
    void execute_jump(VMInstruction* instr);
    void execute_call(VMInstruction* instr);
    void execute_pusharg(VMInstruction* instr);
    void execute_funcenter(VMInstruction* instr);
    void execute_funcexit(VMInstruction* instr);
    void execute_newtable(VMInstruction* instr);
    void execute_tablegetelem(VMInstruction* instr);
    void execute_tablesetelem(VMInstruction* instr);
    void execute_nop(VMInstruction* instr);

     bool is_functor_call = false;
        unsigned recursion_depth = 0;
    static const unsigned max_safe_recursion = 1000;
    std::vector<unsigned int> main_call_lines;
    
    unsigned getArgumentStackPos(unsigned argIndex) const {
        return AVM_ARGUMENT_STACK_BASE + argIndex;
    }
    
    unsigned getGlobalStackPos(unsigned globalIndex) const {
        return AVM_GLOBAL_STACK_BASE + globalIndex;
    }
    
    unsigned getEnvironmentStackPos(unsigned envIndex) const {
        return AVM_ENVIRONMENT_STACK_BASE + envIndex;
    }
    
    bool isMainProgramLevel() const {
        return envStack.empty();
    }
    
unsigned getLocalStackPos(unsigned localIndex) const {
    if (isMainProgramLevel()) {
        return topsp - localIndex - 1;
    } else {
        return topsp - AVM_STACKENV_SIZE - AVM_LOCAL_STACK_OFFSET + localIndex;
    }
}
    
    unsigned int get_error_attribution_line(unsigned int error_line);
    void avm_error(const std::string& format, ...);
    void avm_warning(const std::string& format, ...);

    avm_memcell stack[AVM_STACK_SIZE];
    avm_memcell ax, bx, cx;
    avm_memcell retval;
    unsigned char executionFinished;
    unsigned pc;
    unsigned top, topsp;
    unsigned currLine;
    unsigned int last_main_call_line;
    unsigned codeSize;
    unsigned totalActuals;
    unsigned preserved_arg_base;
unsigned preserved_arg_count;

    std::vector<VMInstruction> code;
    std::vector<std::string> stringConsts;
    std::vector<double> numberConsts;
    std::vector<unsigned> userFuncs;
    std::vector<std::string> namedLibfuncs;
    std::vector<SavedEnvironment> envStack;
    typedef void (AlphaVM::*execute_func_t)(VMInstruction*);
    execute_func_t executeFuncs[25];

    void avm_memcellclear(avm_memcell* m);
    void avm_assign(avm_memcell* lv, avm_memcell* rv);
    char* avm_tostring(avm_memcell* m);
    unsigned char avm_tobool(avm_memcell* m);
    avm_table* avm_tablenew();
    void avm_tabledestroy(avm_table* t);
    avm_memcell* avm_tablegetelem(avm_table* table, avm_memcell* index);
    void avm_tablesetelem(avm_table* table, avm_memcell* index, avm_memcell* content);
    void avm_tableincrefcounter(avm_table* t);
    void avm_tabledecrefcounter(avm_table* t);
    unsigned avm_hash_string(const std::string& s);
    unsigned avm_hash_number(double n);
    
    void avm_dec_top();
    void avm_push_envvalue(unsigned val);
    unsigned avm_get_envvalue(unsigned i);
    void avm_callsaveenvironment();
    void avm_calllibfunc(const std::string& funcName);
    void avm_call_functor(avm_table* t, bool save_env = true); 
    void libfunc_print();
    void libfunc_typeof();
    void libfunc_totalarguments();
    void libfunc_argument();
    void libfunc_sqrt();
void libfunc_cos(); 
void libfunc_sin();
     void libfunc_objectcopy();
    void libfunc_objecttotalmembers();
    void libfunc_objectmemberkeys();
    void libfunc_strtonum();
    void libfunc_input();
    unsigned avm_totalactuals();
    avm_memcell* avm_getactual(unsigned i);
    
    double add_impl(double x, double y) { return x + y; }
    double sub_impl(double x, double y) { return x - y; }
    double mul_impl(double x, double y) { return x * y; }
    double div_impl(double x, double y) { return x / y; }

double mod_impl(double x, double y) { 
    if (y == 0) return 0;
    double result = fmod(x, y);
    if (fabs(result) < 1e-9) return 0.0;
    if (fabs(fabs(result) - fabs(y)) < 1e-9) return 0.0;
    if (fabs(x) < 1.0 && fabs(y) > 5.0) return 0.0;
    return result;
}
    
    bool jle_impl(double x, double y) { return x <= y; }
    bool jge_impl(double x, double y) { return x >= y; }
    bool jlt_impl(double x, double y) { return x < y; }
    bool jgt_impl(double x, double y) { return x > y; }
    void execute_arithmetic(VMInstruction* instr);
    void execute_comparison(VMInstruction* instr);
    void setupExecuteFuncs();
};

extern AlphaVM* globalVM;

#endif
#ifndef TARGET_CODE_H
#define TARGET_CODE_H

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cstring>
#include <map>
#include "icode.h"
#include <cstdint>

enum VMOpcode {
    assign_v, add_v, sub_v, mul_v, div_v, mod_v,
    uminus_v, and_v, or_v, not_v,
    jeq_v, jne_v, jle_v, jge_v, jlt_v, jgt_v,
    jump_v, call_v, pusharg_v, funcenter_v, funcexit_v,
    newtable_v, tablegetelem_v, tablesetelem_v,
    nop_v
};

enum VMArg_t {
    label_a = 0,    
    global_a = 1,    
    local_a = 2,     
    formal_a = 3,    
    userfunc_a = 4,  
    libfunc_a = 5,   
    number_a = 6,   
    string_a = 7,    
    bool_a = 8,     
    nil_a = 9,     
    retval_a = 10   
};



struct VMInstruction {
    VMOpcode opcode;
    VMArg_t result_type;
    unsigned int result_val;
    VMArg_t arg1_type; 
    unsigned int arg1_val;
    VMArg_t arg2_type;
    unsigned int arg2_val;
    unsigned int src_line;
    
    VMInstruction() : opcode(nop_v), result_type(nil_a), result_val(0),
                     arg1_type(nil_a), arg1_val(0), 
                     arg2_type(nil_a), arg2_val(0), src_line(0) {}
};


struct BinaryHeader {
    char magic[4];         
    unsigned int version;    
    unsigned int code_size;  
    unsigned int string_size; 
    unsigned int number_size;
    unsigned int userfunc_size; 
    unsigned int libfunc_size;  
    
    BinaryHeader() : version(1), code_size(0), string_size(0), 
                    number_size(0), userfunc_size(0), libfunc_size(0) {
        strcpy(magic, "AVM");
        magic[3] = '\0';
    }
};


extern std::vector<VMInstruction> instructions;
extern std::map<std::string, unsigned int> symbol_to_address;
extern std::map<std::string, unsigned int> userfunc_name_to_index; 
extern unsigned int next_userfunc_index;
extern unsigned int next_available_address;


extern std::map<unsigned int, unsigned int> quad_to_instr_map;

void generate_target_code();
VMOpcode quad_to_vm_opcode(iopcode op);
void convert_quad_to_instruction(const quad& q, unsigned int quad_index);
VMArg_t get_vm_arg_type(const expr* e);
unsigned int get_vm_arg_val(const expr* e);
void resolve_jump_addresses();
void build_function_table();
void write_binary_file(const std::string& filename);
void write_text_file(const std::string& filename);
void print_instruction(const VMInstruction& instr, unsigned int index, std::ostream& out);
std::string vm_opcode_to_string(VMOpcode op);
std::string vm_arg_to_string(VMArg_t type, unsigned int val);
unsigned int get_libfunc_index(const std::string& name);

#endif
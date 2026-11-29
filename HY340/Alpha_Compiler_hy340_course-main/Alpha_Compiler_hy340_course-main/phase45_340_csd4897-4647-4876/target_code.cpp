#include "target_code.h"
#include <iostream>
#include <cassert>
#include <algorithm>
#include "vm.h"
#include <unordered_map>

std::vector<VMInstruction> instructions;
std::map<unsigned int, unsigned int> quad_to_instr_map;
std::map<std::string, unsigned int> symbol_to_address;
std::map<std::string, unsigned int> userfunc_name_to_index; 
unsigned int next_userfunc_index = 0;
unsigned int next_available_address = 0;


void generate_target_code() {
    instructions.clear();
    quad_to_instr_map.clear();
    
    symbol_to_address.clear();
    userfunc_name_to_index.clear();
    next_available_address = 0;
    next_userfunc_index = 0;
    
    std::map<std::string, unsigned int> temp_var_map;
    
    for (unsigned int i = 0; i < quads.size(); i++) {
        const quad& q = quads[i];
        
        if (q.result && q.result->sym && q.result->sym->name.find("temp") == 0) {
            temp_var_map[q.result->sym->name] = 0;
        }
        if (q.arg1 && q.arg1->sym && q.arg1->sym->name.find("temp") == 0) {
            temp_var_map[q.arg1->sym->name] = 0;
        }
        if (q.arg2 && q.arg2->sym && q.arg2->sym->name.find("temp") == 0) {
            temp_var_map[q.arg2->sym->name] = 0;
        }
    }
    
    unsigned int temp_base = 1000;
    for (auto& pair : temp_var_map) {
        symbol_to_address[pair.first] = temp_base++;
    }
    
    for (unsigned int i = 0; i < quads.size(); i++) {
        if (quads[i].op == funcstart && quads[i].result && quads[i].result->sym) {
            unsigned int func_index = next_userfunc_index++;
            std::string func_name = quads[i].result->sym->name;
            
            std::string unique_key = func_name + "@" + std::to_string((uintptr_t)quads[i].result->sym);
            userfunc_name_to_index[unique_key] = func_index;
        }
    }
    
    instructions.reserve(quads.size() + 100);
    
    for (unsigned int i = 0; i < quads.size(); i++) {
        unsigned int instr_index = instructions.size();
        quad_to_instr_map[i + 1] = instr_index;
        convert_quad_to_instruction(quads[i], i + 1);
    }
    
    build_function_table();
    resolve_jump_addresses();
}




std::string process_escape_sequences(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); i++) {
        if (str[i] == '\\' && i + 1 < str.length()) {
            switch (str[i + 1]) {
                case 'n':
                    result += '\n';
                    i++;
                    break;
                case 'r':
                    result += '\r';
                    i++;
                    break;
                case 't':
                    result += '\t';
                    i++;
                    break;
                case '\\':
                    result += '\\';
                    i++;
                    break;
                case '"':
                    result += '"';
                    i++;
                    break;
                default:
                    result += str[i];
                    break;
            }
        } else {
            result += str[i];
        }
    }
    return result;
}

/* Converts a quad operation to a VM opcode */ 
VMOpcode quad_to_vm_opcode(iopcode op) {
    switch(op) {
        case assign: return assign_v;
        case add: return add_v;
        case sub: return sub_v;
        case mul: return mul_v;
        case division: return div_v;
        case mod: return mod_v;
        case uminus: return uminus_v;
        case and_op: return and_v;
        case or_op: return or_v;
        case not_op: return not_v;
        case if_eq: return jeq_v;
        case if_noteq: return jne_v;
        case if_lesseq: return jle_v;
        case if_greatereq: return jge_v;
        case if_less: return jlt_v;
        case if_greater: return jgt_v;
        case jump: return jump_v;
        case call: return call_v;
        case param: return pusharg_v;
        case return_op: return funcexit_v;
        case getretval: return assign_v;
        case funcstart: return funcenter_v;
        case funcend: return funcexit_v;
        case tablecreate: return newtable_v;
        case tablegetelem: return tablegetelem_v;
        case tablesetelem: return tablesetelem_v;
        default:
            return nop_v;
    }
}


bool is_likely_formal_argument(const expr* e) {
    return e && e->sym && (e->sym->type == FORMAL_ARGUMENT || e->sym->space == Symbol::FORMAL_ARG);
}

/* * Determines the type of VM argument based on the expression type.
 * Returns a VMArg_t value representing the argument type.
 */
VMArg_t get_vm_arg_type(const expr* e) {
    if (!e) return nil_a;
    
    switch(e->type) {
        case libraryfunc_e: 
            return libfunc_a;
            
        case programfunc_e: 
            return userfunc_a;
            
        case var_e:
        case arithexpr_e:
        case boolexpr_e:
        case assignexpr_e:
        case tableitem_e:
        case newtable_e:
            if (e->sym) {
                if (is_likely_formal_argument(e)) {
                    return formal_a;
                }
                
                unsigned int space_val = static_cast<unsigned int>(e->sym->space);
                if (space_val == 3) {
                    return formal_a;
                } else if (space_val == 1) {
                    return global_a;
                } else if (space_val == 2) {
                    return local_a;
                } else {
                    return global_a;
                }
            }
            return global_a;
            
        case constnum_e: 
            return number_a;
            
        case conststring_e: {
            std::string str = e->strConst;
            if (str.size() >= 2 && str.front() == '\"' && str.back() == '\"') {
                str = str.substr(1, str.size() - 2);
            }
            
            for (const auto& libfunc : library_function_table) {
                if (libfunc == str) {
                    return libfunc_a;
                }
            }
            return string_a;
        }
            
        case constbool_e: 
            return bool_a;
            
        case nil_e: 
            return nil_a;
            
        default: 
            return nil_a;
    }
}


/* * Converts an expression to a VM argument value.
 * Returns an unsigned int representing the value of the argument.
 */
unsigned int get_vm_arg_val(const expr* e) {
    if (!e) return 0;
    
    switch(e->type) {
        case programfunc_e:
            if (e->sym) {
                std::string unique_key = e->sym->name + "@" + std::to_string((uintptr_t)e->sym);
                auto it = userfunc_name_to_index.find(unique_key);
                if (it != userfunc_name_to_index.end()) {
                    return it->second;
                } else {
                    return 0;
                }
            }
            return 0;
            
        case var_e:
        case arithexpr_e:
        case boolexpr_e:
        case assignexpr_e:
        case tableitem_e:
        case newtable_e:
            if (e->sym) {
                if (is_likely_formal_argument(e)) {
                    return e->sym->offset;
                }
                
                unsigned int space_val = static_cast<unsigned int>(e->sym->space);
                if (space_val == 3) {
                    return e->sym->offset;
                } else if (space_val == 2) {
                    auto it = symbol_to_address.find(e->sym->name);
                    if (it != symbol_to_address.end()) {
                        return it->second;
                    } else {
                        unsigned int address;
                        if (e->sym->name.find("temp") == 0) {
                            std::string temp_num_str = e->sym->name.substr(4);
                            unsigned int temp_num = 0;
                            if (!temp_num_str.empty()) {
                                temp_num = std::stoul(temp_num_str);
                            }
                            address = 1000 + temp_num;
                        } else {
                            address = 2000 + e->sym->offset;
                        }
                        symbol_to_address[e->sym->name] = address;
                        return address;
                    }
                } else {
                    auto it = symbol_to_address.find(e->sym->name);
                    if (it != symbol_to_address.end()) {
                        return it->second;
                    } else {
                        unsigned int address;
                        
                        if (e->sym->name.find("temp") == 0) {
                            std::string temp_num_str = e->sym->name.substr(4);
                            unsigned int temp_num = 0;
                            if (!temp_num_str.empty()) {
                                temp_num = std::stoul(temp_num_str);
                            }
                            
                            address = 1000 + temp_num;
                        } else {
                            address = next_available_address++;
                        }
                        
                        symbol_to_address[e->sym->name] = address;
                        return address;
                    }
                }
            }
            return 0;
            
        case libraryfunc_e:
            return e->sym ? get_libfunc_index(e->sym->name) : 0;
            
        case constnum_e:
            return add_number_constant(e->numConst);
            
        case conststring_e: {
            std::string str = e->strConst;
            if (str.size() >= 2 && str.front() == '\"' && str.back() == '\"') {
                str = str.substr(1, str.size() - 2);
            }
            
            for (const auto& libfunc : library_function_table) {
                if (libfunc == str) {
                    return get_libfunc_index(str);
                }
            }
            
            str = process_escape_sequences(str);
            return add_string_constant(str);
        }
            
        case constbool_e:
            return e->boolConst ? 1 : 0;
            
        case nil_e:
            return 0;
            
        default: 
            return 0;
    }
}


/* * Converts a quad to a VM instruction.
 * This function populates the VMInstruction structure based on the quad's operation
 * and its operands, handling special cases like table operations and function calls.
 */
void convert_quad_to_instruction(const quad& q, unsigned int quad_index) {
    (void)quad_index;
    VMInstruction instr;
    instr.opcode = quad_to_vm_opcode(q.op);
    instr.src_line = q.line;
    
    instr.result_type = nil_a;
    instr.result_val = 0;
    instr.arg1_type = nil_a;
    instr.arg1_val = 0;
    instr.arg2_type = nil_a;
    instr.arg2_val = 0;
    
    switch(q.op) {
        case tablegetelem:
            if (q.result) {
                instr.result_type = get_vm_arg_type(q.result);
                instr.result_val = get_vm_arg_val(q.result);
            }
            if (q.arg1) {
                instr.arg1_type = get_vm_arg_type(q.arg1);
                instr.arg1_val = get_vm_arg_val(q.arg1);
            }
            if (q.arg2) {
                instr.arg2_type = get_vm_arg_type(q.arg2);
                instr.arg2_val = get_vm_arg_val(q.arg2);
            }
            break;
            
        case tablesetelem:
            if (q.arg1) {
                instr.result_type = get_vm_arg_type(q.arg1);
                instr.result_val = get_vm_arg_val(q.arg1);
            }
            if (q.arg2) {
                instr.arg1_type = get_vm_arg_type(q.arg2);
                instr.arg1_val = get_vm_arg_val(q.arg2);
            }
            if (q.result) {
                instr.arg2_type = get_vm_arg_type(q.result);
                instr.arg2_val = get_vm_arg_val(q.result);
            }
            break;
            
        case call:
            if (q.arg1) {
                instr.arg1_type = get_vm_arg_type(q.arg1);
                instr.arg1_val = get_vm_arg_val(q.arg1);
            } 
            break;
            
        case jump:
            instr.result_type = label_a;
            instr.result_val = q.label;
            break;
            
        case if_eq:
        case if_noteq:
        case if_less:
        case if_lesseq:
        case if_greater:
        case if_greatereq:
            instr.result_type = label_a;
            instr.result_val = q.label;
            if (q.arg1) {
                instr.arg1_type = get_vm_arg_type(q.arg1);
                instr.arg1_val = get_vm_arg_val(q.arg1);
            }
            if (q.arg2) {
                instr.arg2_type = get_vm_arg_type(q.arg2);
                instr.arg2_val = get_vm_arg_val(q.arg2);
            }
            break;
            
        case funcstart:
        case funcend:
            if (q.result) {
                instr.result_type = get_vm_arg_type(q.result);
                instr.result_val = get_vm_arg_val(q.result);
            }
            break;
            
        case getretval:
            instr.opcode = assign_v;
            if (q.result) {
                instr.result_type = get_vm_arg_type(q.result);
                instr.result_val = get_vm_arg_val(q.result);
            }
            instr.arg1_type = retval_a;
            instr.arg1_val = 0;
            break;
            
        case return_op:
            if (q.result) {
                instr.arg1_type = get_vm_arg_type(q.result);
                instr.arg1_val = get_vm_arg_val(q.result);
            }
            break;
            
        case param:
            if (q.arg1) {
                instr.arg1_type = get_vm_arg_type(q.arg1);
                instr.arg1_val = get_vm_arg_val(q.arg1);
            }
            break;
            
        default:
            if (q.result) {
                instr.result_type = get_vm_arg_type(q.result);
                instr.result_val = get_vm_arg_val(q.result);
            }
            if (q.arg1) {
                instr.arg1_type = get_vm_arg_type(q.arg1);
                instr.arg1_val = get_vm_arg_val(q.arg1);
            }
            if (q.arg2) {
                instr.arg2_type = get_vm_arg_type(q.arg2);
                instr.arg2_val = get_vm_arg_val(q.arg2);
            }
            break;
    }
    
    instructions.push_back(instr);
}


/* Builds the user function table from the VM instructions.
 * This function populates the user_function_table vector with the instruction index
 * for each user-defined function based on the funcenter_v opcode.
 */
void build_function_table() {
    user_function_table.clear();
    user_function_table.resize(next_userfunc_index);
    
    for (unsigned int i = 0; i < instructions.size(); i++) {
        if (instructions[i].opcode == funcenter_v && 
            instructions[i].result_type == userfunc_a) {
            
            unsigned int func_index = instructions[i].result_val;
            
            if (func_index < user_function_table.size()) {
                user_function_table[func_index] = i;
            }
        }
    }
}

/* Resolves jump addresses in the VM instructions.
 * This function updates the result_val of instructions with label_a type
 * to point to the correct instruction index based on the quad_to_instr_map.
 */
void resolve_jump_addresses() {
    for (auto& instr : instructions) {
        if (instr.result_type == label_a && instr.result_val > 0) {
            auto it = quad_to_instr_map.find(instr.result_val);
            if (it != quad_to_instr_map.end()) {
                instr.result_val = it->second;
            } else {
                instr.result_val = instructions.size();
            }
        }
    }
}


unsigned int get_libfunc_index(const std::string& name) {
    for (unsigned int i = 0; i < library_function_table.size(); i++) {
        if (library_function_table[i] == name) {
            return i;
        }
    }
    library_function_table.push_back(name);
    return library_function_table.size() - 1;
}


/* Writes the VM instructions and data to a binary file*/
void write_binary_file(const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return;
    }
    
    BinaryHeader header;
    header.code_size = instructions.size();
    header.string_size = string_table.size();
    header.number_size = number_table.size();
    header.userfunc_size = user_function_table.size();
    header.libfunc_size = library_function_table.size();
    
    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    
    for (const auto& instr : instructions) {
        file.write(reinterpret_cast<const char*>(&instr), sizeof(instr));
    }
    
    for (const auto& str : string_table) {
        unsigned int len = str.length();
        file.write(reinterpret_cast<const char*>(&len), sizeof(len));
        file.write(str.c_str(), len);
    }
    
    for (double num : number_table) {
        file.write(reinterpret_cast<const char*>(&num), sizeof(num));
    }
    
    for (unsigned int addr : user_function_table) {
        file.write(reinterpret_cast<const char*>(&addr), sizeof(addr));
    }
    
    for (const auto& libfunc : library_function_table) {
        unsigned int len = libfunc.length();
        file.write(reinterpret_cast<const char*>(&len), sizeof(len));
        file.write(libfunc.c_str(), len);
    }
    
    file.close();
}

/* Writes the VM instructions to a text file in a human-readable format. */
void write_text_file(const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        return;
    }
    
    file << "=== INSTRUCTIONS ===" << std::endl;
    file << std::setw(4) << "Addr" << " | " 
        << std::setw(12) << "Opcode" << " | "
        << std::setw(15) << "Result" << " | "
        << std::setw(15) << "Arg1" << " | "
        << std::setw(15) << "Arg2" << " | "
        << "Line" << std::endl;
    file << "----------------------------------------------------------------------" << std::endl;
    
    for (unsigned int i = 0; i < instructions.size(); i++) {
        print_instruction(instructions[i], i, file);
    }
    
    file.close();
}

/* Converts a VMOpcode to a string representation */
std::string vm_opcode_to_string(VMOpcode op) {
    switch(op) {
        case assign_v: return "ASSIGN";
        case add_v: return "ADD";
        case sub_v: return "SUB";
        case mul_v: return "MUL";
        case div_v: return "DIV";
        case mod_v: return "MOD";
        case uminus_v: return "UMINUS";
        case and_v: return "AND";
        case or_v: return "OR";
        case not_v: return "NOT";
        case jeq_v: return "JEQ";
        case jne_v: return "JNE";
        case jle_v: return "JLE";
        case jge_v: return "JGE";
        case jlt_v: return "JLT";
        case jgt_v: return "JGT";
        case jump_v: return "JUMP";
        case call_v: return "CALL";
        case pusharg_v: return "PUSHARG";
        case funcenter_v: return "FUNCENTER";
        case funcexit_v: return "FUNCEXIT";
        case newtable_v: return "NEWTABLE";
        case tablegetelem_v: return "TABLEGETELEM";
        case tablesetelem_v: return "TABLESETELEM";
        case nop_v: return "NOP";
        default: return "UNKNOWN";
    }
}

/* Converts a VMArg_t type and value to a string representation */
std::string vm_arg_to_string(VMArg_t type, unsigned int val) {
    switch(type) {
        case label_a: return "L" + std::to_string(val);
        case global_a: return "G[" + std::to_string(val) + "]";
        case local_a: return "L[" + std::to_string(val) + "]";
        case formal_a: return "F[" + std::to_string(val) + "]";
        case userfunc_a: return "UF[" + std::to_string(val) + "]";
        case libfunc_a: 
            if (val < library_function_table.size()) {
                return "\"" + library_function_table[val] + "\"";
            }
            return "LF[" + std::to_string(val) + "]";
        case number_a:
            if (val < number_table.size()) {
                return std::to_string(number_table[val]);
            }
            return "N[" + std::to_string(val) + "]";
        case string_a:
            if (val < string_table.size()) {
                return "\"" + string_table[val] + "\"";
            }
            return "S[" + std::to_string(val) + "]";
        case bool_a: return val ? "true" : "false";
        case nil_a: return "nil";
        case retval_a: return "RETVAL";
        default: return "";
    }
}


/* Prints a VM instruction in a formatted way to the output stream */
void print_instruction(const VMInstruction& instr, unsigned int index, std::ostream& out) {
    out << std::setw(4) << index << " | " 
        << std::setw(12) << vm_opcode_to_string(instr.opcode) << " | ";
    
    if (instr.result_type != nil_a) {
        out << std::setw(15) << vm_arg_to_string(instr.result_type, instr.result_val);
    } else {
        out << std::setw(15) << "";
    }
    out << " | ";
    
    if (instr.arg1_type != nil_a) {
        out << std::setw(15) << vm_arg_to_string(instr.arg1_type, instr.arg1_val);
    } else {
        out << std::setw(15) << "";
    }
    out << " | ";
    
    if (instr.arg2_type != nil_a) {
        out << std::setw(15) << vm_arg_to_string(instr.arg2_type, instr.arg2_val);
    } else {
        out << std::setw(15) << "";
    }
    out << " | ";
    
    out << instr.src_line << std::endl;
}
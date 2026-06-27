#include "cpu.h"
#include <iostream>
#include <iomanip>
#include <sstream>

using namespace std;

CPU::CPU() : pc(0), memory(MEMORY_SIZE, 0) {
    // registros a 0
    for (int i = 0; i < 32; i++) {
        registers[i] = 0;
    }
}

// Acceso a Memoria (little endian)

uint8_t CPU::read_byte(uint32_t addr) const {
    if (addr >= MEMORY_SIZE) {
        throw runtime_error("Memory access out of bounds: 0x" + 
                           to_string(addr));
    }
    return memory[addr];
}

uint16_t CPU::read_halfword(uint32_t addr) const {
    // little endian: byte bajo primero
    uint16_t low = read_byte(addr);
    uint16_t high = read_byte(addr + 1);
    return low | (high << 8);
}

uint32_t CPU::read_word(uint32_t addr) const {
    uint32_t low = read_halfword(addr);
    uint32_t high = read_halfword(addr + 2);
    return low | (high << 16);
}

void CPU::write_byte(uint32_t addr, uint8_t value) {
    if (addr >= MEMORY_SIZE) {
        throw runtime_error("Memory access out of bounds: 0x" + 
                           to_string(addr));
    }
    memory[addr] = value;
}

void CPU::write_halfword(uint32_t addr, uint16_t value) {
    write_byte(addr, value & 0xFF);
    write_byte(addr + 1, (value >> 8) & 0xFF);
}

void CPU::write_word(uint32_t addr, uint32_t value) {
    write_halfword(addr, value & 0xFFFF);
    write_halfword(addr + 2, (value >> 16) & 0xFFFF);
}

// Acceso a registros

uint32_t CPU::get_register(int index) const {
    if (index < 0 || index >= 32) {
        throw runtime_error("Invalid register index: " + to_string(index));
    }
    // x0 siempre es 0
    if (index == 0) return 0;
    return registers[index];
}

void CPU::set_register(int index, uint32_t value) {
    if (index < 0 || index >= 32) {
        throw runtime_error("Invalid register index: " + to_string(index));
    }
    // x0 es de solo lectura y siempre debe ser 0
    if (index != 0) {
        registers[index] = value;
    }
}

// Ejecución de instrucciones

void CPU::execute_r_type(const Instruction& instr) {
    uint32_t rs1_val = get_register(instr.rs1());
    uint32_t rs2_val = get_register(instr.rs2());
    uint32_t result = 0;
    
    switch (instr.funct7()) {
        case 0x00:
            if (instr.funct3() == 0x0) {
                result = rs1_val + rs2_val;  // add
            } else if (instr.funct3() == 0x1) {
                result = rs1_val << (rs2_val & 0x1F);  // sll
            } else if (instr.funct3() == 0x2) {
                result = (int32_t)rs1_val < (int32_t)rs2_val ? 1 : 0;  // slt
            } else if (instr.funct3() == 0x3) {
                result = rs1_val < rs2_val ? 1 : 0;  // sltu
            } else if (instr.funct3() == 0x4) {
                result = rs1_val ^ rs2_val;  // xor
            } else if (instr.funct3() == 0x5) {
                result = rs1_val >> (rs2_val & 0x1F);  // srl
            } else if (instr.funct3() == 0x6) {
                result = rs1_val | rs2_val;  // or
            } else if (instr.funct3() == 0x7) {
                result = rs1_val & rs2_val;  // and
            }
            break;
            
        case 0x20:
            if (instr.funct3() == 0x0) {
                result = rs1_val - rs2_val;  // sub
            } else if (instr.funct3() == 0x5) {
                // Shift right arithmetic
                int32_t val = rs1_val;
                result = val >> (rs2_val & 0x1F);
            }
            break;
    }
    
    set_register(instr.rd(), result);
    pc += 4;
}

void CPU::execute_i_type(const Instruction& instr) {
    uint32_t rs1_val = get_register(instr.rs1());
    int32_t imm = instr.i_imm();
    uint32_t result = 0;
    
    switch (instr.funct3()) {
        case 0x0:  // addi
            result = rs1_val + imm;
            break;
            
        case 0x1:  // slli
            result = rs1_val << (imm & 0x1F);
            break;
            
        case 0x2:  // slti
            result = (int32_t)rs1_val < imm ? 1 : 0;
            break;
            
        case 0x3:  // sltiu
            result = rs1_val < (uint32_t)imm ? 1 : 0;
            break;
            
        case 0x4:  // xori
            result = rs1_val ^ imm;
            break;
            
        case 0x5:
            if (((imm >> 10) & 0x3F) == 0x00) {
                result = rs1_val >> (imm & 0x1F);  // srli
            } else if (((imm >> 10) & 0x3F) == 0x20) {
                // srai
                int32_t val = rs1_val;
                result = val >> (imm & 0x1F);
            }
            break;
            
        case 0x6:  // ori
            result = rs1_val | imm;
            break;
            
        case 0x7:  // andi
            result = rs1_val & imm;
            break;
    }
    
    set_register(instr.rd(), result);
    pc += 4;
}

void CPU::execute_s_type(const Instruction& instr) {
    uint32_t addr = get_register(instr.rs1()) + instr.s_imm();
    uint32_t data = get_register(instr.rs2());
    
    switch (instr.funct3()) {
        case 0x0:  // sb
            write_byte(addr, data & 0xFF);
            break;
            
        case 0x1:  // sh
            write_halfword(addr, data & 0xFFFF);
            break;
            
        case 0x2:  // sw
            write_word(addr, data);
            break;
    }
    
    pc += 4;
}

void CPU::execute_b_type(const Instruction& instr) {
    int32_t offset = instr.b_imm();
    uint32_t rs1_val = get_register(instr.rs1());
    uint32_t rs2_val = get_register(instr.rs2());
    bool branch = false;
    
    switch (instr.funct3()) {
        case 0x0:  // beq
            branch = rs1_val == rs2_val;
            break;
            
        case 0x1:  // bne
            branch = rs1_val != rs2_val;
            break;
            
        case 0x4:  // blt
            branch = (int32_t)rs1_val < (int32_t)rs2_val;
            break;
            
        case 0x5:  // bge
            branch = (int32_t)rs1_val >= (int32_t)rs2_val;
            break;
            
        case 0x6:  // bltu
            branch = rs1_val < rs2_val;
            break;
            
        case 0x7:  // bgeu
            branch = rs1_val >= rs2_val;
            break;
    }
    
    if (branch) {
        pc += offset;
    } else {
        pc += 4;
    }
}

void CPU::execute_u_type(const Instruction& instr) {
    uint32_t imm = instr.u_imm();
    
    switch (instr.opcode()) {
        case 0x37:  // lui
            set_register(instr.rd(), imm);
            break;
            
        case 0x17:  // auipc
            set_register(instr.rd(), pc + imm);
            break;
    }
    
    pc += 4;
}

void CPU::execute_j_type(const Instruction& instr) {
    int32_t offset = instr.j_imm();
    
    switch (instr.opcode()) {
        case 0x6F:  // jal
            set_register(instr.rd(), pc + 4);
            pc += offset;
            break;
    }
}

void CPU::execute_instruction() {
    uint32_t raw_instr = read_word(pc);
    Instruction instr{raw_instr};
    
    uint32_t opcode = instr.opcode();
    
    try {
        switch (opcode) {
            // R-type: add, sub, sll, slt, sltu, xor, srl, sra, or, and
            case 0x33:
                execute_r_type(instr);
                break;
                
            // I-type load
            case 0x03: {
                uint32_t addr = get_register(instr.rs1()) + instr.i_imm();
                uint32_t result = 0;
                
                switch (instr.funct3()) {
                    case 0x0: {  // lb
                        int8_t byte = (int8_t)read_byte(addr);
                        result = byte;
                        break;
                    }
                    case 0x1: {  // lh
                        int16_t half = (int16_t)read_halfword(addr);
                        result = half;
                        break;
                    }
                    case 0x2: {  // lw
                        result = read_word(addr);
                        break;
                    }
                    case 0x4: {  // lbu
                        result = read_byte(addr);
                        break;
                    }
                    case 0x5: {  // lhu
                        result = read_halfword(addr);
                        break;
                    }
                }
                
                set_register(instr.rd(), result);
                pc += 4;
                break;
            }
                
            // I-type aritmética
            case 0x13:
                execute_i_type(instr);
                break;
                
            // S-type: sb, sh, sw
            case 0x23:
                execute_s_type(instr);
                break;
                
            // B-type
            case 0x63:
                execute_b_type(instr);
                break;
                
            // U-type: lui, auipc
            case 0x37:
            case 0x17:
                execute_u_type(instr);
                break;
                
            // J-type: jal
            case 0x6F:
                execute_j_type(instr);
                break;
                
            // jalr
            case 0x67: {
                uint32_t addr = (get_register(instr.rs1()) + instr.i_imm()) & ~1U;
                set_register(instr.rd(), pc + 4);
                pc = addr;
                break;
            }
                
            default:
                throw runtime_error("Invalid opcode: 0x" + 
                                   to_string(opcode));
        }
    } catch (const exception& e) {
        throw runtime_error("Execution error at PC 0x" + 
                           to_string(pc) + ": " + e.what());
    }
}

// Desensamblador

string CPU::disassemble(uint32_t instr_raw) const {
    Instruction instr{instr_raw};
    stringstream ss;
    
    uint32_t opcode = instr.opcode();
    
    auto reg_name = [](int r) -> string {
        if (r == 0) return "zero";
        static const string names[] = {"zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
                                       "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
                                       "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
                                       "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};
        return names[r];
    };
    
    switch (opcode) {
        case 0x33: {  // R-type
            string mnem = "unknown";
            if (instr.funct7() == 0x00) {
                switch (instr.funct3()) {
                    case 0x0: mnem = "add"; break;
                    case 0x1: mnem = "sll"; break;
                    case 0x2: mnem = "slt"; break;
                    case 0x3: mnem = "sltu"; break;
                    case 0x4: mnem = "xor"; break;
                    case 0x5: mnem = "srl"; break;
                    case 0x6: mnem = "or"; break;
                    case 0x7: mnem = "and"; break;
                }
            } else if (instr.funct7() == 0x20) {
                if (instr.funct3() == 0x0) mnem = "sub";
                else if (instr.funct3() == 0x5) mnem = "sra";
            }
            ss << mnem << " " << reg_name(instr.rd()) << ", " 
               << reg_name(instr.rs1()) << ", " << reg_name(instr.rs2());
            break;
        }
        
        case 0x03: {  // Load
            string mnem = "unknown";
            switch (instr.funct3()) {
                case 0x0: mnem = "lb"; break;
                case 0x1: mnem = "lh"; break;
                case 0x2: mnem = "lw"; break;
                case 0x4: mnem = "lbu"; break;
                case 0x5: mnem = "lhu"; break;
            }
            ss << mnem << " " << reg_name(instr.rd()) << ", " 
               << instr.i_imm() << "(" << reg_name(instr.rs1()) << ")";
            break;
        }
        
        case 0x13: {  // I-type
            string mnem = "unknown";
            switch (instr.funct3()) {
                case 0x0: mnem = "addi"; break;
                case 0x1: mnem = "slli"; break;
                case 0x2: mnem = "slti"; break;
                case 0x3: mnem = "sltiu"; break;
                case 0x4: mnem = "xori"; break;
                case 0x5: mnem = ((instr.i_imm() >> 10) & 0x3F) == 0x20 ? "srai" : "srli"; break;
                case 0x6: mnem = "ori"; break;
                case 0x7: mnem = "andi"; break;
            }
            ss << mnem << " " << reg_name(instr.rd()) << ", " 
               << reg_name(instr.rs1()) << ", " << instr.i_imm();
            break;
        }
        
        case 0x23: {  // Store
            string mnem = "unknown";
            switch (instr.funct3()) {
                case 0x0: mnem = "sb"; break;
                case 0x1: mnem = "sh"; break;
                case 0x2: mnem = "sw"; break;
            }
            ss << mnem << " " << reg_name(instr.rs2()) << ", " 
               << instr.s_imm() << "(" << reg_name(instr.rs1()) << ")";
            break;
        }
        
        case 0x63: {  // Branch
            string mnem = "unknown";
            switch (instr.funct3()) {
                case 0x0: mnem = "beq"; break;
                case 0x1: mnem = "bne"; break;
                case 0x4: mnem = "blt"; break;
                case 0x5: mnem = "bge"; break;
                case 0x6: mnem = "bltu"; break;
                case 0x7: mnem = "bgeu"; break;
            }
            ss << mnem << " " << reg_name(instr.rs1()) << ", " 
               << reg_name(instr.rs2()) << ", " << instr.b_imm();
            break;
        }
        
        case 0x37:  // lui
            ss << "lui " << reg_name(instr.rd()) << ", 0x" << hex << (instr.u_imm() >> 12);
            break;
            
        case 0x17:  // auipc
            ss << "auipc " << reg_name(instr.rd()) << ", 0x" << hex << (instr.u_imm() >> 12);
            break;
            
        case 0x6F:  // jal
            ss << "jal " << reg_name(instr.rd()) << ", " << instr.j_imm();
            break;
            
        case 0x67:  // jalr
            ss << "jalr " << reg_name(instr.rd()) << ", " 
               << instr.i_imm() << "(" << reg_name(instr.rs1()) << ")";
            break;
            
        default:
            ss << "unknown 0x" << hex << instr_raw;
    }
    
    return ss.str();
}

void CPU::reset() {
    pc = 0;
    for (int i = 0; i < 32; i++) {
        registers[i] = 0;
    }
    fill(memory.begin(), memory.end(), 0);
}

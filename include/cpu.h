#ifndef CPU_H
#define CPU_H

#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>

class CPU {
private:
    // Arquitectura: 32 registros de 32 bits
    uint32_t registers[32];
    uint32_t pc;  // Program Counter
    
    // Memoria: 4GB direccionable
    static constexpr uint32_t MEMORY_SIZE = 1024 * 1024 * 4; // 4MB
    std::vector<uint8_t> memory;

    // Estructura para decodificar instrucciones
    struct Instruction {
        uint32_t raw;
        
        // Campos comunes
        uint32_t opcode() const { return raw & 0x7F; }
        uint32_t rd() const { return (raw >> 7) & 0x1F; }
        uint32_t rs1() const { return (raw >> 15) & 0x1F; }
        uint32_t rs2() const { return (raw >> 20) & 0x1F; }
        uint32_t funct3() const { return (raw >> 12) & 0x7; }
        uint32_t funct7() const { return (raw >> 25) & 0x7F; }
        
        // Inmediatos
        int32_t i_imm() const { 
            int32_t imm = (raw >> 20) & 0xFFF;
            return (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
        }
        
        int32_t s_imm() const {
            int32_t imm = ((raw >> 25) << 5) | ((raw >> 7) & 0x1F);
            return (imm & 0x800) ? (imm | 0xFFFFF000) : imm;
        }
        
        int32_t b_imm() const {
            int32_t imm = ((raw >> 31) << 12) | (((raw >> 7) & 1) << 11) | 
                          (((raw >> 25) & 0x3F) << 5) | (((raw >> 8) & 0xF) << 1);
            return (imm & 0x1000) ? (imm | 0xFFFFE000) : imm;
        }
        
        int32_t u_imm() const {
            return (raw >> 12) << 12;
        }
        
        int32_t j_imm() const {
            int32_t imm = ((raw >> 31) << 20) | (((raw >> 12) & 0xFF) << 12) |
                          (((raw >> 20) & 1) << 11) | (((raw >> 21) & 0x3FF) << 1);
            return (imm & 0x100000) ? (imm | 0xFFF00000) : imm;
        }
        
        uint32_t shamt() const { return (raw >> 20) & 0x1F; }
    };

    // Métodos privados para ejecutar tipos de instrucción
    void execute_r_type(const Instruction& instr);
    void execute_i_type(const Instruction& instr);
    void execute_s_type(const Instruction& instr);
    void execute_b_type(const Instruction& instr);
    void execute_u_type(const Instruction& instr);
    void execute_j_type(const Instruction& instr);

public:
    CPU();
    
    // Control de ejecución
    void execute_instruction();
    
    // Acceso a memoria (little-endian)
    uint8_t read_byte(uint32_t addr) const;
    uint16_t read_halfword(uint32_t addr) const;
    uint32_t read_word(uint32_t addr) const;
    
    void write_byte(uint32_t addr, uint8_t value);
    void write_halfword(uint32_t addr, uint16_t value);
    void write_word(uint32_t addr, uint32_t value);
    
    // Acceso a registros
    uint32_t get_register(int index) const;
    void set_register(int index, uint32_t value);
    
    // Acceso al PC
    uint32_t get_pc() const { return pc; }
    void set_pc(uint32_t new_pc) { pc = new_pc; }
    
    // Desensamblador
    std::string disassemble(uint32_t instr) const;
    
    // Utilidades
    void reset();
};

#endif // CPU_H

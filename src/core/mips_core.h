#pragma once // Use a header guard to prevent multiple inclusions

#include <iostream>
#include <cstdint>
#include <vector>
#include <cstring>
#include <stdexcept>
#include <cmath>

// --- Screen and Memory Config ---


std::vector<uint8_t> RAM(4 * 1024 * 1024, 0);
const uint32_t MAPPED_FB_START = 0x300000;

// --- Memory Access Functions (Big-Endian) ---
uint32_t read_word(uint32_t addr) {
    if (addr + 3 >= RAM.size()) throw std::runtime_error("Memory read out of bounds (word)");
    return (RAM[addr] << 24) | (RAM[addr + 1] << 16) | (RAM[addr + 2] << 8) | RAM[addr + 3];
}
void write_word(uint32_t addr, uint32_t data) {
    if (addr + 3 >= RAM.size()) throw std::runtime_error("Memory write out of bounds (word)");
    RAM[addr]     = (data >> 24) & 0xFF;
    RAM[addr + 1] = (data >> 16) & 0xFF;
    RAM[addr + 2] = (data >> 8)  & 0xFF;
    RAM[addr + 3] = (data)       & 0xFF;
}
void write_half(uint32_t addr, uint16_t data) {
    if (addr + 1 >= RAM.size()) throw std::runtime_error("Memory write out of bounds (half)");
    RAM[addr]     = (data >> 8) & 0xFF;
    RAM[addr + 1] = (data)      & 0xFF;
}
void write_byte(uint32_t addr, uint8_t data) {
    if (addr >= RAM.size()) throw std::runtime_error("Memory write out of bounds (byte)");
    RAM[addr] = data;
}
uint16_t read_half(uint32_t addr) {
    if (addr + 1 >= RAM.size()) throw std::runtime_error("Memory read out of bounds (half)");
    return (RAM[addr] << 8) | RAM[addr + 1];
}
uint8_t read_byte(uint32_t addr) {
    if (addr >= RAM.size()) throw std::runtime_error("Memory read out of bounds (byte)");
    return RAM[addr];
}

// --- CPU State ---
union FpuReg { float f; uint32_t u; };

struct MIPS_State {
    uint32_t GPR[32] = {0};
    FpuReg   FPR[32] = {{0}};
    uint32_t CP0_REG[32] = {0};
    uint32_t PC = 0x00000000;
    uint32_t HI = 0, LO = 0;
    bool FPU_CC = false;
    bool LLBit = false;
    uint32_t LLAddr = 0;
    uint32_t HALT_ADDR_PC = 0;


    bool is_branching = false;
    uint32_t branch_target_pc = 0;
};

//(get/set_fpu_double)
double get_fpu_double(const MIPS_State& cpu, uint8_t reg_idx) {
    uint64_t val_hi = cpu.FPR[reg_idx + 1].u;
    uint64_t val_lo = cpu.FPR[reg_idx].u;
    uint64_t full_val = (val_hi << 32) | val_lo;
    double d;
    std::memcpy(&d, &full_val, sizeof(double));
    return d;
}
void set_fpu_double(MIPS_State& cpu, uint8_t reg_idx, double val) {
    uint64_t u64;
    std::memcpy(&u64, &val, sizeof(uint64_t));
    cpu.FPR[reg_idx].u = u64 & 0xFFFFFFFF;
    cpu.FPR[reg_idx + 1].u = u64 >> 32;
}


// --- MIPS Instruction Set Enums ---
enum OPCODE { SPECIAL = 0x00, REGIMM = 0x01, J = 0x02, JAL = 0x03, BEQ = 0x04, BNE = 0x05, ADDIU = 0x09, SLTI = 0x0A, ANDI = 0x0C, ORI = 0x0D, XORI = 0x0E, LUI = 0x0F, COP0 = 0x10, COP1 = 0x11, BEQL = 0x14, BNEL = 0x15, LB = 0x20, LH = 0x21, LWL = 0x22, LW = 0x23, LBU = 0x24, LHU = 0x25, LWR = 0x26, SB = 0x28, SH = 0x29, SWL = 0x2A, SW = 0x2B, SWR = 0x2E, LL = 0x30, LWC1 = 0x31, SC = 0x38, SWC1 = 0x39 };
enum FUNCT { SLL = 0x00, SRL = 0x02, SRA = 0x03, SLLV = 0x04, SRLV = 0x06, SRAV = 0x07, JR = 0x08, JALR = 0x09, MFHI = 0x10, MTHI = 0x11, MFLO = 0x12, MTLO = 0x13, MULT = 0x18, MULTU = 0x19, DIV = 0x1A, DIVU = 0x1B, ADD = 0x20, ADDU = 0x21, SUB = 0x22, SUBU = 0x23, AND = 0x24, OR = 0x25, XOR = 0x26, NOR = 0x27, SLT = 0x2A, SLTU = 0x2B };
enum COP0_FMT { MFC0 = 0x00, MTC0 = 0x04 };
enum REGIMM_FMT { BLTZ = 0x00, BGEZ = 0x01, BLTZAL = 0x10, BGEZAL = 0x11 };
enum COP1_FMT { MFC1 = 0x00, MTC1 = 0x04, BC = 0x08, S = 0x10, D = 0x11, W = 0x14 };
enum COP1_FUNCT { F_ADD = 0x00, F_SUB = 0x01, F_MUL = 0x02, F_DIV = 0x03, F_MOV = 0x06, F_C_EQ = 0x32, F_C_LT = 0x3C, F_C_LE = 0x3E };

// --- Emulation Core ---
void emulateInstruction(MIPS_State& cpu) {

    bool perform_jump_after_this_cycle = cpu.is_branching;
    uint32_t jump_target_addr = cpu.branch_target_pc;

    // Fetch and execute the instruction at the current PC.
    uint32_t current_PC = cpu.PC;
    if (current_PC >= RAM.size()) {
        std::cerr << "Error: PC out of RAM bounds!" << std::endl;
        cpu.PC = cpu.HALT_ADDR_PC;
        return;
    }
    uint32_t instr = read_word(current_PC);
    uint32_t next_PC = current_PC + 4; // Default next PC for sequential execution

    cpu.is_branching = false;

    // Instruction decoding...
    uint8_t opcode = (instr >> 26) & 0x3F;
    uint8_t rs = (instr >> 21) & 0x1F;
    uint8_t rt = (instr >> 16) & 0x1F;
    uint8_t rd = (instr >> 11) & 0x1F;
    uint8_t shamt = (instr >> 6) & 0x1F;
    uint8_t funct = instr & 0x3F;
    int16_t imm = instr & 0xFFFF;
    uint32_t j_target = instr & 0x03FFFFFF;

    // Helper to schedule a jump/branch for after the delay slot
    auto schedule_branch = [&](uint32_t target) {
        cpu.is_branching = true;
        cpu.branch_target_pc = target;
    };

    try {
        switch (opcode) {
            case SPECIAL: {
                switch (funct) {
                    case SLL:  cpu.GPR[rd] = cpu.GPR[rt] << shamt; break;
                    case SRL:  cpu.GPR[rd] = cpu.GPR[rt] >> shamt; break;
                    case SRA:  cpu.GPR[rd] = (int32_t)cpu.GPR[rt] >> shamt; break;
                    case SLLV: cpu.GPR[rd] = cpu.GPR[rt] << (cpu.GPR[rs] & 0x1F); break;
                    case SRLV: cpu.GPR[rd] = cpu.GPR[rt] >> (cpu.GPR[rs] & 0x1F); break;
                    case SRAV: cpu.GPR[rd] = (int32_t)cpu.GPR[rt] >> (cpu.GPR[rs] & 0x1F); break;
                    case JR:   schedule_branch(cpu.GPR[rs]); break;
                    case JALR: cpu.GPR[rd] = next_PC + 4; schedule_branch(cpu.GPR[rs]); break;
                    case MFHI:  cpu.GPR[rd] = cpu.HI; break;
                    case MFLO:  cpu.GPR[rd] = cpu.LO; break;
                    case MTHI:  cpu.HI = cpu.GPR[rs]; break;
                    case MTLO:  cpu.LO = cpu.GPR[rs]; break;
                    case MULT:  { int64_t result = (int64_t)(int32_t)cpu.GPR[rs] * (int64_t)(int32_t)cpu.GPR[rt]; cpu.HI = result >> 32; cpu.LO = result & 0xFFFFFFFF; break; }
                    case MULTU: { uint64_t result = (uint64_t)cpu.GPR[rs] * (uint64_t)cpu.GPR[rt]; cpu.HI = result >> 32; cpu.LO = result & 0xFFFFFFFF; break; }
                    case DIV:   if (cpu.GPR[rt] != 0) { cpu.LO = (int32_t)cpu.GPR[rs] / (int32_t)cpu.GPR[rt]; cpu.HI = (int32_t)cpu.GPR[rs] % (int32_t)cpu.GPR[rt]; } break;
                    case DIVU:  if (cpu.GPR[rt] != 0) { cpu.LO = cpu.GPR[rs] / cpu.GPR[rt]; cpu.HI = cpu.GPR[rs] % cpu.GPR[rt]; } break;
                    case ADD:
                    case ADDU:  cpu.GPR[rd] = cpu.GPR[rs] + cpu.GPR[rt]; break;
                    case SUB:
                    case SUBU:  cpu.GPR[rd] = cpu.GPR[rs] - cpu.GPR[rt]; break;
                    case AND:   cpu.GPR[rd] = cpu.GPR[rs] & cpu.GPR[rt]; break;
                    case OR:    cpu.GPR[rd] = cpu.GPR[rs] | cpu.GPR[rt]; break;
                    case XOR:   cpu.GPR[rd] = cpu.GPR[rs] ^ cpu.GPR[rt]; break;
                    case NOR:   cpu.GPR[rd] = ~(cpu.GPR[rs] | cpu.GPR[rt]); break;
                    case SLT:   cpu.GPR[rd] = ((int32_t)cpu.GPR[rs] < (int32_t)cpu.GPR[rt]) ? 1 : 0; break;
                    case SLTU:  cpu.GPR[rd] = (cpu.GPR[rs] < cpu.GPR[rt]) ? 1 : 0; break;
                    default:    std::cerr << "Unsupported Funct: 0x" << std::hex << (int)funct << std::endl; next_PC = cpu.HALT_ADDR_PC; break;
                }
                break;
            }
            case J:    schedule_branch((current_PC & 0xF0000000) | (j_target << 2)); break;
            case JAL:  cpu.GPR[31] = next_PC + 4; schedule_branch((current_PC & 0xF0000000) | (j_target << 2)); break;
            case BEQ:  if (cpu.GPR[rs] == cpu.GPR[rt]) schedule_branch(next_PC + ((int32_t)imm << 2)); break;
            case BNE:  if (cpu.GPR[rs] != cpu.GPR[rt]) schedule_branch(next_PC + ((int32_t)imm << 2)); break;
            case BEQL: if (cpu.GPR[rs] == cpu.GPR[rt]) schedule_branch(next_PC + ((int32_t)imm << 2)); else next_PC += 4; break;
            case BNEL: if (cpu.GPR[rs] != cpu.GPR[rt]) schedule_branch(next_PC + ((int32_t)imm << 2)); else next_PC += 4; break;
            case ADDIU:   cpu.GPR[rt] = cpu.GPR[rs] + imm; break;
            case SLTI:    cpu.GPR[rt] = ((int32_t)cpu.GPR[rs] < imm) ? 1 : 0; break;
            case ANDI:    cpu.GPR[rt] = cpu.GPR[rs] & (uint16_t)imm; break;
            case ORI:     cpu.GPR[rt] = cpu.GPR[rs] | (uint16_t)imm; break;
            case XORI:    cpu.GPR[rt] = cpu.GPR[rs] ^ (uint16_t)imm; break;
            case LUI:     cpu.GPR[rt] = (uint32_t)imm << 16; break;

            case COP1: {
                uint8_t fmt = rs; // Bits 25-21 are the format
                switch (fmt) {
                    case COP1_FMT::S: { // Single-precision floating point
                        uint8_t fs = (instr >> 11) & 0x1F;
                        uint8_t ft = rt;
                        uint8_t fd = (instr >> 6) & 0x1F;
                        switch (funct) { // Lower 6 bits define the operation
                            case F_ADD: cpu.FPR[fd].f = cpu.FPR[fs].f + cpu.FPR[ft].f; break;
                            case F_C_LE: cpu.FPU_CC = (cpu.FPR[fs].f <= cpu.FPR[ft].f); break;
                            default:
                                std::cerr << "Unsupported COP1-S Funct: 0x" << std::hex << (int)funct << std::endl;
                                next_PC = cpu.HALT_ADDR_PC; break;
                        }
                        break;
                    }
                    case COP1_FMT::BC: {
                        bool condition_selector = (instr >> 16) & 1; // 1 for BC1T, 0 for BC1F
                        if (cpu.FPU_CC == condition_selector) {
                            schedule_branch(next_PC + ((int32_t)imm << 2));
                        }
                        break;
                    }
                    default:
                        std::cerr << "Unsupported COP1 Fmt: 0x" << std::hex << (int)fmt << std::endl;
                        next_PC = cpu.HALT_ADDR_PC; break;
                }
                break;
            }

            case LWL: {
                uint32_t addr = cpu.GPR[rs] + imm;
                uint32_t aligned_addr = addr & ~3;
                uint32_t val = read_word(aligned_addr);
                uint32_t shift = (addr & 3) * 8;
                uint32_t mask = 0xFFFFFFFF << shift;
                cpu.GPR[rt] = (cpu.GPR[rt] & ~mask) | (val << shift);
                break;
            }
            case LWR: {
                uint32_t addr = cpu.GPR[rs] + imm;
                uint32_t aligned_addr = addr & ~3;
                uint32_t val = read_word(aligned_addr);
                uint32_t shift = (3 - (addr & 3)) * 8;
                uint32_t mask = 0xFFFFFFFF >> shift;
                cpu.GPR[rt] = (cpu.GPR[rt] & ~mask) | (val >> shift);
                break;
            }
            case LL: {
                uint32_t addr = cpu.GPR[rs] + imm;
                if ((addr & 3) != 0) throw std::runtime_error("LL address must be word-aligned");
                cpu.GPR[rt] = read_word(addr);
                cpu.LLAddr = addr;
                cpu.LLBit = true;
                break;
            }
            case SC: {
                uint32_t addr = cpu.GPR[rs] + imm;
                if ((addr & 3) != 0) throw std::runtime_error("SC address must be word-aligned");
                if (cpu.LLBit && cpu.LLAddr == addr) {
                    write_word(addr, cpu.GPR[rt]);
                    cpu.GPR[rt] = 1;
                } else {
                    cpu.GPR[rt] = 0;
                }
                cpu.LLBit = false;
                break;
            }
            case SB: write_byte(cpu.GPR[rs] + imm, cpu.GPR[rt] & 0xFF); cpu.LLBit = false; break;
            case SH: write_half(cpu.GPR[rs] + imm, cpu.GPR[rt] & 0xFFFF); cpu.LLBit = false; break;
            case SW: write_word(cpu.GPR[rs] + imm, cpu.GPR[rt]); cpu.LLBit = false; break;
            case LB:      cpu.GPR[rt] = (int8_t)read_byte(cpu.GPR[rs] + imm); break;
            case LBU:     cpu.GPR[rt] = read_byte(cpu.GPR[rs] + imm); break;
            case LH:      cpu.GPR[rt] = (int16_t)read_half(cpu.GPR[rs] + imm); break;
            case LHU:     cpu.GPR[rt] = read_half(cpu.GPR[rs] + imm); break;
            case LW:      cpu.GPR[rt] = read_word(cpu.GPR[rs] + imm); break;
            case LWC1:    cpu.FPR[rt].u = read_word(cpu.GPR[rs] + imm); break;
            case SWC1:    write_word(cpu.GPR[rs] + imm, cpu.FPR[rt].u); cpu.LLBit = false; break;

            default:
                std::cerr << "Unsupported Opcode: 0x" << std::hex << (int)opcode << " at PC=" << current_PC << std::endl;
                next_PC = cpu.HALT_ADDR_PC; break;
        }
    } catch (const std::runtime_error& e) {
        std::cerr << "Execution Error at PC=0x" << std::hex << current_PC << ": " << e.what() << std::endl;
        next_PC = cpu.HALT_ADDR_PC;
    }

    // Update the PC *after* the instruction has been fully executed.
    if (perform_jump_after_this_cycle) {

        cpu.PC = jump_target_addr;
    } else {

        cpu.PC = next_PC;
    }

    cpu.GPR[0] = 0; // Ensure $zero is always 0
}


// --- Mini-Assembler ---
namespace MIPS {
    enum Reg { $zero = 0, $at, $v0, $v1, $a0, $a1, $a2, $a3, $t0, $t1, $t2, $t3, $t4, $t5, $t6, $t7, $s0, $s1, $s2, $s3, $s4, $s5, $s6, $s7, $t8, $t9, $k0, $k1, $gp, $sp, $fp, $ra };
    enum FReg { $f0=0, $f1, $f2, $f3, $f4, $f5, $f6, $f7, $f8, $f9, $f10, $f11, $f12, $f13, $f14, $f15, $f16, $f17, $f18, $f19, $f20, $f21, $f22, $f23, $f24, $f25, $f26, $f27, $f28, $f29, $f30, $f31 };
    uint32_t ADDU(Reg rd, Reg rs, Reg rt) { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::ADDU; }
    uint32_t J(uint32_t target_addr)   { return (OPCODE::J << 26)   | (target_addr >> 2); }
    uint32_t LUI(Reg rt, uint16_t imm) { return (OPCODE::LUI << 26) | (rt << 16) | imm; }
    uint32_t ORI(Reg rt, Reg rs, int16_t imm) { return (OPCODE::ORI << 26) | (rs << 21) | (rt << 16) | (uint16_t)imm; }
    uint32_t ADDIU(Reg rt, Reg rs, int16_t imm) { return (OPCODE::ADDIU << 26) | (rs << 21) | (rt << 16) | (uint16_t)imm; }
    uint32_t BEQ(Reg rs, Reg rt, int16_t offset) { return (OPCODE::BEQ << 26) | (rs << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t BNE(Reg rs, Reg rt, int16_t offset) { return (OPCODE::BNE << 26) | (rs << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t SB(Reg rt, int16_t offset, Reg base) { return (OPCODE::SB << 26) | (base << 21) | (rt << 16) | (uint16_t)offset; }
    // R-Type
    uint32_t SUB(Reg rd, Reg rs, Reg rt)  { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::SUB;  }
    uint32_t AND(Reg rd, Reg rs, Reg rt)  { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::AND;  }
    uint32_t OR(Reg rd, Reg rs, Reg rt)   { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::OR;   }
    uint32_t JR(Reg rs)                  { return (SPECIAL << 26) | (rs << 21) | FUNCT::JR; }
    uint32_t JALR(Reg rd, Reg rs)        { return (SPECIAL << 26) | (rs << 21) | (rd << 11) | FUNCT::JALR; }
    uint32_t SLLV(Reg rd, Reg rt, Reg rs) { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::SLLV; }
    uint32_t SRA(Reg rd, Reg rt, uint8_t shamt) { return (SPECIAL << 26) | (rt << 16) | (rd << 11) | (shamt << 6) | FUNCT::SRA; }
    uint32_t SLT(Reg rd, Reg rs, Reg rt)  { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::SLT; }
    uint32_t SLTU(Reg rd, Reg rs, Reg rt) { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | (rd << 11) | FUNCT::SLTU; }
    uint32_t MULT(Reg rs, Reg rt)        { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | FUNCT::MULT; }
    uint32_t DIV(Reg rs, Reg rt)         { return (SPECIAL << 26) | (rs << 21) | (rt << 16) | FUNCT::DIV; }
    uint32_t MFHI(Reg rd)                { return (SPECIAL << 26) | (rd << 11) | FUNCT::MFHI; }
    uint32_t MFLO(Reg rd)                { return (SPECIAL << 26) | (rd << 11) | FUNCT::MFLO; }
    // I-Type


    uint32_t XORI(Reg rt, Reg rs, int16_t imm)  { return (OPCODE::XORI << 26)  | (rs << 21) | (rt << 16) | (uint16_t)imm; }

    uint32_t LW(Reg rt, int16_t offset, Reg base)  { return (OPCODE::LW << 26)  | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t LWL(Reg rt, int16_t offset, Reg base) { return (OPCODE::LWL << 26) | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t LWR(Reg rt, int16_t offset, Reg base) { return (OPCODE::LWR << 26) | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t LB(Reg rt, int16_t offset, Reg base)  { return (OPCODE::LB << 26)  | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t LBU(Reg rt, int16_t offset, Reg base) { return (OPCODE::LBU << 26) | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t SW(Reg rt, int16_t offset, Reg base)  { return (OPCODE::SW << 26)  | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t LL(Reg rt, int16_t offset, Reg base)  { return (OPCODE::LL << 26)  | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t SC(Reg rt, int16_t offset, Reg base)  { return (OPCODE::SC << 26)  | (base << 21) | (rt << 16) | (uint16_t)offset; }
    uint32_t BEQL(Reg rs, Reg rt, int16_t offset) { return (OPCODE::BEQL << 26) | (rs << 21) | (rt << 16) | (uint16_t)offset; }
    // J-Type
    uint32_t JAL(uint32_t target_addr) { return (OPCODE::JAL << 26) | (target_addr >> 2); }
    // FPU
    uint32_t LWC1(FReg ft, int16_t offset, Reg base) { return (OPCODE::LWC1 << 26) | (base << 21) | (ft << 16) | (uint16_t)offset; }
    uint32_t ADD_S(FReg fd, FReg fs, FReg ft) { return (OPCODE::COP1 << 26) | (COP1_FMT::S << 21) | (ft << 16) | (fs << 11) | (fd << 6) | COP1_FUNCT::F_ADD; }
    uint32_t C_LE_S(FReg fs, FReg ft) { return (OPCODE::COP1 << 26) | (COP1_FMT::S << 21) | (ft << 16) | (fs << 11) | COP1_FUNCT::F_C_LE; }
    uint32_t BC1T(int16_t offset) { return (OPCODE::COP1 << 26) | (COP1_FMT::BC << 21) | (1 << 16) | (uint16_t)offset; }
}


// --- MIPS Program Load (Hello World) ---

void loadProgram(MIPS_State& cpu) {
    const uint32_t DATA_ADDR = 0x1000;
    const std::string hello_str = "Hello, World!";
    for(size_t i = 0; i < hello_str.length(); ++i) {
        write_byte(DATA_ADDR + i, hello_str[i]);
    }
    write_byte(DATA_ADDR + hello_str.length(), 0); // Null terminator

    std::vector<uint32_t> prog;
    const uint32_t NOP = 0;

    const uint32_t FB_ADDR = MAPPED_FB_START;
    const uint32_t LOOP_START_PC = 4 * 4;

    // -- Program Start (PC=0x00) --

    /* 00 */ prog.push_back( MIPS::LUI(MIPS::$s0, (DATA_ADDR >> 16)) );
    /* 01 */ prog.push_back( MIPS::ORI(MIPS::$s0, MIPS::$s0, (DATA_ADDR & 0xFFFF)) );
    /* 02 */ prog.push_back( MIPS::LUI(MIPS::$s1, (FB_ADDR >> 16)) );
    /* 03 */ prog.push_back( MIPS::ORI(MIPS::$s1, MIPS::$s1, (FB_ADDR & 0xFFFF)) );

    // -- Loop Start (PC=0x10) --
    /* 04 */ prog.push_back( MIPS::LB(MIPS::$t0, 0, MIPS::$s0) );      // t0 = RAM[s0] (Load character)
    /* 05 */ prog.push_back( MIPS::BEQ(MIPS::$t0, MIPS::$zero, 5) );   // If (t0 == 0) branch to halt
    /* 06 */ prog.push_back( NOP );                                  // DELAY SLOT
    /* 07 */ prog.push_back( MIPS::SB(MIPS::$t0, 0, MIPS::$s1) );      // RAM[s1] = t0 (Write to screen)
    /* 08 */ prog.push_back( MIPS::ADDIU(MIPS::$s0, MIPS::$s0, 1) );   // s0++ (next character)
    /* 09 */ prog.push_back( MIPS::ADDIU(MIPS::$s1, MIPS::$s1, 1) );   // s1++ (next pixel)
    /* 10 */ prog.push_back( MIPS::J(LOOP_START_PC) );                // Jump back to loop start
    /* 11 */ prog.push_back( NOP );                                  // DELAY SLOT

    // -- Halt Loop --
    /* 12 */ cpu.HALT_ADDR_PC = prog.size() * 4;
    /* 13 */ prog.push_back( MIPS::J(cpu.HALT_ADDR_PC) );
    /* 14 */ prog.push_back( NOP );

    //Copy to ram!!
    for (size_t i = 0; i < prog.size(); ++i) {
        write_word(i * 4, prog[i]);
    }
}
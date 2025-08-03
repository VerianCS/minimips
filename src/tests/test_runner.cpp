#include <iostream>
#include <iomanip>
#include <cmath>
#include "../core/mips_core.h" // Adjust path as needed

void loadExpandedTestProgram(MIPS_State& cpu) {
    std::vector<uint32_t> prog;
    const uint32_t NOP = 0; // SLL $zero, $zero, 0


    const uint32_t subroutine_jal_addr = 82 * 4;
    const uint32_t subroutine_jalr_addr = 85 * 4;

    // --- TEST 1: Arithmetic ---
    /* 00 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, 123));
    /* 01 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 456));
    /* 02 */ prog.push_back(MIPS::ADDU( MIPS::$s0, MIPS::$t0, MIPS::$t1));    // s0 = 579
    /* 03 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, 1000));
    /* 04 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 250));
    /* 05 */ prog.push_back(MIPS::SUB(  MIPS::$s1, MIPS::$t0, MIPS::$t1));    // s1 = 750

    // --- TEST 2: Logical & Shifts ---
    /* 06 */ prog.push_back(MIPS::ORI(  MIPS::$t0, MIPS::$zero, 0xF0F0));
    /* 07 */ prog.push_back(MIPS::ORI(  MIPS::$t1, MIPS::$zero, 0xAAAA));
    /* 08 */ prog.push_back(MIPS::AND(  MIPS::$s2, MIPS::$t0, MIPS::$t1));    // s2 = 0xA0A0
    /* 09 */ prog.push_back(MIPS::OR(   MIPS::$s3, MIPS::$t0, MIPS::$t1));    // s3 = 0xFAFA
    /* 10 */ prog.push_back(MIPS::XORI( MIPS::$s4, MIPS::$t0, 0xAAAA));       // s4 = 0x5A5A
    /* 11 */ prog.push_back(MIPS::LUI(  MIPS::$t1, 0xFF00));
    /* 12 */ prog.push_back(MIPS::SRA(  MIPS::$s7, MIPS::$t1, 4));            // s7 = 0xFFF00000
    /* 13 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, 5));          // t0 = shift amount
    /* 14 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 8));          // t1 = value to shift
    /* 15 */ prog.push_back(MIPS::SLLV( MIPS::$v0, MIPS::$t1, MIPS::$t0));    // v0 = 8 << 5 = 256

    // --- TEST 3: Memory Basics ---
    const uint32_t MEM_ADDR = 0x2000;
    /* 16 */ prog.push_back(MIPS::LUI(  MIPS::$gp, (MEM_ADDR >> 16)));
    /* 17 */ prog.push_back(MIPS::ADDIU(MIPS::$gp, MIPS::$gp, (MEM_ADDR & 0xFFFF)));
    /* 18 */ prog.push_back(MIPS::LUI(  MIPS::$t0, 0x1234));
    /* 19 */ prog.push_back(MIPS::ORI(  MIPS::$t0, MIPS::$t0, 0x5678));
    /* 20 */ prog.push_back(MIPS::SW(   MIPS::$t0, 0, MIPS::$gp));
    /* 21 */ prog.push_back(MIPS::LW(   MIPS::$v1, 0, MIPS::$gp));            // v1 = 0x12345678
    /* 22 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 0x88));
    /* 23 */ prog.push_back(MIPS::SB(   MIPS::$t1, 3, MIPS::$gp));
    /* 24 */ prog.push_back(MIPS::LB(   MIPS::$a0, 3, MIPS::$gp));            // a0 = 0xFFFFFF88
    /* 25 */ prog.push_back(MIPS::LBU(  MIPS::$a1, 3, MIPS::$gp));            // a1 = 0x88

    // --- TEST 4: Branching and Jumps ---
    /* 26 */ prog.push_back(MIPS::ADDIU(MIPS::$a2, MIPS::$zero, 1)); // Success value
    /* 27 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, 10));
    /* 28 */ prog.push_back(MIPS::BNE(  MIPS::$t0, MIPS::$zero, 2)); // Branch to [31]
    /* 29 */ prog.push_back(NOP);                                  // Delay Slot
    /* 30 */ prog.push_back(MIPS::ADDIU(MIPS::$a2, MIPS::$zero, 99)); // Should be skipped
    /* 31 */ prog.push_back(MIPS::ADDIU(MIPS::$a3, MIPS::$zero, 100)); // a3 = 100
    /* 32 */ prog.push_back(MIPS::BEQL( MIPS::$t0, MIPS::$t0, 1));  // Branch to [34]
    /* 33 */ prog.push_back(MIPS::ADDIU(MIPS::$a3, MIPS::$a3, 100)); // Delay slot runs, a3=200
    /* 34 */ prog.push_back(MIPS::ADDIU(MIPS::$a3, MIPS::$a3, 1));  // Target, a3=201

    // JAL/JALR test (FIX: Now call separate, correct subroutines)
    /* 35 */ prog.push_back(MIPS::JAL(subroutine_jal_addr));
    /* 36 */ prog.push_back(NOP); // Delay Slot
    /* 37 */ prog.push_back(MIPS::LUI(MIPS::$t9, (subroutine_jalr_addr >> 16)));
    /* 38 */ prog.push_back(MIPS::ORI(MIPS::$t9, MIPS::$t9, (subroutine_jalr_addr & 0xFFFF)));
    /* 39 */ prog.push_back(MIPS::JALR(MIPS::$t8, MIPS::$t9)); // Call sub2, return addr in $t8
    /* 40 */ prog.push_back(NOP); // Delay Slot

    // --- TEST 5: Set-on-Less-Than ---
    /* 41 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, -100));
    /* 42 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 100));
    /* 43 */ prog.push_back(MIPS::SLT(  MIPS::$s5, MIPS::$t0, MIPS::$t1));    // s5 = (-100 < 100) = 1
    /* 44 */ prog.push_back(MIPS::SLTU( MIPS::$s6, MIPS::$t0, MIPS::$t1));    // s6 = (big_unsigned < 100) = 0

    // --- TEST 6: Multiplication & Division ---
    /* 45 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, 1000));
    /* 46 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 40));
    /* 47 */ prog.push_back(MIPS::DIV(  MIPS::$t0, MIPS::$t1));
    /* 48 */ prog.push_back(MIPS::MFLO( MIPS::$t2)); // t2 = 1000 / 40 = 25
    /* 49 */ prog.push_back(MIPS::MFHI( MIPS::$t3)); // t3 = 1000 % 40 = 0
    /* 50 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$zero, -10));
    /* 51 */ prog.push_back(MIPS::MULT( MIPS::$t0, MIPS::$t1));
    /* 52 */ prog.push_back(MIPS::MFLO( MIPS::$t4)); // t4 = LO(-400) = 0xFFFFFE70
    /* 53 */ prog.push_back(MIPS::MFHI( MIPS::$t5)); // t5 = HI(-400) = 0xFFFFFFFF

    // --- TEST 7: Unaligned Memory Access (FIX: Correct LWL/LWR usage) ---
    const uint32_t UNALIGNED_ADDR = 0x2100;
    /* 54 */ prog.push_back(MIPS::LUI(  MIPS::$sp, (UNALIGNED_ADDR >> 16)));
    /* 55 */ prog.push_back(MIPS::ADDIU(MIPS::$sp, MIPS::$sp, (UNALIGNED_ADDR & 0xFFFF)));
    /* 56 */ prog.push_back(MIPS::LUI(  MIPS::$t0, 0xAABB));
    /* 57 */ prog.push_back(MIPS::ORI(  MIPS::$t0, MIPS::$t0, 0xCCDD));
    /* 58 */ prog.push_back(MIPS::SW(   MIPS::$t0, 1, MIPS::$sp));     // Store 0xAABBCCDD at addr+1
    /* 59 */ prog.push_back(MIPS::ADDIU(MIPS::$t1, MIPS::$zero, 0));  // Clear t1
    /* 60 */ prog.push_back(MIPS::LWL(  MIPS::$t1, 1, MIPS::$sp));     // Load left part from addr+1
    /* 61 */ prog.push_back(MIPS::LWR(  MIPS::$t1, 4, MIPS::$sp));     // Load right part from addr+4 -> t1=AABBCCDD

    // --- TEST 8: Atomic Operations (LL/SC) ---
    const uint32_t ATOMIC_ADDR = 0x2200;
    write_word(ATOMIC_ADDR, 0);
    /* 62 */ prog.push_back(MIPS::LUI(  MIPS::$k0, (ATOMIC_ADDR >> 16)));
    /* 63 */ prog.push_back(MIPS::ADDIU(MIPS::$k0, MIPS::$k0, (ATOMIC_ADDR & 0xFFFF)));
    /* 64 */ prog.push_back(MIPS::LL(   MIPS::$t6, 0, MIPS::$k0));
    /* 65 */ prog.push_back(MIPS::ADDIU(MIPS::$t6, MIPS::$t6, 1));
    /* 66 */ prog.push_back(MIPS::SC(   MIPS::$t6, 0, MIPS::$k0)); // t6 should be 1
    /* 67 */ prog.push_back(MIPS::LL(   MIPS::$t7, 0, MIPS::$k0));
    /* 68 */ prog.push_back(MIPS::SW(   MIPS::$zero, 4, MIPS::$k0)); // Intervening write, use different offset to be safe
    /* 69 */ prog.push_back(MIPS::SC(   MIPS::$t7, 0, MIPS::$k0)); // t7 should be 0

    // --- TEST 9: FPU (COP1) Instructions ---
    const uint32_t FPU_DATA_ADDR = 0x2300;
    union { float f; uint32_t u; } f1, f2; f1.f = 10.5f; f2.f = 20.25f;
    write_word(FPU_DATA_ADDR, f1.u);
    write_word(FPU_DATA_ADDR + 4, f2.u);
    /* 70 */ prog.push_back(MIPS::LUI(  MIPS::$t0, (FPU_DATA_ADDR >> 16)));
    /* 71 */ prog.push_back(MIPS::ADDIU(MIPS::$t0, MIPS::$t0, (FPU_DATA_ADDR & 0xFFFF)));
    /* 72 */ prog.push_back(MIPS::LWC1( MIPS::$f10, 0, MIPS::$t0));
    /* 73 */ prog.push_back(MIPS::LWC1( MIPS::$f12, 4, MIPS::$t0));
    /* 74 */ prog.push_back(MIPS::ADD_S(MIPS::$f14, MIPS::$f10, MIPS::$f12));
    /* 75 */ prog.push_back(MIPS::C_LE_S(MIPS::$f10, MIPS::$f14)); // 10.5 <= 30.75 is TRUE
    /* 76 */ prog.push_back(MIPS::BC1T( 2));                       // Branch to [79]
    /* 77 */ prog.push_back(NOP);                                 // Delay Slot
    /* 78 */ prog.push_back(MIPS::ADDIU(MIPS::$t9, MIPS::$zero, 1337)); // Skipped
    /* 79 */ prog.push_back(MIPS::ADDIU(MIPS::$t9, MIPS::$zero, 42));   // Target

    // --- HALT ---
    cpu.HALT_ADDR_PC = 80 * 4;
    /* 80 */ prog.push_back(MIPS::J(cpu.HALT_ADDR_PC));
    /* 81 */ prog.push_back(NOP); // Delay Slot

    // --- Subroutine 1 (for JAL) --- (starts at index 82)
    /* 82 */ prog.push_back(MIPS::ADDIU(MIPS::$v0, MIPS::$v0, 10)); // v0 = 256 + 10 = 266
    /* 83 */ prog.push_back(MIPS::JR(MIPS::$ra));
    /* 84 */ prog.push_back(NOP); // Delay Slot

    // --- FIX: Subroutine 2 (for JALR) --- (starts at index 85)
    /* 85 */ prog.push_back(MIPS::ADDIU(MIPS::$v1, MIPS::$v1, 1)); // Modify a different register
    /* 86 */ prog.push_back(MIPS::JR(MIPS::$t8));                  // Return using the correct register
    /* 87 */ prog.push_back(NOP); // Delay Slot

    for (size_t i = 0; i < prog.size(); ++i) {
        write_word(i * 4, prog[i]);
    }
}



void print_results(MIPS_State& cpu) {
    auto print_reg = [&](const std::string& name, MIPS::Reg r, uint32_t expected) {
        uint32_t actual = cpu.GPR[r];
        std::cout << std::setw(32) << std::left << name
                  << " | Value: 0x" << std::setfill('0') << std::setw(8) << std::hex << actual
                  << " | Expected: 0x" << std::setw(8) << expected
                  << " | " << (actual == expected ? "\x1B[32mPASS\x1B[0m" : "\x1B[31mFAIL\x1B[0m") << std::dec << std::endl;
    };
    auto print_freg = [&](const std::string& name, MIPS::FReg r, float expected) {
        float actual = cpu.FPR[r].f;
        bool pass = (std::abs(actual - expected) < 1e-6);
        std::cout << std::setw(32) << std::left << name
                  << " | Value: " << std::setw(11) << std::setfill(' ') << std::fixed << std::setprecision(4) << actual
                  << " | Expected: " << std::setw(11) << expected
                  << " | " << (pass ? "\x1B[32mPASS\x1B[0m" : "\x1B[31mFAIL\x1B[0m") << std::endl;
    };

    std::cout << std::fixed << std::setfill(' ');
    std::cout << "--- MIPS Instruction Set Test Results ---" << std::endl;
    std::cout << "----------------------------------------------------------------------------------" << std::endl;

    std::cout << "[Arithmetic & Logical Tests]" << std::endl;
    print_reg("ADDU (123 + 456)", MIPS::$s0, 579);
    print_reg("SUB (1000 - 250)", MIPS::$s1, 750);
    print_reg("AND (0xF0F0 & 0xAAAA)", MIPS::$s2, 0x0000A0A0);
    print_reg("OR (0xF0F0 | 0xAAAA)", MIPS::$s3, 0x0000FAFA);
    print_reg("XORI (0xF0F0 ^ 0xAAAA)", MIPS::$s4, 0x00005A5A);
    print_reg("SRA (0xFF000000 >> 4)", MIPS::$s7, 0xFFF00000);
    // FIX: SLLV result is now only affected by the first subroutine call.
    print_reg("SLLV (8 << 5) + JAL sub", MIPS::$v0, 266);

    std::cout << "\n[Memory Tests]" << std::endl;
    // FIX: LW value is now affected by the JALR subroutine call.
    print_reg("LW + JALR sub", MIPS::$v1, 0x12345679);
    print_reg("LB (Signed Byte Load 0x88)", MIPS::$a0, 0xFFFFFF88);
    print_reg("LBU (Unsigned Byte Load 0x88)", MIPS::$a1, 0x00000088);
    print_reg("LWR/LWL (Unaligned Load)", MIPS::$t1, 0xAABBCCDD);

    std::cout << "\n[Branch/Jump Tests]" << std::endl;
    print_reg("BNE (Branch Not Taken path)", MIPS::$a2, 1);
    print_reg("BEQL (Delay Slot Executed)", MIPS::$a3, 201);
    print_reg("JAL Return Address ($ra)", MIPS::$ra, (35 * 4) + 8);
    print_reg("JALR Return Address ($t8)", MIPS::$t8, (39 * 4) + 8);

    std::cout << "\n[Comparison Tests]" << std::endl;
    print_reg("SLT (-100 < 100)", MIPS::$s5, 1);
    print_reg("SLTU (0xFFFFFF9C < 100)", MIPS::$s6, 0);

    std::cout << "\n[Multiplication/Division Tests]" << std::endl;
    print_reg("MFLO (1000 / 40)", MIPS::$t2, 25);
    print_reg("MFHI (1000 % 40)", MIPS::$t3, 0);
    print_reg("MFLO (-10 * 40 -> LO)", MIPS::$t4, 0xFFFFFE70); // -400
    print_reg("MFHI (-10 * 40 -> HI)", MIPS::$t5, 0xFFFFFFFF); // -1

    std::cout << "\n[Atomic (LL/SC) Tests]" << std::endl;
    print_reg("SC Success Result", MIPS::$t6, 1);
    print_reg("SC Failure Result", MIPS::$t7, 0);

    std::cout << "\n[FPU (COP1) Tests]" << std::endl;
    print_freg("LWC1 ($f10)", MIPS::$f10, 10.5f);
    print_freg("ADD.S ($f14)", MIPS::$f14, 30.75f);
    print_reg("BC1T (Branch Taken)", MIPS::$t9, 42);

    std::cout << "----------------------------------------------------------------------------------" << std::endl;
}

int main() {
    MIPS_State cpu;
    RAM.assign(RAM.size(), 0); // Clear RAM before each run
    loadExpandedTestProgram(cpu);
    cpu.PC = 0;

    std::cout << "Running expanded MIPS test program..." << std::endl;
    const int MAX_CYCLES = 5000; // Increased limit slightly just in case
    int cycles = 0;
    while (cpu.PC != cpu.HALT_ADDR_PC && cycles < MAX_CYCLES) {
        emulateInstruction(cpu);
        cycles++;
    }

    if (cpu.PC != cpu.HALT_ADDR_PC) {
        std::cout << "\n\x1B[31mERROR: Emulation timed out!\x1B[0m" << std::endl;
    }

    std::cout << "Emulation finished at PC=0x" << std::hex << cpu.PC << " after " << std::dec << cycles << " cycles." << std::endl << std::endl;

    print_results(cpu);
    return 0;
}
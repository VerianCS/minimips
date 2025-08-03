//
// Created by brian on 8/2/2025.
//
#include "core/mips_core.h" // Include the header with all the MIPS logic
#include <iostream>
#include <string>

// Note: All constants like SCREEN_WIDTH, SCREEN_HEIGHT, MAPPED_FB_START,
// and the global RAM vector are accessible through "core/mips_core.h".
// We no longer need to define them here.

int main(int argc, char* argv[]) {
    // --- 1. MIPS CPU Setup and Program Execution ---

    // Create an instance of the MIPS CPU state
    MIPS_State cpu;

    // Load the "Hello, World!" program into the CPU's memory space.
    // This function writes the string and MIPS instructions into the global RAM vector.
    loadProgram(cpu);

    // Set the Program Counter to the beginning of our code
    cpu.PC = 0;

    // --- Emulation Loop ---
    // This loop runs the MIPS program until it reaches the halt address.
    std::cout << "Starting MIPS emulation..." << std::endl;
    while (cpu.PC != cpu.HALT_ADDR_PC) {
        emulateInstruction(cpu);
    }
    std::cout << "MIPS program halted at PC=0x" << std::hex << cpu.HALT_ADDR_PC << std::endl;


    // --- 2. Display Result on Terminal ---
    // The MIPS program has finished. Now we read its output from memory.
    std::cout << "\n--- Reading MIPS Framebuffer ---" << std::endl;

    std::string output_string;
    // Loop through the framebuffer memory region, starting from its base address.
    for (uint32_t addr = MAPPED_FB_START; addr < RAM.size(); ++addr) {
        // Read the byte that the MIPS program wrote to this memory location.
        uint8_t byte_value = read_byte(addr);

        // The MIPS program copied a null-terminated string.
        // If we find the null terminator (0), we've reached the end of the string.
        if (byte_value == 0) {
            break;
        }

        // Append the character to our output string.
        output_string += static_cast<char>(byte_value);
    }

    // Print the final string recovered from the emulator's memory.
    std::cout << "Output: \"" << output_string << "\"" << std::endl;
    std::cout << "--------------------------------" << std::endl;

    // The program is now finished. No event loop is needed.
    return 0;
}
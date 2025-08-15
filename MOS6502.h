#pragma once
#include <cstdint>
#include <string>
#include <vector>

class Bus; // Forward declaration of Bus class to prevent circular inclusions

class my6507 {
public:
    my6507();
    ~my6507();

public:
    void connectBus(Bus *n) {bus = n;}
    // bool complete(); //Helper function for debugging

    enum flags {
        c = (1 << 0),
        z = (1 << 1),
        i = (1 << 2),        
        d = (1 << 3),
        b = (1 << 4),
        u = (1 << 5), //Not used in 6502 family
        v = (1 << 6),
        n = (1 << 7),    
    };
    
    // Registers 
    uint8_t a = 0x00;
    uint8_t x = 0x00;
    uint8_t y = 0x00;
    uint8_t sp = 0x00;
    uint16_t pc = 0x0000;
    uint8_t status = 0x00;

    // Addressing Modes
    uint8_t IMP(); uint8_t IMM();
    uint8_t ZP0(); uint8_t ZPX();
    uint8_t ZPY(); uint8_t REL();
    uint8_t ABS(); uint8_t ABX();
    uint8_t ABY(); uint8_t IND();
    uint8_t IZX(); uint8_t IZY();

    // Operations
    uint8_t ADC();	uint8_t AND();	uint8_t ASL();	uint8_t BCC();
    uint8_t BCS();	uint8_t BEQ();	uint8_t BIT();	uint8_t BMI();
    uint8_t BNE();	uint8_t BPL();	uint8_t BRK();	uint8_t BVC();
    uint8_t BVS();	uint8_t CLC();	uint8_t CLD();	uint8_t CLI();
    uint8_t CLV();	uint8_t CMP();	uint8_t CPX();	uint8_t CPY();
    uint8_t DEC();	uint8_t DEX();	uint8_t DEY();	uint8_t EOR();
    uint8_t INC();	uint8_t INX();	uint8_t INY();	uint8_t JMP();
    uint8_t JSR();	uint8_t LDA();	uint8_t LDX();	uint8_t LDY();
    uint8_t LSR();	uint8_t NOP();	uint8_t ORA();	uint8_t PHA();
    uint8_t PHP();	uint8_t PLA();	uint8_t PLP();	uint8_t ROL();
    uint8_t ROR();	uint8_t RTI();	uint8_t RTS();	uint8_t SBC();
    uint8_t SEC();	uint8_t SED();	uint8_t SEI();	uint8_t STA();
    uint8_t STX();	uint8_t STY();	uint8_t TAX();	uint8_t TAY();
    uint8_t TSX();	uint8_t TXA();	uint8_t TXS();	uint8_t TYA(); 
    uint8_t XXX();  // Handle Illegal Opcodes
    
    // System Funcions
    void clock();
    void reset();       // (Not present in 6507)
    void irq();         // Interupt Request (Not present in 6507)
    void nmi();         // Non-Maskable Interupt Request (Not present in 6507)
    uint8_t fetch();    // Fetch Byte From Bus

    uint8_t fetched = 0x00;     // Store Fetched Byte
    uint16_t addrAbs = 0x0000;  // Any used address will make its way here.
    uint16_t addrRel = 0x0000;  // Absolute Adress Following a Branch (Why is this 16 bit? And why is it written with 2 0s?)
    uint8_t opcode = 0x00;     
    uint8_t cycles = 0x00;      // Store number of cycles required to finish current instruction
    uint16_t temp = 0x0000;

private:
    uint8_t getFlag(flags f);
    void setFlag(flags f, bool v);

    Bus *bus = nullptr;
    uint8_t read(uint16_t a);
    void write (uint16_t a, uint8_t d);

    struct Instruction {
        std::string name;
        uint8_t(my6507::*operate)(void) = nullptr;  // Function pointers used in lookup. Using actual functions in lookup would make it very unreadable and ram intensive
        uint8_t(my6507::*addrMode)(void) = nullptr;
    	uint8_t cycles = 0;
    };

    std::vector<Instruction> lookup;
}; 

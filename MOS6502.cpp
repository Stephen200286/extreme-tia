#include "MOS6502.h"
#include "bus.h"

my6507::my6507() {
    // TODO make this less terrible
    /*
    Very large initializer list of initilizer lists that populates the instuction 
    vector with a 16x16 list of opcodes each Instruction in the lookup vector. 
    When indexing with an 8 bit hex number the bottom 4 bits determine the column 
    and the top 4 bits determine the row.
    */ 
    #include "initList.h"
}

my6507::~my6507() {
        
}

/*bool my6507()::complete() { //Helper function for debugging
    return cycles == 0;
}*/

uint8_t my6507::read(uint16_t a) {
    return bus->read(a, false);
}

void my6507::write(uint16_t a, uint8_t d) {
    bus->write(a,d);
}
    
void my6507::clock() {
    if (cycles == 0) {
        opcode = read(pc); //opcode = first byte of instruction
        setFlag(u, 0x01);
        pc++;
    
        cycles = lookup[opcode].cycles;

        /*VVV Dereferences pointer to desired addressing mode function which sets addrAbs 
        or addrRel to the correct value then returns 1. If it's posible for an 
        additional clock cycle to be required with a specific addrMode-Operation 
        combination (Other conditions that could cause the instruction to require 
        additional clock cycles are handled within the functions). VVVV*/
        uint8_t additionalCycle1 = (this->*lookup[opcode].addrMode)(); 
        uint8_t additionalCycle2 = (this->*lookup[opcode].operate)();
        
        cycles += (additionalCycle1 & additionalCycle2); //If both the addrMode and operation are candidates for requiring an additional clock cycle than increment cycles by 1.
        setFlag(u, 0x01);
    }
    cycles --;
}

uint8_t my6507::getFlag(flags f) { //I made a change here so if something flag related breaks...
    return status & f;
}

void my6507::setFlag(flags f, bool v) {
    if (v) status |= f;
    else status &= ~f;
}


//Addressing Modes (Determine the source of data for instruction and store it in addrAbs (usually))
uint8_t my6507::IMP() { //Implied
    fetched = a;
    return 0x00;
}

uint8_t my6507::IMM() { //Immediate
    addrAbs = pc++;
    return 0x00;
}

uint8_t my6507::ZP0() { //Zero Page Zero Offset
    addrAbs = read(pc);
    pc++;
    addrAbs &= 0x00FF; //Only read the low byte of addrAbs. Is this even necesary with zero offset?
    return 0x00;
}

uint8_t my6507::ZPX() { //Zero Page X Offset
    addrAbs = read(pc) + x;
    pc++;
    addrAbs &= 0x00FF; 
    return 0x00;
}

uint8_t my6507::ZPY() { //Zero Page Y Offset
    addrAbs = read(pc) + y;
    pc++;
    addrAbs &= 0x00FF; 
    return 0x00;
}

uint8_t my6507::ABS() { //Absolute
    uint16_t lo = read(pc);
    pc++;
    uint16_t hi = read(pc);
    pc++;
    
    addrAbs = (hi << 8) | lo;
    return 0x00;
}

uint8_t my6507::ABX() { //Absolute X Offset
    uint16_t lo = read(pc);
    pc++;                         
    uint16_t hi = read(pc);
    pc++;
    
    addrAbs = (hi << 8) | lo;
    addrAbs += x;
    
    if ((addrAbs & 0xFF00) != (hi << 8)) return 0x01; //If page change then instruction will require one extra cpu cycle
    else return 0x00;
}

uint8_t my6507::ABY() { //Absolute Y Offset
    uint16_t lo = read(pc);
    pc++;                         
    uint16_t hi = read(pc);
    pc++;
    
    addrAbs = (hi << 8) | lo;
    addrAbs += y;
    
    if ((addrAbs & 0xFF00) != (hi << 8)) return 0x01;
    else return 0x00;
}

uint8_t my6507::IND() { //Indirect
    uint16_t loPtr = read(pc);
    pc++;
    uint16_t hiPtr = read(pc);
    pc++;
    
    int16_t ptr = (hiPtr << 8) | loPtr;
    
    if (loPtr == 0x00FF) //Emulate a hardware bug in the 6502 (and 6507) where the adress doesn't change page but wraps around instead 
        addrAbs = (read(ptr & 0xFF00) << 8) | read(ptr);
    else 
        addrAbs = (read(ptr + 1) << 8) | read(ptr);
    return 0x00;
}

uint8_t my6507::IZX() { //Indirect Zero Page X Offset
    uint16_t t = read(pc);
    pc++;
    
    uint16_t lo = read((uint16_t)(t + (uint16_t)x) & 0x00FF);
    uint16_t hi = read((uint16_t)(t + (uint16_t)x + 1) & 0x00FF); 
    
    addrAbs = (hi << 8) | lo;
    return 0x00;
}

uint8_t my6507::IZY() { //Indirect Zero Page Y Offset (Different from IZX)
    uint16_t t = read(pc);
    pc++;

    uint16_t lo = read(t & 0x00FF);
    uint16_t hi = read((t + 1) & 0x00FF);

    addrAbs = (hi << 8) | lo;
    addrAbs += y;

    if ((addrAbs & 0xFF00) != (hi << 8)) return 0x01;
    else return 0x00;
}

uint8_t my6507::REL() { //Relative ()
    addrRel = read(pc); //Only non-absolute address so it has its own variable.
    pc++;

    if (addrRel & 0x0080) addrRel |= 0xFF00; //Make the adress negative if bit 7 is set ()
    return 0x00;
}

uint8_t my6507::fetch() { //Return Whatever is located in addrAbs
    if (!(lookup[opcode].addrMode == &my6507::IMP))
        fetched = read(addrAbs);
    return fetched; 
}

//Operations

//Load/Store
uint8_t my6507::LDA() { //Load Acumulator
    fetch();
    a = fetched;
    setFlag(z, (a == 0x00));
    setFlag(n, (a & 0x80));
    return 0x01;
} 

uint8_t my6507::LDX() { //Load X
    fetch();
    x = fetched;
    setFlag(z, (x == 0x00));
    setFlag(n, (x & 0x80));
    return 0x01; 
}

uint8_t my6507::LDY() { //Load Y
    fetch();
    y = fetched;
    setFlag(z, (y == 0x00));
    setFlag(n, (y & 0x80));
    return 0x01;                
}

uint8_t my6507::STA() { //Store Acumulator
    write(addrAbs, a);
    return 0x00;
}

uint8_t my6507::STX() { //Store X
    write(addrAbs, x);
    return 0x00;
}

uint8_t my6507::STY() { //Store Y
    write(fetched, y);
    return 0x00;
}

//Register Transfers
uint8_t my6507::TAX() { //Transfer Acumulator to X
    x = a;
    setFlag(z, (a == 0x00));
    setFlag(n, (a & 0x80)); 
    return 0x00;
}

uint8_t my6507::TAY() { //Transfer Acumulator to Y
    y = a;
    setFlag(z, (a == 0x00));
    setFlag(n, (a & 0x80));
    return 0x00;
}

uint8_t my6507::TXA() { //Transfer X to Acumulator
    a = x;
    setFlag(z, (a == 0x00));
    setFlag(n, (a & 0x80));
    return 0x00;
}

uint8_t my6507::TYA() { //Transfer Acumulator to Y
    a = y;
    setFlag(z, (a == 0x00));
    setFlag(n, (a & 0x80));
    return 0x00;
}

//Stack Operations
uint8_t my6507::TSX() { //Transfer Stack Point to X
    x = sp;
    setFlag(z, (a == 0x00));     
    setFlag(n, (a & 0x80));
    return 0x00;
}

uint8_t my6507::TXS() { //Tranfer X to Stack Pointer
    sp = x;
    return 0x00;
}

uint8_t my6507::PHA() { //Push Acumulator
    write((0x0100 + sp), a);
    sp--;
    return 0x00;
}

uint8_t my6507::PHP() { //Push Processor Status
    write((0x0100 + sp), status | b | u);
    sp--; 
    return 0x00;
}

uint8_t my6507::PLA() { //Pull Acumulator
    sp++;
    a = read(0x0100 + sp);
    setFlag(z, (a == 0x00));    
    setFlag(n, (a & 0x80));
    return 0x00;
}

uint8_t my6507::PLP() { //Pull Processor Status
    sp++;
    status = read(0x0100 + sp);
    setFlag(u, 1);
    return 0x00;
}

//Logical
uint8_t my6507::AND() { //&
    fetch();
    a = a & fetched;
    setFlag(z, (a == 0x00));
    setFlag(n, (a & 0x80));
    return 0x01;
}

uint8_t my6507::EOR() { //^       
    fetch();
    a = a ^ fetched;           
    setFlag(z, (a == 0x00));  
    setFlag(n, (a & 0x80));
    return 0x01;   
}                             
    
uint8_t my6507::ORA() { //|                                            
    fetch();                 
    a = a | fetched;          
    setFlag(z, (a == 0x00)); 
    setFlag(n, (a & 0x80));
    return 0x01;  
}

uint8_t my6507::BIT() { //Bit Test
    fetch();
    temp = a & fetched;
    setFlag(z, (temp & 0x00FF) == 0x00);
    setFlag(n, fetched & (1 << 7));
    setFlag(v, fetched & (1 << 6));
    return 0x00;
} 

//Arithmetic
uint8_t my6507::ADC() { //Add With Carry 
    fetch();
    if (getFlag(d)) {
        uint8_t temp1 = a, temp2 = fetched;
        if ((temp1 & 0x0F) > 0x09)  temp1 += 0x06;
        if (temp1 > 0x99) temp1 += 0x60;
        if ((temp2 & 0x0F) > 0x09) temp2 += 0x06;
        if (temp2 > 0x99) temp2 += 0x60;

        uint8_t lo1 = temp1 & 0x0F, hi1 = temp1 & 0xF0;
        uint8_t lo2 = temp2 & 0x0F, hi2 = temp2 & 0xF0;
        
        uint8_t loSum = lo1 + lo2 + getFlag(c);
        if (loSum > 0x09) loSum += 0x06;
        uint8_t hiSum = hi1 + hi2;
        if (hiSum > 0x90 || hiSum < hi1) hiSum += 0x60; 
        a = hiSum + loSum;
        if (a > 0x99) a += 0x60;
    }
    else a += (fetched + getFlag(c));                     
    
    setFlag(c, a < fetched);
    setFlag(z, a == 0);
    setFlag(v, ((a ^ temp) & ~(a ^ fetched)) & 0x80); //There's a page-long proof for this see OLC source code
    setFlag(n, a & 0x80);                                   
    return 0x01;                                           
}

uint8_t my6507::SBC() { //Subtract With Carry
   fetch();
   if (getFlag(d)) {
       uint8_t temp1 = a, temp2 = fetched;
       if ((temp1 & 0x0F) > 0x09)  temp1 -= 0x06;
       if (temp1 > 0x99) temp1 -= 0x60;
       if ((temp2 & 0x0F) > 0x09) temp2 -= 0x06;
       if (temp2 > 0x99) temp2 -= 0x60;                                               
       
       temp2 ^= 0xFF;
       uint8_t lo1 = temp1 & 0x0F, hi1 = temp1 & 0xF0;
       uint8_t lo2 = temp2 & 0x0F, hi2 = temp2 & 0xF0;
       
       uint8_t loSum = lo1 + lo2 + getFlag(c);
       if ((loSum & 0x0F) > 0x09) loSum -= 0x06;
       uint8_t hiSum = hi1 + hi2;
       if (hiSum > 0x90) hiSum -= 0x60;
       a = hiSum + loSum;
   }
   else a += (fetched + getFlag(c));                  
   
   setFlag(c, a < fetched);
   setFlag(z, a == 0);
   setFlag(v, ((a ^ temp) & ~(a ^ fetched)) & 0x80);   
   setFlag(n, a & 0x80);                               
   return 0x01;                
}

uint8_t my6507::CMP() { //Compare Acumulator
    fetch();
    temp = (uint16_t)a - (uint16_t)fetched;
    setFlag(c, a >= fetched);
    setFlag(z, (temp & 0x00FF) == 0x0000);
    setFlag(n, temp & 0x0080);
    return 0x01; 
}

uint8_t my6507::CPX() { //Compare X
    fetch();
    temp = (uint16_t)x - (uint16_t)fetched;
    setFlag(c, a >= fetched);
    setFlag(z, (temp & 0x00FF) == 0x0000);
    setFlag(n, temp & 0x0080);
    return 0x00; 
}

uint8_t my6507::CPY() { //Compare Y
    fetch();
    temp = (uint16_t)y - (uint16_t)fetched;
    setFlag(c, a >= fetched);
    setFlag(z, (temp & 0x00FF) == 0x0000);
    setFlag(n, temp & 0x0080);
    return 0x00; 
}

//Increments and Decremenets
uint8_t my6507::INC() { //Increment a Memory Location
    fetch();
    fetched++;
    if (fetched == 0) setFlag(z, 0x01);
    if (fetched >= 0x80) setFlag(n, 0x01);write(addrAbs, fetched);
    return 0x00;
}

uint8_t my6507::INX() { //Increment X
    x++;
    if (x == 0) setFlag(z, 0x01);
    if (x >= 0x80) setFlag(n, 0x01);
    return 0x00;
}

uint8_t my6507::INY() { //Increment Y
    y++;
    if (y == 0) setFlag(z, 0x01);
    if (y >= 0x80) setFlag(n, 0x01);
    return 0x00;
}

uint8_t my6507::DEC() { //Decrement a Memory Location
    fetch();
    fetched--;
    if (fetched == 0) setFlag(z, 0x01);
    if (fetched >= 0x80) setFlag(n, 0x01);
    write(addrAbs, fetched);
    return 0x00;
}

uint8_t my6507::DEX() { //Decrement X
    x--;
    if (x == 0) setFlag(z, 0x01);
    if (x >= 0x80) setFlag(n, 0x01);
    return 0x00;
}

uint8_t my6507::DEY() { //Decrement Y
    y--;
    if (y == 0) setFlag(z, 0x01);
    if (x >= 0x80) setFlag(n, 0x01);
    return 0x00;
}

//Shifts
uint8_t my6507::ASL() { //Arithmetic Shift Left
    fetch();
    temp = (uint16_t)fetched << 1;
    setFlag(c, (temp & 0xFF00) > 0);
    setFlag(z, temp & 0x00FF);
    setFlag(n, temp & 0x0080); 
    if (lookup[opcode].addrMode == &my6507::IMP) a = temp & 0x00FF;
    else write(addrAbs, temp & 0x00FF);
    return 0x00;
}

uint8_t my6507::LSR() { //Logical Shift Right
    fetch();
    setFlag(c, fetched & 0x0001);
    temp = (uint16_t)fetched >> 1;
    setFlag(z, temp & 0x00FF);     
    setFlag(n, temp & 0x0080); 
    if (lookup[opcode].addrMode == &my6507::IMP) a = temp & 0x00FF;
    else write(addrAbs, temp & 0x00FF);
    return 0x00;
}

uint8_t my6507::ROL() { //Rotate Left
    fetch();
    temp = ((uint16_t)fetched << 1) | getFlag(c);
    setFlag(c, (temp & 0xFF00) > 0);
    setFlag(z, temp & 0x00FF);
    setFlag(n, temp & 0x0080); 
    if (lookup[opcode].addrMode == &my6507::IMP) a = temp & 0x00FF;
    else write(addrAbs, temp & 0x00FF);
    return 0x00;
}

uint8_t my6507::ROR() { //Rotate Right
    fetch();
    setFlag(c, fetched & 0x0001);
    temp = ((uint16_t)fetched >> 1) | ((uint16_t)getFlag(c) << 7);
    setFlag(z, temp & 0x00FF);
    setFlag(n, temp & 0x0080);
    if (lookup[opcode].addrMode == &my6507::IMP) a = temp & 0x00FF;
    else write(addrAbs, temp & 0x00FF);
    return 0x00;
}

//Jumps and Calls
uint8_t my6507::JMP() { //Jump
    pc == addrAbs;
    return 0x00;
}

uint8_t my6507::JSR() { //Jump to Subroutine
    pc--;
    write(0x0100 + sp, (pc >> 8) & 0x00FF);
    sp--;
    write(0x0100 + sp, pc & 0x00FF);
    sp--;
    pc = addrAbs;
    return 0x00;
}

uint8_t my6507::RTS() { //Return from Subroutine
    sp++;
    pc = (uint16_t)read(0x0100 + sp);
    sp++;
    pc |= (uint16_t)read(0x0100 + sp) << 8;
    return 0x00;
}

//Branches
uint8_t my6507::BCC() { //Branch if Carry Clear              
    fetch();
    if (!getFlag(c)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

uint8_t my6507::BCS() { //Branch if Carry Set           
    fetch();
    if (getFlag(c)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

uint8_t my6507::BEQ() { //Branch if Equal                  
    fetch();
    if (getFlag(z)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

uint8_t my6507::BMI() { //Branch if Negative set                 
    fetch();
    if (getFlag(n)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

uint8_t my6507::BNE() { //Branch if Zero clear                 
    if (!getFlag(z)) { // I also made a change here...
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;    
    }
    return 0x00;
}

uint8_t my6507::BPL() { //Branch if Negative Clear                 
    if (!getFlag(n)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

uint8_t my6507::BVC() { //Branch if Overflow Clear                 
    if (!getFlag(v)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

uint8_t my6507::BVS() { //Branch if Overflow Set                 
    if (getFlag(v)) {
        cycles++;
        addrAbs = pc + addrRel;
        if ((addrAbs & 0xFF00) != (pc & 0xFF00)) cycles++;
        pc = addrAbs;   
    }
    return 0x00;
}

//Status Flag Changes
uint8_t my6507::CLC() { //Clear Carry Flag
    setFlag(c, 0x00);
    return 0x00;
}

uint8_t my6507::CLD() { //Clear Decimal Flag
    setFlag(d, 0x00);
    return 0x00;
}

uint8_t my6507::CLI() { //Clear Interupt Disable Flag
    setFlag(i, 0x00);
    return 0x00;
}

uint8_t my6507::CLV() { //Clear Overflow Flag
    setFlag(v, 0x00);
    return 0x00;
}

uint8_t my6507::SEC() { //Set Carry Flag
    setFlag(c, 0x01);
    return 0x00;
}

uint8_t my6507::SED() { //Set Decimal Flag
    setFlag(d, 0x01);
    return 0x00;
}

uint8_t my6507::SEI() { //Set Interup Disable Flag
    setFlag(c, 0x01);
    return 0x00;
}

//Illegal Opcodes
uint8_t my6507::XXX() {
    switch (opcode) {         
        case 0x1c:
        case 0x3c:
        case 0x5c:
        case 0x7c:
        case 0xdc:
        case 0xfc:
            return 0x01;
            break;
    }
    return 0;             
}

//System Functions
uint8_t my6507::BRK() { //Force an interupt *Not supported on 6507
    pc++;
    setFlag(i, 0x01);
    write(0x0100 + sp, (pc >> 8) & 0x00FF);
    sp--;
    write(0x0100 + sp, pc & 0x00FF);
    sp--;
    
    setFlag(b, 1);
    write(0x0100 + sp, status);
    sp--;
    setFlag(b, 0);

    pc = (uint16_t)read(0xFFFE) | ((uint16_t)read(0xFFFF) << 8);
    return 0x00;
}

uint8_t my6507::NOP() { //No Operation (This is also used to handle illegal opcodes there probably won't be 100% compatibility)
    switch (opcode) {
        case 0x1c:
        case 0x3c:
        case 0x5c:
        case 0x7c:
        case 0xdc:
        case 0xfc:
            return 0x01;
            break;
    }
    return 0;              
}

uint8_t my6507::RTI() { //Return From Interupt *Not supported on the 6507
    sp++;
    status = read(0x0100 + sp);
    status &= ~b;
    status &= ~u;

    sp++;
    pc = (uint16_t)read(0x0100 + sp);
    sp++;
    pc |= ((uint16_t)read(0x0100 + sp) << 8);
    return 0;
}

//External Inputs *None of these are supported on the 6507
void my6507::reset() { //Probably not supported on the 6507            
    a = 0x00;
    x = 0x00;
    y = 0x00;
    sp = 0xfd;
    status = 0x00 | u;
    
    addrAbs = 0xFFFC;
    uint16_t lo = read(addrAbs + 0);
    uint16_t hi = read(addrAbs + 1);
    pc = (hi << 8) | lo;

    fetched = 0x00;
    addrAbs = 0x0000;
    addrRel = 0x0000;
 
    cycles = 8;
}

void my6507::irq() { //Interupt Request *Not supported on the 6507
    if (getFlag(i) == 0) {
        write(0x0100 + sp, (pc >> 8) & 0x00FF);
        sp--;
        write(0x0100 + sp, pc & 0x00FF);
        sp--;

        setFlag(b, 0);
        setFlag(u, 1);
        setFlag(i, 1);
        write(0x0100 + sp, status);
        sp--;

        addrAbs = 0xFFFE;
        uint16_t lo = read(addrAbs);
        uint16_t hi = read(addrAbs + 1);
        pc = (hi << 8) | lo;
        cycles = 7;
    }
}

void my6507::nmi() { //Non-Maskable Interupt *Not supported on the 6507
    write(0x0100 + sp, (pc >> 8) & 0x00FF);     
    sp--;
    write(0x0100 + sp, pc & 0x00FF);
    sp--;
                                            
    setFlag(b, 0);
    setFlag(u, 1);
    setFlag(i, 1);
    write(0x0100 + sp, status);
    sp--;
                                            
    addrAbs = 0xFFFA;
    uint16_t lo = read(addrAbs);
    uint16_t hi = read(addrAbs + 1);
    pc = (hi << 8) | lo;                                                                                         
    cycles = 8;
}

#include "bus.h"

Bus::Bus() {
    // Clear RAM
    for (uint8_t &i : ram) i = 0x00;
    cpu.connectBus(this);
    cpu.pc = 0x1000;
}

Bus::~Bus() {
    
}

// Are writes to Cartridge data mirrored?
// rOrW may end up being unnecesary
// Don't refactor this funcition away
// Maybe to go through ROM and "pre-mirror" all r/w instructions
/* 
The Atari 2600's 6507 has a 13 bit address bus as opposed to the 6502's 16 bit
address bus. If the programmer requests an address outside of the addressable
range then that address will be translated to a physical address within the
13 bit range. The addresses that actually exist are "mirrored" across the
entire 16 bit range. Mirroring also occurs within the addressable range.
*/
uint16_t Bus::mirror(uint16_t addr, char rOrW) {
    // addr = $xyz0 (See docs/memoryMaps/mem_map_2.txt for more details)
    uint8_t x = (addr & 0xF000) >> 12;
    uint8_t y = (addr & 0x0F00) >> 8;
    uint8_t z = (addr & 0x00F0) >> 4;
    //printf("addr: %x, x: %x, y: %x, z: %x\n", addr, x, y, z);
    if (x % 2) return (addr & 0x1FFF);                            // ROM 
    if (z <= 7 && rOrW == 'r') return (addr & 0x003F);            // TIA Read
    if (z <= 7 && rOrW == 'w') return (addr & 0x003F);            // TIA Write
    if (y & 0x02) return (addr & 0x029F);                         // RIOT
    else return (addr & 0x00FF);                                  // RAM
}

void Bus::write(uint16_t addr, uint8_t data) {
    addr = Bus::mirror(addr, 'w');
    if (addr <= 0x003F)                          // TIA Writable Range
        return;
        //tia.write(addr, data);
    else if (addr >= 0x0080 && addr <= 0x00FF)  // RAM R/W Range
        ram[addr & 0x007F] = data;
    else if (addr >= 0x0280 && addr <= 0x029F)  // RIOT R/W Range
        return;
        //riot.write(addr & 0x001F, data);
    else                                        // Cartridge may contain extra RAM
        return;
        //cart.write(addr & 0x0FFF, data);
}

uint8_t Bus::read(uint16_t addr, bool bReadOnly) {
    addr = Bus::mirror(addr, 'r');
    if (addr <= 0x003F)                         // TIA Writable Range
        return 0;
        //return tia.read(addr, data);
    else if (addr >= 0x0080 && addr <= 0x00FF)  // RAM R/W Range
        return ram[addr & 0x007F];
    else if (addr >= 0x0280 && addr <= 0x029F)  // RIOT R/W Range
        return 0;
        //return riot.read(addr & 0x001F, data);
    else                                        // Cartridge
        return 0;
        //return cart.read(addr & 0x0FFF, data);
}

void Bus::setRom(const std::shared_ptr<Rom> &newRom) {
    rom = newRom;
}

void Bus::run() {
    uint32_t clockSpeed = 3579545; // Hz
    uint64_t ns = 1000000000 / clockSpeed;
    while (!emulationPaused) {
        auto now = std::chrono::high_resolution_clock::now();
        std::this_thread::sleep_for(
          std::chrono::nanoseconds(ns) -
          (std::chrono::high_resolution_clock::now() - now));
        //tia.clock();
        if (nSystemClockCounter % 3 == 0) cpu.clock();
        nSystemClockCounter++;
    }
}

void Bus::reset() {
    cpu.reset();
    nSystemClockCounter = 0;
}

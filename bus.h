#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <memory>
#include "MOS6502.h"
#include "rom.h"
#include <thread>
//#include "tia.h"

class Bus {
    public:
        Bus();
        ~Bus();

        // Devices on Bus
        // Should these really be public?
        my6507 cpu;
        // TIA tia;
        std::array<uint8_t, 0x80> ram; // 128 Byte of RAM
        std::shared_ptr<Rom> rom;
        
        // Bus Read and Write
        /* 
        Read and write signal doesn't need to be emulated because weather the CPU is reading or writing is implied by
        the funciton call 
        */
        uint16_t mirror(uint16_t addr, char rOrW); 
        void write(uint16_t addr, uint8_t data);
        uint8_t read(uint16_t addr, bool bReadOnly = false);
        

        // System Interface
        // void insertCartridge(const std::shared_ptr<Cartridge>& cartridge);
        void setRom(const std::shared_ptr<Rom> &newRom);
        void reset();
        void run();
        //void clock(); Can Probably delete this line

    private:
        bool emulationPaused = false;
        uint32_t nSystemClockCounter = 0;
};

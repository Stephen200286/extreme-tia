#include "rom.h"
#include <iostream>

// TODO add more functionallity to this like determing ROM size and bs type
Rom::Rom(const std::string &sFilePath) {
    std::ifstream ifs(sFilePath, std::ios::binary | std::ios::ate);
    if (!ifs) {
        // This probably should get replaced with a propper try catch block
        //std::cerr << sFilePath << " Not found\n";
        printf("File path not found\n");
        exit(1);
    }
    std::streamsize size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    if (size == 2048) { // 2kb roms are mirrored to 4kb
        data.resize(size*2);
        ifs.read(data.data(), size*2);
        std::memcpy(data.data()+size, data.data(), size);
    } else {
        data.resize(size);
        ifs.read(data.data(), size);
    }
    
    /*std::ofstream ofs("example.bin", std::ios::out | std::ios::binary);
    ofs.write(data.data(), data.size());
    ofs.close();*/ // Dumps rom
}

uint8_t Rom::read(uint16_t addr) {
    return data[addr];
}
        
void Rom::write(uint16_t addr, uint8_t data) {
    
}

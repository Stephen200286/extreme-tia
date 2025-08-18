#pragma once
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

class Rom {
    public:
        Rom(const std::string &sFilePath);
        uint8_t read(uint16_t addr);
        void write(uint16_t addr, uint8_t data);
    
    private:
        std::vector<char> data;
};

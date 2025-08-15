#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include "bus.h"
using namespace std;

void memTest(Bus atari) {
    ofstream writeTest("writeTest.csv");
    writeTest << "Instruction Address, Component Address, Component\n";
    for (uint32_t i = 0; i <= 0xFFFF; i++) {
        uint16_t physicalAddr = atari.mirror(i, 'w');
        string component = "";
        if (physicalAddr <= 0x003F) component = "TIA";
        else if (physicalAddr >= 0x0080 && physicalAddr <= 0x00FF) component = "RAM";
        else if (physicalAddr >= 0x0280 && physicalAddr <= 0x029F) component = "RIOT";
        else component = "Cartridge";
        writeTest << setfill('0') << setw(sizeof(uint16_t)*2) << hex << i << ','
                  //<< setfill('0') << setw(sizeof(uint16_t)*2) << hex << physicalAddr << ','
                  << setfill('0') << setw(sizeof(uint16_t)*2) << hex << atari.write(i, 0) << ','
                  << component << '\n';
    }
    writeTest.close();
    cout << "memTest called\n";
}

int main() {
    Bus atari;
    memTest(atari);
}

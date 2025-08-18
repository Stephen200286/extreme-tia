#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include "bus.h"
using namespace std;

int main(int argc, char *argv[]) {
    if (argc < 2) {
        cerr << "The path to an unzipped ROM is required\n";
        exit(1);
    }

    Bus atari;
    atari.setRom(std::make_shared<Rom>(argv[1]));
    atari.run();
}

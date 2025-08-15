ET_Machine: MOS6502.o bus.o main.o
	g++ -O3 MOS6502.o bus.o main.o -std=c++17

bus.o: bus.cpp
	g++ -c -O3 bus.cpp

MOS6502.o: MOS6502.cpp
	g++ -c -O3 MOS6502.cpp

main.o: main.cpp
	g++ -c -O3 main.cpp

clean:
	rm *.o

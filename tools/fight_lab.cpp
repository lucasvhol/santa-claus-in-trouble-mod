// scit_fight_lab [fights]: the table of TestFights alone (v117 against now, every kind, every level, three players).
#include "../tests/native_tests/fight_sim.hpp"
#include <cstdlib>
int main(int argc, char** argv) { FightTable(argc > 1 ? std::atoi(argv[1]) : 200); return 0; }

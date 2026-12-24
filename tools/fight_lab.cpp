// scit_fight_lab [fights]: the table of TestFights alone (v117 against now, every kind, every level, three players).
#include "../tests/native_tests/fight_sim.hpp"
#include <cstdlib>
// scit_fight_lab two [fights]: how much more a creature should take when two play, by difficulty.
#include <cstring>
int main(int argc, char** argv) {
    if (argc > 1 && !std::strcmp(argv[1], "two")) {
        const int fights = argc > 2 ? std::atoi(argv[2]) : 200;
        static const float kTry[] = { 1.f, 1.3f, 1.5f, 1.6f, 1.8f, 2.f };
        Duo2 r[4][6];
        std::vector<std::thread> work;
        for (int level = 0; level < 4; ++level) work.emplace_back([&, level] { for (int i = 0; i < 6; ++i) r[level][i] = FightForTwo(level, kTry[i], fights); });
        for (auto& w : work) w.join();
        for (int level = 0; level < 4; ++level) for (int i = 0; i < 6; ++i) std::printf("level %d, health x %.1f: the fight lasts %3.0f %% as long as alone, each is hurt %3.0f %% as much%s", level, double(kTry[i]), r[level][i].time * 100, r[level][i].hurt * 100, "\n");
        return 0;
    }
    FightTable(argc > 1 ? std::atoi(argv[1]) : 200);
    return 0;
}

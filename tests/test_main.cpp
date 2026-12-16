#include "test_harness.hpp"
#include <cstdio>

void runInputParserTests();
void runCombatFsmTests();
void runSimDeterminismTests();
void runRollbackNetTests();
void runUnityApiTests();

int main() {
    std::printf("=== Mythic Brawl C++ Test Suite ===\n");
    runInputParserTests();
    runCombatFsmTests();
    runSimDeterminismTests();
    runRollbackNetTests();
    runUnityApiTests();

    const int fails = mythic_test::failCount();
    const int checks = mythic_test::checkCount();
    std::printf("Checks executed: %d, Failures: %d\n", checks, fails);
    return (fails == 0) ? 0 : 1;
}

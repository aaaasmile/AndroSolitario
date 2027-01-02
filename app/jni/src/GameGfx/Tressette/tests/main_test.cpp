#include <exception>
#include <iostream>

void testBuildConfig();
void testCardSpec();
void testMazzo();
void testPlayersOnTable();
void testAlgSupport();
void testSearchAlpha();
void testAlgPlayer();
void testSignalRules();
void testMano();
void testGiocata();
void testScore();
void testGameActionRecorder();
void testGameActionReplayer();
void testMatch();

int main(int argc, char* argv[]) {
    std::cout << "=== Tressette Unit Tests Runner ===" << std::endl;

    try {
        testBuildConfig();
        testCardSpec();
        testMazzo();
        testPlayersOnTable();
        testAlgSupport();
        testSearchAlpha();
        testAlgPlayer();
        testSignalRules();
        testMano();
        testGiocata();
        testScore();
        testGameActionRecorder();
        testGameActionReplayer();
        testMatch();
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Test failed with unknown exception" << std::endl;
        return 1;
    }

    std::cout << "=== All tests PASSED ===" << std::endl;
    return 0;
}

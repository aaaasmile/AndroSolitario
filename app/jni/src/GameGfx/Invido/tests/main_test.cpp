#include <iostream>

void testCardSpec();
void testCardRegion();
void testMazzo();
void testPlayersOnTable();
void testMatch();
void testJson();
void testGameActionRecorder();
void testGameActionReplayer();
void testErrorInfo();
void testSettingsPersistence();
void testInvidoButtonTranslations();

int main(int argc, char* argv[]) {
    std::cout << "=== Invido Unit Tests Runner ===" << std::endl;

    try {
        testErrorInfo();
        testInvidoButtonTranslations();
        testSettingsPersistence();
        testJson();
        testGameActionRecorder();
        testGameActionReplayer();
        testCardSpec();
        testCardRegion();
        testMazzo();
        testPlayersOnTable();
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

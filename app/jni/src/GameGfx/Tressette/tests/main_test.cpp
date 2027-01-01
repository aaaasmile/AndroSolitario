#include <exception>
#include <iostream>

void testBuildConfig();

int main(int argc, char* argv[]) {
    std::cout << "=== Tressette Unit Tests Runner ===" << std::endl;

    try {
        testBuildConfig();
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

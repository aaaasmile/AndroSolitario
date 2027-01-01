#include <cassert>
#include <iostream>
#include <string>

#include "Config.h"

void testBuildConfig() {
    std::cout << "Running build config tests..." << std::endl;

    // TRESSETTEPRJ must select the Tressette version and settings folder
    assert(std::string(VERSION) == VERSION_TRESSETTE);
    assert(std::string(VERSION_HOME) == VERSION_TRESSETTE_HOME);

    std::cout << "Build config tests PASSED" << std::endl;
}

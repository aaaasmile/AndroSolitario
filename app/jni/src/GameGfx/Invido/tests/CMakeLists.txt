cmake_minimum_required(VERSION 3.20)

project(InvidoTests)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# Add debug information and disable optimizations for testing
if(NOT MSVC)
    add_compile_options(-g -O0)
    add_definitions(-D_DEBUG -DTRACEINSERVICE)
endif()

# SDL finding strategy: 
# If SDL3 target doesn't exist (standalone build), find it.
if(NOT TARGET SDL3::SDL3)
    find_package(SDL3 REQUIRED CONFIG PATHS "${CMAKE_SOURCE_DIR}/../../build/SDL" NO_DEFAULT_PATH)
endif()

# Correct paths relative to this CMakeLists.txt
set(TEST_INVIDO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(TEST_APP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../App)
set(TEST_APP_LIB ${CMAKE_CURRENT_SOURCE_DIR}/../../../Lib)

# Include directories for headers
include_directories(
    ${TEST_INVIDO_DIR}
    ${TEST_APP_DIR}
    ${SDL3_INCLUDE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../SDL_mixer/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../SDL_ttf/include
)

# Implementation files needed for linking
set(TEST_IMPL_SOURCES
    ${TEST_APP_DIR}/DeckType.cpp
    ${TEST_APP_DIR}/CardGfx.cpp
    ${TEST_APP_DIR}/CardStackGfx.cpp
    ${TEST_APP_DIR}/CardRegionGfx.cpp
    ${TEST_APP_DIR}/GameSettings.cpp
    ${TEST_APP_DIR}/Languages.cpp
    ${TEST_APP_DIR}/MusicManager.cpp
    ${TEST_APP_DIR}/ErrorInfo.cpp
    ${TEST_APP_DIR}/../UnixSys/UnixsysTrace.cpp
    ${TEST_INVIDO_DIR}/Core/GameActionRecorder.cpp
    ${TEST_INVIDO_DIR}/Core/GameActionReplayer.cpp
    ${TEST_INVIDO_DIR}/Core/AlgPlayerAuto.cpp
    ${TEST_APP_LIB}/Json/Json.cpp
    ${TEST_INVIDO_DIR}/Core/CardSpec.cpp
    ${TEST_INVIDO_DIR}/Core/Mazzo.cpp
    ${TEST_INVIDO_DIR}/Core/PlayersOnTable.cpp
    ${TEST_INVIDO_DIR}/Core/Player.cpp
    ${TEST_INVIDO_DIR}/Core/PlayerStatistic.cpp
    ${TEST_INVIDO_DIR}/Core/AlgPlayer.cpp
    ${TEST_INVIDO_DIR}/Core/InvidoCore.cpp
    ${TEST_INVIDO_DIR}/Core/Giocata.cpp
    ${TEST_INVIDO_DIR}/Core/Mano.cpp
    ${TEST_INVIDO_DIR}/Core/Partita.cpp
    ${TEST_INVIDO_DIR}/Core/MatchStateWithScore.cpp
)

set(TEST_SOURCES
    main_test.cpp
    test_languages.cpp
    test_settings.cpp
    test_error_info.cpp
    test_json.cpp
    test_recorder.cpp
    test_action_replayer.cpp
    test_card.cpp
    test_card_region.cpp
    test_mazzo.cpp
    test_playersontable.cpp
    test_match.cpp
    ${TEST_IMPL_SOURCES}
)

add_executable(${PROJECT_NAME} ${TEST_SOURCES})
get_filename_component(
    INVIDO_TEST_MATCH_FIXTURE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../matches/Invido-match-1015600.json_ref"
    ABSOLUTE
)
file(TO_CMAKE_PATH "${INVIDO_TEST_MATCH_FIXTURE}" INVIDO_TEST_MATCH_FIXTURE)
get_filename_component(
    INVIDO_TEST_SCORE_FIXTURE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../matches/Invido-match-issue_score.json_ref"
    ABSOLUTE
)
file(TO_CMAKE_PATH "${INVIDO_TEST_SCORE_FIXTURE}" INVIDO_TEST_SCORE_FIXTURE)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    DATA_PREFIX="data/"
    "INVIDO_TEST_MATCH_FIXTURE=\"${INVIDO_TEST_MATCH_FIXTURE}\""
    "INVIDO_TEST_SCORE_FIXTURE=\"${INVIDO_TEST_SCORE_FIXTURE}\""
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${TEST_INVIDO_DIR}
    ${TEST_APP_DIR}
)

target_link_libraries(${PROJECT_NAME}
    SDL3::SDL3
    SDL3_mixer::SDL3_mixer
    SDL3_ttf::SDL3_ttf
)

enable_testing()
add_test(NAME InvidoTests COMMAND ${PROJECT_NAME})

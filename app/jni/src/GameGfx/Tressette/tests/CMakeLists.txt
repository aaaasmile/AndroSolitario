cmake_minimum_required(VERSION 3.20)

project(TressetteTests)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

if(NOT MSVC)
    add_compile_options(-g -O0)
    add_definitions(-D_DEBUG -DTRACEINSERVICE)
endif()

set(TEST_TRESSETTE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(TEST_APP_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../App)
set(TEST_LIB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../Lib)

# Implementation files needed for linking
set(TEST_IMPL_SOURCES
    ${TEST_TRESSETTE_DIR}/Core/AlgPlayer.cpp
    ${TEST_TRESSETTE_DIR}/Core/AlgPlayerAuto.cpp
    ${TEST_TRESSETTE_DIR}/Core/AlgSupport.cpp
    ${TEST_TRESSETTE_DIR}/Core/CardSpec.cpp
    ${TEST_TRESSETTE_DIR}/Core/GameActionRecorder.cpp
    ${TEST_TRESSETTE_DIR}/Core/GameActionReplayer.cpp
    ${TEST_TRESSETTE_DIR}/Core/Giocata.cpp
    ${TEST_TRESSETTE_DIR}/Core/HiddenHands.cpp
    ${TEST_TRESSETTE_DIR}/Core/Mano.cpp
    ${TEST_TRESSETTE_DIR}/Core/MatchStateWithScore.cpp
    ${TEST_TRESSETTE_DIR}/Core/Mazzo.cpp
    ${TEST_TRESSETTE_DIR}/Core/Partita.cpp
    ${TEST_TRESSETTE_DIR}/Core/Player.cpp
    ${TEST_TRESSETTE_DIR}/Core/PlayersOnTable.cpp
    ${TEST_TRESSETTE_DIR}/Core/PlayerStatistic.cpp
    ${TEST_TRESSETTE_DIR}/Core/SearchAlpha/AlgABSolver.cpp
    ${TEST_TRESSETTE_DIR}/Core/SearchAlpha/Hand.cpp
    ${TEST_TRESSETTE_DIR}/Core/SearchAlpha/StateAB.cpp
    ${TEST_TRESSETTE_DIR}/Core/TressetteCore.cpp
    ${TEST_APP_DIR}/ErrorInfo.cpp
    ${TEST_APP_DIR}/../UnixSys/UnixsysTrace.cpp
    ${TEST_LIB_DIR}/Json/Json.cpp
)

set(TEST_SOURCES
    main_test.cpp
    test_build_config.cpp
    test_card.cpp
    test_mazzo.cpp
    test_playersontable.cpp
    test_algsupport.cpp
    test_searchalpha.cpp
    test_algplayer.cpp
    test_mano.cpp
    test_giocata.cpp
    test_score.cpp
    test_recorder.cpp
    test_action_replayer.cpp
    test_match.cpp
    ${TEST_IMPL_SOURCES}
)

add_executable(${PROJECT_NAME} ${TEST_SOURCES})

# The matches of the strong players are too slow without optimization
if(NOT MSVC)
    set_source_files_properties(
        ${TEST_TRESSETTE_DIR}/Core/SearchAlpha/AlgABSolver.cpp
        ${TEST_TRESSETTE_DIR}/Core/SearchAlpha/Hand.cpp
        ${TEST_TRESSETTE_DIR}/Core/SearchAlpha/StateAB.cpp
        PROPERTIES COMPILE_OPTIONS "-O2"
    )
endif()

# Recording of testSimpleMatch, replayed by testReplayMatch
get_filename_component(
    TRESSETTE_TEST_MATCH_FIXTURE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../matches/Tressette-match-1500.json_ref"
    ABSOLUTE
)
target_compile_definitions(${PROJECT_NAME} PRIVATE
    "TRESSETTE_TEST_MATCH_FIXTURE=\"${TRESSETTE_TEST_MATCH_FIXTURE}\""
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${TEST_TRESSETTE_DIR}
    ${TEST_APP_DIR}
)

target_link_libraries(${PROJECT_NAME} SDL3::SDL3)

# The app target copies the same dlls, but the tests can be built without it
if(CMAKE_SYSTEM MATCHES Windows AND CMAKE_HOST_WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/../../../MySys2_dlls/
            $<TARGET_FILE_DIR:${PROJECT_NAME}>/
        COMMENT "Copying dlls to build directory"
    )
endif()

enable_testing()
add_test(NAME TressetteTests COMMAND ${PROJECT_NAME})

cmake_minimum_required(VERSION 3.20)

if(INVIDOPRJ)
  add_compile_definitions(INVIDOPRJ)
endif()

if(TRESSETTEPRJ)
  add_compile_definitions(TRESSETTEPRJ)
endif()

if(SOLITARIOPRJ)
  add_compile_definitions(SOLITARIOPRJ)
endif()

# Don't mistake osx for unix
if(UNIX AND NOT ANDROID AND NOT APPLE AND NOT RISCOS)
  set(UNIX_SYS ON)
else()
  set(UNIX_SYS OFF)
endif()

# App program
set(SOURCES App/MusicManager.cpp
            App/AppGfx.cpp
            App/CardGfx.cpp
            App/CardRegionGfx.cpp
            App/CardStackGfx.cpp
            App/DeckType.cpp
            App/DeckLoader.cpp
            App/GameSettings.cpp
            App/GfxUtil.cpp
            App/Languages.cpp
            App/Main.cpp
            App/Fading.cpp
            App/ErrorInfo.cpp
            App/MenuMgr.cpp
            App/TraceService.cpp
            App/CurrentTime.cpp
            App/GameHelp.cpp
            CompGfx/LabelLinkGfx.cpp
            CompGfx/ButtonGfx.cpp
            CompGfx/ExpanderGfx.cpp
            CompGfx/BalloonGfx.cpp
            CompGfx/PopUpMenuGfx.cpp
            CompGfx/CheckBoxGfx.cpp
            CompGfx/ComboGfx.cpp
            CompGfx/MesgBoxGfx.cpp
            CompGfx/LabelGfx.cpp
            CompGfx/TextInputGfx.cpp
            CompGfx/KeyboardGfx.cpp)

if(INVIDOPRJ)
# Invido Sources
list(APPEND SOURCES
        GameGfx/Invido/Gfx/CreditsInvidoView.cpp
        GameGfx/Invido/Gfx/OptionsInvidoGfx.cpp
        GameGfx/Invido/Gfx/HighScoreInvidoGfx.cpp
        GameGfx/Invido/Gfx/GameSelectorInvido.cpp
        GameGfx/Invido/Core/AlgPlayer.cpp
        GameGfx/Invido/Core/CardSpec.cpp
        GameGfx/Invido/Core/GameActionRecorder.cpp
        GameGfx/Invido/Core/GameActionReplayer.cpp
        GameGfx/Invido/Core/AlgPlayerAuto.cpp
        Lib/Json/Json.cpp
        GameGfx/Invido/Core/Giocata.cpp
        GameGfx/Invido/Core/InvidoCore.cpp
        GameGfx/Invido/Gfx/InvidoGfx.cpp
        GameGfx/Invido/Core/Mano.cpp
        GameGfx/Invido/Core/MatchStateWithScore.cpp
        GameGfx/Invido/Core/Partita.cpp
        GameGfx/Invido/Core/Mazzo.cpp
        GameGfx/Invido/Core/Player.cpp
        GameGfx/Invido/Core/PlayersOnTable.cpp
        GameGfx/Invido/Core/PlayerStatistic.cpp
        GameGfx/Invido/Core/Probability.cpp)
endif()

if(TRESSETTEPRJ)
# Tressette Sources
list(APPEND SOURCES
        GameGfx/Tressette/Core/AlgPlayer.cpp
        GameGfx/Tressette/Core/AlgPlayerAuto.cpp
        GameGfx/Tressette/Core/AlgSupport.cpp
        GameGfx/Tressette/Core/CardSpec.cpp
        GameGfx/Tressette/Core/GameActionRecorder.cpp
        GameGfx/Tressette/Core/GameActionReplayer.cpp
        GameGfx/Tressette/Core/Giocata.cpp
        GameGfx/Tressette/Core/HiddenHands.cpp
        GameGfx/Tressette/Core/Mano.cpp
        GameGfx/Tressette/Core/MatchStateWithScore.cpp
        GameGfx/Tressette/Core/Mazzo.cpp
        GameGfx/Tressette/Core/Partita.cpp
        GameGfx/Tressette/Core/Player.cpp
        GameGfx/Tressette/Core/PlayersOnTable.cpp
        GameGfx/Tressette/Core/PlayerStatistic.cpp
        GameGfx/Tressette/Core/SearchAlpha/AlgABSolver.cpp
        GameGfx/Tressette/Core/SearchAlpha/Hand.cpp
        GameGfx/Tressette/Core/SearchAlpha/StateAB.cpp
        GameGfx/Tressette/Core/SignalRules.cpp
        GameGfx/Tressette/Core/TressetteCore.cpp
        GameGfx/Tressette/Gfx/CreditsTressetteView.cpp
        GameGfx/Tressette/Gfx/GameSelectorTressette.cpp
        GameGfx/Tressette/Gfx/HighScoreTressetteGfx.cpp
        GameGfx/Tressette/Gfx/OptionsTressetteGfx.cpp
        GameGfx/Tressette/Gfx/TressetteGfx.cpp
        GameGfx/Tressette/Gfx/TressetteSettings.cpp
        Lib/Json/Json.cpp)
endif()

if(SOLITARIOPRJ)
# Solitario Sources
list(APPEND SOURCES
        GameGfx/Solitario/CreditsSolitarioView.cpp
        GameGfx/Solitario/OptionsSolitarioGfx.cpp
        GameGfx/Solitario/HighScoreSolitarioGfx.cpp
        GameGfx/Solitario/GameSelectorSolitario.cpp
        GameGfx/Solitario/SolitarioGfx.cpp)
endif()

if (${UNIX_SYS})
    set(SOURCES2 UnixSys/UnixsysTrace.cpp)
endif()

add_executable(${PROJECT_NAME} ${SOURCES} ${SOURCES2})

if(TRESSETTEPRJ AND NOT MSVC)
    # The moves of the computer players are too slow without optimization
    set_source_files_properties(
        GameGfx/Tressette/Core/SearchAlpha/AlgABSolver.cpp
        GameGfx/Tressette/Core/SearchAlpha/Hand.cpp
        GameGfx/Tressette/Core/SearchAlpha/StateAB.cpp
        PROPERTIES COMPILE_OPTIONS "-O2"
    )
endif()

function(add_runtime_asset_copy target)
    set(asset_source_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../src/main/assets")
    set(asset_destination_dir "$<TARGET_FILE_DIR:${target}>/data")

    if(INVIDOPRJ)
        set(game_asset_dir "invido")
    elseif(TRESSETTEPRJ)
        set(game_asset_dir "tressette")
    else()
        set(game_asset_dir "solitario")
    endif()

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${asset_source_dir}/decks" "${asset_destination_dir}/decks"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${asset_source_dir}/music" "${asset_destination_dir}/music"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${asset_source_dir}/images" "${asset_destination_dir}/images"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${asset_source_dir}/font" "${asset_destination_dir}/font"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${asset_source_dir}/${game_asset_dir}"
            "${asset_destination_dir}/${game_asset_dir}"
        COMMENT "Copying shared and ${game_asset_dir} assets to build directory"
    )
endfunction()

target_include_directories(${PROJECT_NAME} PRIVATE App . GameGfx CompGfx)
target_compile_definitions(${PROJECT_NAME} PRIVATE DATA_PREFIX="data/")

if(CMAKE_SYSTEM MATCHES Windows)
    message(STATUS "Target system is Windows: " ${CMAKE_SYSTEM} " MySys: " ${CMAKE_HOST_WIN32})
    # Configure the .rc file for windows
    set(ICON_PATH "${CMAKE_SOURCE_DIR}/assets/icons/tressette.ico")
    set(PROJECT_COMPANY "IgorRun for Invido.it")
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows_icon.rc.in
        ${CMAKE_BINARY_DIR}/windows_icon.rc
        @ONLY
    )
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        # General C/C++ optimizations
        message(STATUS "=> Building in RELEASE mode")
        add_compile_options(
            -O3           # Maximum optimization
            -DNDEBUG      # Disable debug code
            -flto         # Link-time optimization
        )
    else()
      target_compile_options(${PROJECT_NAME} PRIVATE $<$<NOT:$<C_COMPILER_ID:MSVC>>:-Wunused -g -O0>)
    endif()
    if(CMAKE_HOST_WIN32)
        message(STATUS "*** > OK MySys on Windows is a supported target, source dir is ${CMAKE_SOURCE_DIR}") 
        # all following commands are additions, specific for the target MySys, to previous definitions
        target_sources(${PROJECT_NAME} PRIVATE mysys2/Util-mysys.cpp)
        target_sources(${PROJECT_NAME} PRIVATE ${CMAKE_BINARY_DIR}/windows_icon.rc)
        if(CMAKE_BUILD_TYPE STREQUAL "Release")
          target_compile_definitions(${PROJECT_NAME} PRIVATE TRACEINSERVICE)
          target_link_options(${PROJECT_NAME} PRIVATE -mwindows)
        else()
          target_compile_definitions(${PROJECT_NAME} PRIVATE _DEBUG TRACEINSERVICE)
        endif()
        target_include_directories(${PROJECT_NAME} PRIVATE ../SDL/include ../SDL_image/include ../SDL_mixer/include ../SDL_ttf/include)
        set(SDL3_DIR "../../../build/SDL")
        # not needed to set: SDL3_image_DIR SDL3_mixer_DIR SDL3_ttf_DIR and find_package for SDL3_image, SDL3_mixer and SDL3_ttf 
        find_package(SDL3 REQUIRED)
        target_link_libraries(${PROJECT_NAME}
            SDL3::SDL3
            SDL3_image::SDL3_image
            SDL3_mixer::SDL3_mixer  
            SDL3_ttf::SDL3_ttf
        )
        set_target_properties(${PROJECT_NAME} PROPERTIES
            OUTPUT_NAME "${PROJECT_NAME}"
            DEBUG_POSTFIX ".debug"
            RELEASE_POSTFIX ""
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
        )
        add_runtime_asset_copy(${PROJECT_NAME})
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
          COMMAND ${CMAKE_COMMAND} -E copy_directory
              ${CMAKE_CURRENT_SOURCE_DIR}/../../../../MySys2_dlls/
              $<TARGET_FILE_DIR:${PROJECT_NAME}>/
          COMMENT "Copying dlls to build directory"
        )
    endif()
else()
  if(CMAKE_SYSTEM MATCHES ".*WSL2.*" OR CMAKE_SYSTEM MATCHES ".*microsoft.*")
        message(STATUS "Target system is WSL2: " ${CMAKE_SYSTEM})
        set(CMAKE_CXX_STANDARD 11)
        set(CMAKE_CXX_STANDARD_REQUIRED ON)
        set(CMAKE_CXX_EXTENSIONS OFF)
        message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
        message(STATUS "C++ compiler ID: ${CMAKE_CXX_COMPILER_ID}")
        message(STATUS "C++ compiler version: ${CMAKE_CXX_COMPILER_VERSION}")
        target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_11)
        target_compile_options(${PROJECT_NAME} PRIVATE -std=c++11)
        target_compile_options(${PROJECT_NAME} PRIVATE $<$<NOT:$<C_COMPILER_ID:MSVC>>:-Wunused -g -O0>)
        target_include_directories(${PROJECT_NAME} PRIVATE ../SDL/include ../SDL_image/include ../SDL_mixer/include ../SDL_ttf/include)
        target_compile_definitions(${PROJECT_NAME} PRIVATE TRACEINSERVICE _DEBUG WSL2_BUILD)
        ## use SDL from this compiled project
        set(SDL3_DIR "../../../build/SDL")
        # not needed to set: SDL3_image_DIR SDL3_mixer_DIR SDL3_ttf_DIR and find_package for SDL3_image, SDL3_mixer and SDL3_ttf 
        find_package(SDL3 REQUIRED)
        target_link_libraries(${PROJECT_NAME}
            SDL3::SDL3
            SDL3_image::SDL3_image
            SDL3_mixer::SDL3_mixer  
            SDL3_ttf::SDL3_ttf
        )
        # Add any WSL2-specific configurations here
        # Set a new output name and different postfixes for Debug/Release builds
        set_target_properties(${PROJECT_NAME} PROPERTIES
            OUTPUT_NAME "${PROJECT_NAME}"
            DEBUG_POSTFIX ".debug"
            RELEASE_POSTFIX ""
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
        )
        add_runtime_asset_copy(${PROJECT_NAME})
  else()
    if(CMAKE_SYSTEM MATCHES ".*Emscripten.*")
      message(STATUS "** SRC Target system is: ${CMAKE_SYSTEM} build SDL is: ${CMAKE_BINARY_DIR}/SDL")
      target_include_directories(${PROJECT_NAME} PRIVATE ../SDL/include ../SDL_image/include ../SDL_mixer/include ../SDL_ttf/include)
      set(SDL3_DIR "${CMAKE_BINARY_DIR}/SDL")
      # not needed to set: SDL3_image_DIR SDL3_mixer_DIR SDL3_ttf_DIR and find_package for SDL3_image, SDL3_mixer and SDL3_ttf 
      find_package(SDL3 REQUIRED)
      target_link_libraries(${PROJECT_NAME}
          SDL3::SDL3
          SDL3_image::SDL3_image
          SDL3_mixer::SDL3_mixer  
          SDL3_ttf::SDL3_ttf
      )
      # NOTE: I am using MyRelease because in Release the SDL_ttf doesn't show emoj fonts
      if(CMAKE_BUILD_TYPE STREQUAL "MyRelease")
        message(STATUS "** Building Myrelease for: " ${CMAKE_SYSTEM})
        target_compile_definitions(${PROJECT_NAME} PRIVATE TRACEINSERVICE)
        target_compile_options(${PROJECT_NAME} PRIVATE
            -O3
            -DNDEBUG      
            -flto         
        )
        # note the SHELL syntax for the -s parameter
        target_link_options(${PROJECT_NAME} PRIVATE
            -O3
            --bind
            "SHELL:-s ASSERTIONS=0"
            "SHELL:-s GL_ASSERTIONS=0"
            "SHELL:-s GL_DEBUG=0"
            "SHELL:-s INITIAL_MEMORY=67108864"  
            "SHELL:-s MAXIMUM_MEMORY=2147483648"
            "SHELL:-s SAFE_HEAP=0"
            "SHELL:-s STACK_OVERFLOW_CHECK=0"
            "SHELL:-s ALLOW_MEMORY_GROWTH=1"
            "SHELL:--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/../../src/main/assets@/data"
        )
      else()
        target_compile_definitions(${PROJECT_NAME} PRIVATE TRACEINSERVICE _DEBUG)
        target_compile_options(${PROJECT_NAME} PRIVATE $<$<NOT:$<C_COMPILER_ID:MSVC>>:-Wunused -g -O0>)
        set_target_properties(${PROJECT_NAME} PROPERTIES
          LINK_FLAGS "--preload-file=${CMAKE_CURRENT_SOURCE_DIR}/../../src/main/assets@/data --bind -s ALLOW_MEMORY_GROWTH=1"
        )
      endif()
      # Add any Emscripten-specific configurations here
      # Set a new output name and different postfixes for Debug/Release builds
      set_target_properties(${PROJECT_NAME} PROPERTIES
          OUTPUT_NAME "${PROJECT_NAME}_${PROJECT_VERSION}"
          DEBUG_POSTFIX ".debug"
          RELEASE_POSTFIX ""
          RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
      )
      add_compile_options(-s BUILD_AS=PROJECT_${PROJECT_VERSION})
      # copy the web page of the selected game (src/emscripten/<solitario|invido>) in build/bin
      message(STATUS "Current source dir: ${CMAKE_CURRENT_SOURCE_DIR}")
      add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/../../src/emscripten/${PROJECT_NAME}/
            $<TARGET_FILE_DIR:${PROJECT_NAME}>
        COMMENT "Copying stuff for web"
      )
    else()
      # Note on Android: it is built using gradle and mk files, so no cmake section here
      message(STATUS "=> TODO add cmake support please this Target: " ${CMAKE_SYSTEM})
    endif()  
  endif()
endif()

option(BUILD_INVIDO_TESTS "Build Invido unit tests" OFF)

if(BUILD_INVIDO_TESTS)
  add_subdirectory(GameGfx/Invido/tests)
endif()

option(BUILD_TRESSETTE_TESTS "Build Tressette unit tests" OFF)

if(BUILD_TRESSETTE_TESTS)
  add_subdirectory(GameGfx/Tressette/tests)
endif()

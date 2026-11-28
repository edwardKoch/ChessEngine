cmake_minimum_required(VERSION 3.20)
project(ChessEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Sanitizer option
option(ENABLE_SANITIZERS "Enable Address and Undefined sanitizers" OFF)
if(ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

# Automatically download and build SFML using FetchContent if not found locally
include(FetchContent)

set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# Prevent re-downloading/re-configuring FetchContent dependencies if already populated
if(EXISTS "${CMAKE_CURRENT_BINARY_DIR}/_deps/sfml-subbuild")
    set(FETCHCONTENT_FULLY_DISCONNECTED ON CACHE BOOL "" FORCE)
endif()

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        2.6.1
)

# Integrate Catch2 v3 using FetchContent
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.5.2
)

FetchContent_MakeAvailable(SFML Catch2)

# Collect all source files for main engine (excluding tests)
file(GLOB_RECURSE CORE_SOURCES "src/core/*.cpp" "src/pieces/*.cpp" "src/ui/*.cpp" "src/tests/PerfTest.cpp" "src/main.cpp")
file(GLOB_RECURSE CORE_HEADERS "src/*.h")

# Add include directories
include_directories(src src/pieces src/core src/ui src/tests)

# Add executable target (suppress warnings on SFML via SYSTEM includes or targets)
add_executable(ChessEngine ${CORE_SOURCES} ${CORE_HEADERS})

# Link SFML libraries (using SYSTEM includes where possible or standard linking)
target_link_libraries(ChessEngine PRIVATE sfml-graphics sfml-window sfml-system)

# Create test executable ChessEngineTests without SFML
file(GLOB_RECURSE TEST_SOURCES "src/tests/unit/*.cpp")
file(GLOB_RECURSE TEST_CORE_SOURCES "src/core/*.cpp" "src/pieces/*.cpp")
list(REMOVE_ITEM TEST_CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/core/Game.cpp") # Exclude Game if it links UI/SFML

add_executable(ChessEngineTests 
    ${TEST_SOURCES}
    ${TEST_CORE_SOURCES}
)
target_include_directories(ChessEngineTests PRIVATE src src/pieces src/core src/tests)
target_link_libraries(ChessEngineTests PRIVATE Catch2::Catch2WithMain)


# Copy resources directory to build output directory so graphical assets load correctly
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources")
    add_custom_command(TARGET ChessEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:ChessEngine>/resources"
        COMMENT "Copying resources directory to output directory"
    )
    add_custom_command(TARGET ChessEngineTests POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:ChessEngineTests>/resources"
        COMMENT "Copying resources directory to output directory for tests"
    )
endif()

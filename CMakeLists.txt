cmake_minimum_required(VERSION 4.0)
project(CMakeSFMLProject LANGUAGES CXX)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "Minimum policy version for all subprojects")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

add_library(common INTERFACE)
target_compile_features(common INTERFACE cxx_std_17)
target_compile_options(common INTERFACE
  $<$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>,$<CXX_COMPILER_ID:GNU>>: -Wall>
  $<$<CXX_COMPILER_ID:MSVC>: /W4>
)

add_executable(tappa01 tappa01/main.cpp)
add_executable(tappa02 tappa02/main.cpp)
add_executable(tappa03 tappa03/main.cpp)
add_executable(tappa04 tappa04/main.cpp)
add_executable(tappa05 tappa05/main.cpp)
add_executable(tappa06 tappa06/main.cpp)
add_executable(tappa07 tappa07/main.cpp)
add_executable(tappa08 tappa08/main.cpp)
add_executable(tappa09 tappa09/main.cpp)

target_link_libraries(tappa01 PRIVATE SFML::Graphics common)
target_link_libraries(tappa02 PRIVATE SFML::Graphics common)
target_link_libraries(tappa03 PRIVATE SFML::Graphics common)
target_link_libraries(tappa04 PRIVATE SFML::Graphics common)
target_link_libraries(tappa05 PRIVATE SFML::Graphics common)
target_link_libraries(tappa06 PRIVATE SFML::Graphics common)
target_link_libraries(tappa07 PRIVATE SFML::Graphics common)
target_link_libraries(tappa08 PRIVATE SFML::Graphics common)
target_link_libraries(tappa09 PRIVATE SFML::Graphics common)
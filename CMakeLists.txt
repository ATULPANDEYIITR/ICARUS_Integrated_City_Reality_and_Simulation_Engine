cmake_minimum_required(VERSION 3.20)

project(ICARUS VERSION 1.0.0 DESCRIPTION "Integrated City Reality and Simulation Engine" LANGUAGES CXX)

option(ICARUS_ENABLE_SANITIZERS "Enable address and undefined-behaviour sanitizers" OFF)

add_library(icarus_warnings INTERFACE)
if(MSVC)
    target_compile_options(icarus_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(icarus_warnings INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_library(icarus_engine
    src/csv.cpp
    src/scenario.cpp
    src/simulation.cpp
    src/report.cpp
)
target_include_directories(icarus_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(icarus_engine PRIVATE icarus_warnings)
target_compile_features(icarus_engine PUBLIC cxx_std_17)
set_target_properties(icarus_engine PROPERTIES CXX_EXTENSIONS OFF)

add_executable(icarus src/main.cpp)
target_link_libraries(icarus PRIVATE icarus_engine icarus_warnings)
set_target_properties(icarus PROPERTIES CXX_EXTENSIONS OFF)

if(ICARUS_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(icarus_warnings INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(icarus_warnings INTERFACE -fsanitize=address,undefined)
endif()
target_compile_definitions(icarus PRIVATE ICARUS_VERSION="${PROJECT_VERSION}")

include(CTest)
if(BUILD_TESTING)
    add_executable(icarus_tests tests/test_engine.cpp)
    target_link_libraries(icarus_tests PRIVATE icarus_engine icarus_warnings)
    set_target_properties(icarus_tests PROPERTIES CXX_EXTENSIONS OFF)
    target_compile_definitions(icarus_tests PRIVATE ICARUS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/demo")
    add_test(NAME engine_unit_tests COMMAND icarus_tests)
    add_test(
        NAME cli_smoke_test
        COMMAND icarus --scenario-dir "${CMAKE_CURRENT_SOURCE_DIR}/data/demo" --steps 24 --start-hour 6
                --output "${CMAKE_CURRENT_BINARY_DIR}/smoke-report.json"
    )
    set_tests_properties(cli_smoke_test PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

install(TARGETS icarus RUNTIME DESTINATION bin)

# Request the minimum version of CMake
cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

# Define the project
project(test)  # Cambia 'MyProject' al nombre de tu proyecto

set(CMAKE_CXX_FLAGS_DEBUG "-g --coverage")

find_package(nlohmann_json 3.2.0 REQUIRED)

# Include headers project
include_directories(${CMAKE_SOURCE_DIR}/../include)

# Collect tests
file(GLOB TESTS_FILES ${CMAKE_CURRENT_SOURCE_DIR}/unit/*.cpp)
file(GLOB SRC_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/libsta/src/supplies_module.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/libsta/src/alert_module.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/libsta/src/emergency_module.cpp
)

# Add executable for unit tests
add_executable(test_${PROJECT_NAME} ${TESTS_FILES} ${SRC_FILES})

# Link with gtest headers
target_link_directories(test_${PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/external/googletest/googletest/src)

# Link with gtest and other libraries
target_link_libraries(test_${PROJECT_NAME} gtest nlohmann_json::nlohmann_json rocksdb)

# Include gtest headers
target_include_directories(test_${PROJECT_NAME} PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/libdyn/include
    ${CMAKE_CURRENT_SOURCE_DIR}/../lib/libsta/include
)

# Coverage
if (RUN_COVERAGE)
    message("Coverage enabled")

    find_program(LCOV_PATH lcov)
    if (NOT LCOV_PATH)
        message(FATAL_ERROR "lcov not found! Aborting...")
    endif()

    find_program(GCOV_PATH gcov)
    if (NOT GCOV_PATH)
        message(FATAL_ERROR "gcov not found! Aborting...")
    endif()

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g --test-coverage --coverage")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lgcov --coverage")
    set(LCOV_REMOVE_EXTRA "'*/external/*' '*/build/*' '*/tests/*' '*/usr/*'")
    #set(LCOV_REMOVE_EXTRA "'*/external/*'")
    #set(LCOV_REMOVE_EXTRA "'*/build/*'")
    #set(LCOV_REMOVE_EXTRA "'*/usr/*'")
    #set(LCOV_REMOVE_EXTRA "'*/test/*'")
endif()

enable_testing()

# Add tests
add_test(NAME test_${PROJECT_NAME} COMMAND test_${PROJECT_NAME})
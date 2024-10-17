cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

project(
  "HPCPP"
  VERSION 1.0.0
  DESCRIPTION "High Performance C++"
  LANGUAGES CXX 
)

include(CTest)
enable_testing()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(WITH_BENCHMARK_TOOLS OFF)
set(WITH_TOOLS OFF)
set(WITH_TESTS OFF)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)


include_directories(include)

include(FetchContent)

set(GTEST_GIT_URL         "https://github.com/google/googletest.git"  )
set(ROCKSDB_GIT_URL       "https://github.com/facebook/rocksdb.git"   )
set(NLOHMANN_JSON_GIT_URL "https://github.com/nlohmann/json.git"      )
set(CPP_HTTPLIB_GIT_URL   "https://github.com/yhirose/cpp-httplib.git")
set(BCRYPT_GIT_URL        "https://github.com/rg3/bcrypt.git"         )
set(GDAL_GIT_URL          "https://github.com/OSGeo/gdal.git"         )
set(OPENCV_GIT_URL        "https://github.com/opencv/opencv.git"      )


FetchContent_Declare(
  googletest
  GIT_REPOSITORY ${GTEST_GIT_URL}
  GIT_TAG release-1.12.0
)

FetchContent_Declare(
  rocksdb
  GIT_REPOSITORY ${ROCKSDB_GIT_URL}
  GIT_TAG v9.0.0
)

FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY ${NLOHMANN_JSON_GIT_URL}
  GIT_TAG v3.11.2
)

FetchContent_Declare(
  cpp_httplib
  GIT_REPOSITORY ${CPP_HTTPLIB_GIT_URL}
  GIT_TAG v0.15.3
)

FetchContent_Declare(
  libbcrypt
  GIT_REPOSITORY ${BCRYPT_GIT_URL}
  GIT_TAG master  # Puedes especificar una versión o rama si es necesario
)

#OpenCV
find_package(OpenCV)
if(OpenCV_FOUND)
    set(OpenCV_LIBS opencv_core opencv_imgproc opencv_highgui opencv_imgcodecs)
else()
  message(STATUS "OpenCV not found in the system, fetching from GitHub")
  FetchContent_Declare(
  opencv
  GIT_REPOSITORY ${OPENCV_GIT_URL}
  GIT_TAG 4.5.3
  )
  FetchContent_MakeAvailable(opencv)
  set(OpenCV_DIR ${opencv_SOURCE_DIR})
  find_package(OpenCV REQUIRED)
endif()
include_directories(${OpenCV_INCLUDE_DIRS})

#GDAL
find_package(GDAL)
if (GDAL_FOUND)
    message(STATUS "GDAL found in the system")
    set(GDAL_LIB GDAL::GDAL)
    include_directories(${GDAL_INCLUDE_DIRS})
else()
    message(STATUS "GDAL not found in the system, fetching from GitHub")
    FetchContent_Declare(
    gdal
    GIT_REPOSITORY ${GDAL_GIT_URL}
    GIT_TAG v3.3.0
    )
    FetchContent_MakeAvailable(gdal)
    set(GDAL_DIR ${gdal_SOURCE_DIR})
endif()

# ZLIB
find_package(ZLIB REQUIRED)
if (ZLIB_FOUND)
    include_directories(${ZLIB_INCLUDE_DIRS})
endif()


FetchContent_MakeAvailable(googletest    )
FetchContent_MakeAvailable(rocksdb       )
FetchContent_MakeAvailable(nlohmann_json ) 
FetchContent_MakeAvailable(cpp_httplib   )
FetchContent_MakeAvailable(libbcrypt     )



execute_process(COMMAND make -C ${libbcrypt_SOURCE_DIR})

file(GLOB_RECURSE SOURCES "src/server.cpp"    )
file(GLOB CLIENT_SOURCES  "src/client.cpp"    )
file(GLOB DBM_SOURCES     "src/db_manager.cpp")

add_executable(${PROJECT_NAME} ${SOURCES})
add_executable(client ${CLIENT_SOURCES}  )
add_executable(db_manager ${DBM_SOURCES} )

add_subdirectory(lib/libsta         )
add_subdirectory(lib/libdyn         )
add_subdirectory(lib/cppSocket      )
add_subdirectory(lib/cannyEdgeFilter)


target_include_directories(${PROJECT_NAME} PUBLIC ${rocksdb_SOURCE_DIR}/include    )
target_include_directories(${PROJECT_NAME} PUBLIC ${cpp_httplib_SOURCE_DIR}/include)
target_include_directories(${PROJECT_NAME} PUBLIC lib/libsta/include               )
target_include_directories(${PROJECT_NAME} PUBLIC lib/libdyn/include               )
target_include_directories(${PROJECT_NAME} PUBLIC lib/cannyEdgeFilter/include      )
target_include_directories(${PROJECT_NAME} PUBLIC lib/cppSocket/include            )
target_include_directories(${PROJECT_NAME} PUBLIC ${libbcrypt_SOURCE_DIR}          )



target_link_libraries(${PROJECT_NAME} PUBLIC StatiCLib DynamiCLib SocketWrapper)
target_link_libraries(${PROJECT_NAME} PRIVATE rocksdb                          )
target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json                    )
target_link_libraries(${PROJECT_NAME} PRIVATE httplib gflags                   )
target_link_libraries(${PROJECT_NAME} PUBLIC ${libbcrypt_SOURCE_DIR}/bcrypt.a  )
target_link_libraries(${PROJECT_NAME} PUBLIC cannyEdge                         )



target_include_directories(client PUBLIC ${rocksdb_SOURCE_DIR}/include)
target_include_directories(client PUBLIC lib/libsta/include           )
target_include_directories(client PUBLIC lib/libdyn/include           )
target_link_libraries     (client PRIVATE ${ZLIB_LIBRARIES}           )



target_link_libraries(client PRIVATE rocksdb          )
target_link_libraries(client PRIVATE nlohmann_json    )
target_link_libraries(client PRIVATE ${ZLIB_LIBRARIES})


target_include_directories(db_manager PUBLIC ${libbcrypt_SOURCE_DIR}                 )
target_link_libraries     (db_manager PUBLIC rocksdb ${libbcrypt_SOURCE_DIR}/bcrypt.a)

#target_link_libraries(db_manager PRIVATE rocksdb)


# OpenMP
find_package(OpenMP)
if(OpenMP_CXX_FOUND)
    target_link_libraries(${PROJECT_NAME} PUBLIC OpenMP::OpenMP_CXX)
else()
    message(FATAL_ERROR "OpenMP not found")
endif()

#if (RUN_TESTS EQUAL 1 OR RUN_COVERAGE EQUAL 1)
#    add_subdirectory(test)
#
#    # Link Google Test to the test executable
#    add_executable(unit_tests ${TEST_SOURCES})
#    target_link_libraries(unit_tests PUBLIC gtest_main gmock_main)
#    target_include_directories(unit_tests PUBLIC ${gtest_SOURCE_DIR}/include ${gmock_SOURCE_DIR}/include)
#
#    # Add the tests to be run by CTest
#    include(GoogleTest)
#    gtest_discover_tests(unit_tests)
#endif()

if (RUN_TESTS EQUAL 1 OR RUN_COVERAGE EQUAL 1)
    add_subdirectory(test)
endif()





include(CTest)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        release-1.12.0
)
FetchContent_MakeAvailable(googletest)
add_library(GTest::GTest INTERFACE IMPORTED)
target_link_libraries(GTest::GTest INTERFACE gtest_main)

include_directories(${PROJECT_SOURCE_DIR}/include/)
link_directories(coordinate_conversion_test PRIVATE ${CMAKE_BINARY_DIR})
link_libraries(GTest::GTest model)

add_executable(move_tests moveTests.cpp)
add_executable(legal_move_tests legalMoveTests.cpp)
add_executable(complex_tests complexTests.cpp)

add_test("Move making and unmaking tests" move_tests)
add_test("Piece moves tests" legal_move_tests)
add_test("Complex game scenarios" complex_tests)
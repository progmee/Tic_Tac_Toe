include(FetchContent)

FetchContent_Declare(doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG v2.5.3
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(doctest)

add_executable(tictactoe-tests
    main.cpp
    board_test.cpp
    ai_test.cpp
)

target_link_libraries(tictactoe-tests PRIVATE
    tictactoe-core
    doctest::doctest
)

# builds/ holds shippable artifacts; the test binary stays in the build tree
set_target_properties(tictactoe-tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

# Registers every TEST_CASE with CTest individually
list(APPEND CMAKE_MODULE_PATH ${doctest_SOURCE_DIR}/scripts/cmake)
include(doctest)
doctest_discover_tests(tictactoe-tests)

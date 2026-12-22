// The only translation unit that generates doctest's main(); every other test
// file just includes the header.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

add_executable(tinti_test test_theory.cpp test_arp.cpp test_loop.cpp)
target_link_libraries(tinti_test PRIVATE tinti_core doctest::doctest_with_main)
add_test(NAME core COMMAND tinti_test)
add_test(NAME render COMMAND tinti-render --chord 57,60,64 --bars 4 --out ${CMAKE_CURRENT_BINARY_DIR}/render.mid)

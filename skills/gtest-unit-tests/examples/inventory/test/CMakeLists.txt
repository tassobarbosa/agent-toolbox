include(GoogleTest)

# Header-only mocks, fakes and matchers shared by all test executables.
add_library(test_utils INTERFACE)
target_include_directories(test_utils INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/utils)
target_link_libraries(test_utils INTERFACE GTest::gmock)

function(add_unit_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE inventory test_utils GTest::gmock_main)
    target_compile_features(${name} PRIVATE cxx_std_20)
    gtest_discover_tests(${name})
endfunction()

add_unit_test(InventoryTest InventoryTest.cpp)

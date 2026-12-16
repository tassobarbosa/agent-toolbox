# CMake integration

Goal: register the new test file so it builds and runs under CTest, matching whatever the
project already does. Only the *test* build files are touched.

## 1. Detect the project's style

Look at `test/CMakeLists.txt` (or `tests/`, `unittests/`), in this order:

| Signal in existing CMake | Style | What to do |
|---|---|---|
| One `add_executable(<X>Test <X>Test.cpp ...)` per test file, each followed by `gtest_discover_tests` / `add_test` | **one-per-file** | Copy the block for the nearest sibling test and adapt the names. |
| A single `add_executable(unit_tests ...)` or `target_sources(unit_tests PRIVATE ...)` with a list of `*Test.cpp` | **single-target** | Append the new file to the list, keeping alphabetical order if the list is sorted. |
| `file(GLOB ... *Test.cpp)` / `GLOB_RECURSE` | **glob** | Nothing to add; re-run configure so the glob picks it up (`cmake -S . -B build`). |
| A helper function/macro like `add_unit_test(name srcs...)` | **helper** | Call the helper exactly like its neighbours. |
| No test CMake at all | **bootstrap** | Create `test/CMakeLists.txt` as below and add `add_subdirectory(test)` guarded by `BUILD_TESTING` to the root. |

Check how the project links the code under test: a library target (`target_link_libraries(... inventory)`),
or directly compiling the `.cpp` (`add_executable(X XTest.cpp ../src/X.cpp)`). Follow it.

Check how GoogleTest is obtained (`find_package(GTest)`, `FetchContent`, Conan, vcpkg, a
vendored `third_party/googletest`). Do not add a second mechanism.

## 2. Fallback: one executable per test file

Used when bootstrapping or when the project has no discernible convention.

`test/CMakeLists.txt`:

```cmake
include(GoogleTest)

# Shared test utilities (mocks, fakes, matchers) — header-only.
add_library(test_utils INTERFACE)
target_include_directories(test_utils INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/utils)
target_link_libraries(test_utils INTERFACE GTest::gmock)

function(add_unit_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE <production_lib> test_utils GTest::gmock_main)
    target_compile_features(${name} PRIVATE cxx_std_20)
    gtest_discover_tests(${name})
endfunction()

add_unit_test(InventoryTest InventoryTest.cpp)
```

Root `CMakeLists.txt` additions when bootstrapping:

```cmake
include(CTest)
if(BUILD_TESTING)
    find_package(GTest 1.14 QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG        v1.15.2)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # MSVC runtime match
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_subdirectory(test)
endif()
```

Link `GTest::gmock_main` (provides `main()` with gmock initialised) rather than
`GTest::gtest_main` whenever mocks are used.

## 3. Build and run only the new test

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target <ClassName>Test
ctest --test-dir build -R "<ClassName>" --output-on-failure
```

Filter on the class name **without** a `^` anchor: parameterised suites are registered as
`<Prefix>/<ClassName><Topic>ParamTest.<Name>/<n>` and secondary fixtures as
`<ClassName><State>Test.<Name>`, so an anchored `^<ClassName>Test` silently skips them.
Running the executable directly is the simplest complete check:

```sh
./build/test/<ClassName>Test --gtest_brief=1
```

For a single-target project build that target and filter by class name:

```sh
cmake --build build --target unit_tests
./build/test/unit_tests --gtest_filter='*<ClassName>*'
```

Then confirm isolation and determinism:

```sh
./build/test/<ClassName>Test --gtest_shuffle --gtest_repeat=3
```

On Windows with MinGW use `-G Ninja` and the executable has `.exe`; with MSVC
`gtest_discover_tests` requires the test executable's DLL dependencies on `PATH` at
configure time — prefer static GoogleTest (`BUILD_SHARED_LIBS=OFF`, the default) to avoid this.

## 4. What not to change

- Never edit `src/CMakeLists.txt` or the production library target.
- Never change compiler flags, warning levels, or sanitizers project-wide. If the test needs
  a flag, set it on the test target only.
- Never switch the GoogleTest acquisition method.

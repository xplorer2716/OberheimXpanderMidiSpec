# Builds the viewer and its tests, as an alternative to the Visual Studio solution:
#   cmake -S . -B build
#   cmake --build build --config Release
#   ctest --test-dir build -C Release --output-on-failure

cmake_minimum_required(VERSION 3.16)
project(XpanderPatchViewer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /WX /permissive-)
  # fopen() and getenv() are standard functions: no warning about them
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Werror)
endif()

add_library(XpanderPatches STATIC XpanderSysEx.cpp PatchAnalysis.cpp PatchPrinter.cpp HtmlExport.cpp)
target_include_directories(XpanderPatches PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(XpanderPatchViewer XpanderPatchViewer.cpp)
target_link_libraries(XpanderPatchViewer PRIVATE XpanderPatches)

# The page used by the option --html
include(report/report.cmake)

enable_testing()
add_executable(XpanderSysExTests tests/XpanderSysExTests.cpp)
target_link_libraries(XpanderSysExTests PRIVATE XpanderPatches)
target_compile_definitions(XpanderSysExTests PRIVATE TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
add_test(NAME XpanderSysExTests COMMAND XpanderSysExTests)

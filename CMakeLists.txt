# Set the minimum CMake version
cmake_minimum_required(VERSION 3.21)

# Define the project name
project(realback64)


# Set the C++ standard
set(CMAKE_CXX_STANDARD 23)

# --- Define SDL2 Paths (using your hardcoded paths) ---
# NOTE: Using find_package(SDL2) is generally preferred for portability,
# but this will work for your specific setup.
set(SDL2_INCLUDE_DIR "C:/msys64/ucrt64/include/SDL2")
set(SDL2_LIBRARIES "C:/msys64/ucrt64/lib/libSDL2.dll.a")

# Make the SDL2 include directory available to all targets
include_directories(${SDL2_INCLUDE_DIR})


# --- Define Executable Targets ---

# 1. Your main graphical application
#    This target is named 'realback64' and uses 'src/main.cpp' as its source.
add_executable(realback64 src/main.cpp)

# 2. Your command-line test runner
#    This target is named 'mips_tester' and uses 'src/tests/test_runner.cpp' as its source.
add_executable(mips_tester src/tests/test_runner.cpp)


# --- Link Libraries to Each Target Separately ---

# Link libraries for the main graphical application ('realback64')
# It needs SDL2main and the -mwindows flag for a GUI application.
target_link_libraries(realback64 PRIVATE mingw32 SDL2main ${SDL2_LIBRARIES} -mwindows)

# Link libraries for the test runner ('mips_tester')
# It only needs the base SDL2 library because mips_core.h includes it.
# It does NOT need SDL2main or -mwindows, as it is a console application.
target_link_libraries(mips_tester PRIVATE ${SDL2_LIBRARIES})
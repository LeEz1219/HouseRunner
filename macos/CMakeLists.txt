cmake_minimum_required(VERSION 3.20)
project(HouseRunner VERSION 0.1.0 LANGUAGES C CXX OBJC)
if(NOT APPLE OR NOT CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
  message(FATAL_ERROR "Use a native Apple silicon terminal for this build.")
endif()
include(FetchContent)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL2
  URL https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10.zip
  URL_HASH SHA256=12b2dc2eb8f2836100a7916b5d394a0c82f1f7e32693f95f98305403af242f08)
FetchContent_MakeAvailable(SDL2)
find_library(OPENGL_FRAMEWORK OpenGL REQUIRED)
file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.cpp")
add_executable(HouseRunner MACOSX_BUNDLE ${sources})
target_compile_features(HouseRunner PRIVATE cxx_std_17)
target_compile_options(HouseRunner PRIVATE -fno-math-errno)
target_link_libraries(HouseRunner PRIVATE SDL2-static "${OPENGL_FRAMEWORK}")
set_target_properties(HouseRunner PROPERTIES
  MACOSX_BUNDLE_GUI_IDENTIFIER "com.github.LeEz1219.HouseRunner"
  MACOSX_BUNDLE_BUNDLE_NAME "HouseRunnerV0.1.0"
  MACOSX_BUNDLE_BUNDLE_VERSION "0.1.0"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "0.1.0")

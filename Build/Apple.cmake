enable_language(C)
enable_language(OBJC)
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
target_link_libraries(engine PUBLIC SDL2-static "${OPENGL_FRAMEWORK}")
set_target_properties(HouseRunner PROPERTIES
  MACOSX_BUNDLE TRUE
  MACOSX_BUNDLE_GUI_IDENTIFIER "com.github.LeEz1219.HouseRunner"
  MACOSX_BUNDLE_BUNDLE_NAME "HouseRunnerV${PROJECT_VERSION}"
  MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}")

# Re-link for edited game data so the bundle is staged and signed again.
file(GLOB_RECURSE resources CONFIGURE_DEPENDS "assets/*" "fonts/*" "shaders/*")
set_property(TARGET HouseRunner APPEND PROPERTY LINK_DEPENDS
  ${resources} "${PROJECT_SOURCE_DIR}/SDL2-LICENSE.txt" "${PROJECT_SOURCE_DIR}/Build/stage.py")
add_custom_command(TARGET HouseRunner POST_BUILD
  COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/Build/stage.py"
    "$<TARGET_BUNDLE_DIR:HouseRunner>/Contents/Resources"
  COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:HouseRunner>"
  COMMAND codesign --verify --strict "$<TARGET_BUNDLE_DIR:HouseRunner>"
  COMMAND lipo "$<TARGET_FILE:HouseRunner>" -verify_arch arm64
  VERBATIM)

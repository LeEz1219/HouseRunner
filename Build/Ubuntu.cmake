find_package(Threads REQUIRED)
find_library(SDL2_LIBRARY NAMES libSDL2-2.0.so.0 REQUIRED)
find_library(GL_LIBRARY NAMES libGL.so.1 REQUIRED)
target_link_libraries(engine PUBLIC Threads::Threads "${GL_LIBRARY}" "${SDL2_LIBRARY}")

# Live links let artists test changes without copying hundreds of MB on every build.
foreach(folder assets shaders fonts)
  file(CREATE_LINK "${PROJECT_SOURCE_DIR}/${folder}" "${PROJECT_BINARY_DIR}/${folder}" SYMBOLIC)
endforeach()

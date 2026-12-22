if(NOT MINGW OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Use the MSYS2 UCRT64 compiler and Ninja, or Build/mingw64.cmake.")
endif()
enable_language(RC)
configure_file(Build/resources/HouseRunner.rc "${PROJECT_BINARY_DIR}/HouseRunner.rc" @ONLY)
target_sources(HouseRunner PRIVATE "${PROJECT_BINARY_DIR}/HouseRunner.rc")
target_include_directories(HouseRunner PRIVATE Build/resources)
set_target_properties(HouseRunner PROPERTIES WIN32_EXECUTABLE TRUE)
set(sdl "${PROJECT_BINARY_DIR}/SDL2-2.32.10/x86_64-w64-mingw32/lib/libSDL2.a")
add_custom_command(OUTPUT "${sdl}"
  COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/Build/windows_sdl.py" "${PROJECT_BINARY_DIR}"
  DEPENDS Build/windows_sdl.py VERBATIM)
add_custom_target(windows_sdl DEPENDS "${sdl}")
add_dependencies(HouseRunner windows_sdl)
target_link_options(HouseRunner PRIVATE -static -s
  -Wl,--dynamicbase -Wl,--nxcompat -Wl,--high-entropy-va -Wl,--stack,16777216)
target_link_libraries(HouseRunner PRIVATE "${sdl}" m dinput8 dxguid dxerr8 user32 gdi32
  winmm imm32 ole32 oleaut32 shell32 setupapi version uuid)

# Windows users need no permission to create symbolic links.
add_custom_target(game_data
  COMMAND Python3::Interpreter "${PROJECT_SOURCE_DIR}/Build/stage.py" "${PROJECT_BINARY_DIR}"
  VERBATIM)
add_dependencies(game_data room)
add_dependencies(HouseRunner game_data)

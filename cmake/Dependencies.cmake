# Fetch header/SDK sources without configuring the game or SDL themselves.
# Existing SDK and SDL3_INCLUDE_DIR overrides allow offline builds.
include(FetchContent)
if(NOT EXISTS "${DUSKLIGHT_DIR}/sdk/CMakeLists.txt")
  FetchContent_Declare(dusklight_sources
    GIT_REPOSITORY https://github.com/TwilitRealm/dusklight.git
    GIT_TAG v2.0.3
    GIT_SHALLOW TRUE
    GIT_SUBMODULES extern/aurora
    GIT_SUBMODULES_RECURSE FALSE
    SOURCE_DIR "${DUSKLIGHT_DIR}"
    SOURCE_SUBDIR _headers_only)
  FetchContent_MakeAvailable(dusklight_sources)
endif()
if(NOT EXISTS "${DUSKLIGHT_DIR}/extern/aurora/include/dolphin/mtx.h")
  message(FATAL_ERROR "Dusklight's extern/aurora submodule is required. Initialize it before building.")
endif()
if(NOT EXISTS "${SDL3_INCLUDE_DIR}/SDL3/SDL_gamepad.h")
  get_filename_component(_sdl_source "${SDL3_INCLUDE_DIR}" DIRECTORY)
  FetchContent_Declare(sdl_headers
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.10
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
    SOURCE_DIR "${_sdl_source}"
    SOURCE_SUBDIR _headers_only)
  FetchContent_MakeAvailable(sdl_headers)
endif()

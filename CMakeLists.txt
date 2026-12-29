cmake_minimum_required(VERSION 3.21)
project(BarrelLoader VERSION 0.1.0 LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Barrel Loader is x64 only (use -A x64).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# CRT estático: no depender del redistribuible de VC++.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

# MinHook (BSD-2-Clause, https://github.com/TsudaKageyu/minhook), fijado a v1.3.4.
# SOURCE_SUBDIR inexistente: solo bajamos el código y armamos la lib nosotros.
include(FetchContent)
FetchContent_Declare(minhook
  GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
  GIT_TAG        c3fcafdc10146beb5919319d0683e44e3c30d537 # v1.3.4
  SOURCE_SUBDIR  _not_used_)
FetchContent_MakeAvailable(minhook)

add_library(minhook STATIC
  ${minhook_SOURCE_DIR}/src/buffer.c
  ${minhook_SOURCE_DIR}/src/hook.c
  ${minhook_SOURCE_DIR}/src/trampoline.c
  ${minhook_SOURCE_DIR}/src/hde/hde64.c)
target_include_directories(minhook PUBLIC ${minhook_SOURCE_DIR}/include)

# Una parte de una DLL que junta varios plugins (ver src/plugins/common/bundle.h):
# su BarrelPluginInit se compila con otro nombre.
function(barrel_part source init)
  get_filename_component(path ${source} ABSOLUTE)
  set_source_files_properties(${path} PROPERTIES COMPILE_DEFINITIONS BarrelPluginInit=${init})
endfunction()

# Lo común de esos plugins. Van a bin/<config>/barrel/plugins, como en el juego.
function(barrel_plugin target)
  set_target_properties(${target} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
  target_include_directories(${target} PRIVATE ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src/plugins/common ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader)
  target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
  target_link_libraries(${target} PRIVATE minhook)
endfunction()

# Barrel Loader (dinput8.dll) y los Fixes de cada juego: SophieFixes.dll,
# JourneyFixes.dll y GalleryFixes.dll. De FastLoader y NoGpuWait solo se usan
# las partes que los Fixes necesitan.
add_subdirectory(src/loader)
add_subdirectory(src/plugins/Fixes)

# Extras: plugins que se bajan aparte.
add_subdirectory(src/plugins/FastLoader)
add_subdirectory(src/plugins/LydieTime)
add_subdirectory(src/plugins/MapSelector)
add_subdirectory(src/plugins/EventSelector)
add_subdirectory(src/plugins/ItemSelector)
add_subdirectory(src/plugins/NoBackpack)
add_subdirectory(src/plugins/NoLP)
add_subdirectory(src/plugins/CorneriaDuplicates)
add_subdirectory(src/plugins/NoManualLink)
add_subdirectory(src/plugins/SuelleGun)
add_subdirectory(src/plugins/TwinFollow)

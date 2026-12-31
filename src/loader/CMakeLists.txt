configure_file(version.rc.in version.rc @ONLY)
add_library(BarrelLoader SHARED
  main.cpp
  proxy.cpp
  log.cpp
  config.cpp
  crash.cpp
  plugins.cpp
  mods.cpp
  texts.cpp
  diag.cpp
  options.cpp
  gamefiles.cpp
  game.cpp
  input.cpp
  render.cpp
  ui.cpp
  ${CMAKE_CURRENT_BINARY_DIR}/version.rc
  ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader/aob.cpp
  dinput8.def)

# Se llama dinput8.dll para que el juego la cargue en lugar de la de System32.
set_target_properties(BarrelLoader PROPERTIES OUTPUT_NAME dinput8)
target_include_directories(BarrelLoader PRIVATE
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader)  # aob.h
target_compile_definitions(BarrelLoader PRIVATE BARREL_VERSION="${PROJECT_VERSION}")
target_compile_options(BarrelLoader PRIVATE /W4 /permissive- /utf-8)
# Ojo: NO enlazar dinput8.lib (nos importaríamos a nosotros mismos).
target_link_libraries(BarrelLoader PRIVATE minhook dxguid shlwapi shell32 ole32 windowscodecs)

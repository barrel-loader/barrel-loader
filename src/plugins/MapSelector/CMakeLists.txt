add_library(MapSelector SHARED mapselector.cpp mapfiles.cpp ../FastLoader/aob.cpp)

# Va a bin/<config>/barrel/plugins, como en el juego.
set_target_properties(MapSelector PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
target_include_directories(MapSelector PRIVATE ${PROJECT_SOURCE_DIR}/include ../FastLoader)
target_compile_options(MapSelector PRIVATE /W4 /permissive- /utf-8)

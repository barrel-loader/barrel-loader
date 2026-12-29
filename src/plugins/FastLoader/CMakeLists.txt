add_library(FastLoader SHARED fastloader.cpp autoload.cpp autoload_sophie.cpp loadingscreen.cpp aob.cpp)

# Va a bin/<config>/barrel/plugins, como en el juego.
set_target_properties(FastLoader PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
target_include_directories(FastLoader PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_options(FastLoader PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(FastLoader PRIVATE minhook shell32 ole32)

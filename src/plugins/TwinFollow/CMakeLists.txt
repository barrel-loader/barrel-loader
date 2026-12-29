add_library(TwinFollow SHARED twinfollow.cpp ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader/aob.cpp)

# Va a bin/<config>/barrel/plugins, como en el juego.
set_target_properties(TwinFollow PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
target_include_directories(TwinFollow PRIVATE
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader)  # aob.h
target_compile_options(TwinFollow PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(TwinFollow PRIVATE minhook)

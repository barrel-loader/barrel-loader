add_library(CorneriaDuplicates SHARED corneriaduplicates.cpp ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader/aob.cpp)

# Va a bin/<config>/barrel/plugins, como en el juego.
set_target_properties(CorneriaDuplicates PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
target_include_directories(CorneriaDuplicates PRIVATE
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader)  # aob.h
target_compile_options(CorneriaDuplicates PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(CorneriaDuplicates PRIVATE minhook)

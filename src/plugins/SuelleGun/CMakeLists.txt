add_library(SuelleGun SHARED suellegun.cpp defeat.cpp gfx.cpp grave.cpp leap.cpp notice.cpp pak.cpp pose.cpp ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader/aob.cpp)

# Va a bin/<config>/barrel/plugins, como en el juego.
set_target_properties(SuelleGun PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/$<CONFIG>/barrel/plugins)
target_include_directories(SuelleGun PRIVATE
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/src/plugins/FastLoader)  # aob.h
target_compile_options(SuelleGun PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(SuelleGun PRIVATE minhook d3d11 dxguid)

# Un solo código, tres DLL: el plugin esencial de cada juego.
set(PLUGINS ${PROJECT_SOURCE_DIR}/src/plugins)
barrel_part(controller.cpp ControllerInit)
barrel_part(mousecamera.cpp MouseCameraInit)
barrel_part(${PLUGINS}/NoGpuWait/nogpuwait.cpp NoGpuWaitInit)
foreach(entry "SophieFixes:Sophie Fixes:BARREL_GAME_SOPHIE" "JourneyFixes:Journey Fixes:BARREL_GAME_FIRIS"
              "GalleryFixes:Gallery Fixes:BARREL_GAME_LYDIE")
  string(REPLACE ":" ";" parts ${entry})
  list(GET parts 0 target)
  list(GET parts 1 title)
  list(GET parts 2 game)
  add_library(${target} SHARED fixes.cpp artmap.cpp controller.cpp mousecamera.cpp chainbuttons.cpp bigtalk.cpp itemuse.cpp
    mapcursor.cpp menumouse.cpp nopopin.cpp screenmouse.cpp textwidth.cpp titlescreen.cpp unpackthreads.cpp loadprofile.cpp filesearch.cpp bigread.cpp earlychars.cpp voicewait.cpp quitwait.cpp loadwait.cpp photomode.cpp gathercursor.cpp physicsrate.cpp ${PLUGINS}/NoGpuWait/nogpuwait.cpp ${PLUGINS}/FastLoader/aob.cpp)
  target_compile_definitions(${target} PRIVATE "FIXES_NAME=\"${title}\"" FIXES_GAME=${game})
  barrel_plugin(${target})
  target_link_libraries(${target} PRIVATE d3d11 dxguid cfgmgr32)
endforeach()

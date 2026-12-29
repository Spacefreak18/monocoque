set(mgui_source_files
  addeditaction.c
  addeditaction.h
  addeditconfig.c
  addeditconfig.h
  testaction.c
  testaction.h
  uiconfighelper.c
  uiconfighelper.h
  mainwindow.h
)

set(NAPPGUI_DEMO NO CACHE BOOL "" FORCE)
set(NAPPGUI_WEB False CACHE BOOL "Build NAppGUI WebView support.")
set(_saved_build_type ${CMAKE_BUILD_TYPE})
set(CMAKE_BUILD_TYPE Release)
add_subdirectory(nappgui_src)
set(CMAKE_BUILD_TYPE ${_saved_build_type})

## Resource / Icon Generation with the nappgui nrc tool
set(NRC "${CMAKE_BINARY_DIR}/tools/build/Debug/bin/nrc${CMAKE_EXECUTABLE_SUFFIX}")

set(RES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/res/res_app")
set(GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/resgen")
file(MAKE_DIRECTORY "${GEN_DIR}")

execute_process(COMMAND "${NRC}" -dc "${RES_DIR}" "${GEN_DIR}/res_app.c"
                RESULT_VARIABLE nrc_result)

if(NOT nrc_result MATCHES "^[01]$")
    message(WARNING "nrc returned ${nrc_result}, check the files in ${RES_DIR}")
endif()
##

add_library(mgui STATIC ${mgui_source_files} ${NAppGUI_SOURCE_DIR}/src)
set_property(TARGET mgui PROPERTY POSITION_INDEPENDENT_CODE ON)
add_dependencies(mgui gui osapp osgui draw2d geom2d core osbs sewer encode)
target_sources(mgui PRIVATE "${GEN_DIR}/res_app.c")
target_include_directories(mgui PUBLIC ${NAppGUI_SOURCE_DIR}/src ${GTK3_INCLUDE_DIRS} "${GEN_DIR}")
set_target_properties(mgui PROPERTIES LINKER_LANGUAGE C)

set(NAPPGUI_LIB_DIR ${CMAKE_BINARY_DIR}/Release/lib)
target_link_libraries(mgui PUBLIC 
    #gui osapp osgui draw2d geom2d core osbs sewer osapp encode
    ${NAPPGUI_LIB_DIR}/libgui.a
    ${NAPPGUI_LIB_DIR}/libosapp.a
    ${NAPPGUI_LIB_DIR}/libosgui.a
    ${NAPPGUI_LIB_DIR}/libdraw2d.a
    ${NAPPGUI_LIB_DIR}/libgeom2d.a
    ${NAPPGUI_LIB_DIR}/libcore.a
    ${NAPPGUI_LIB_DIR}/libosbs.a
    ${NAPPGUI_LIB_DIR}/libsewer.a
    ${NAPPGUI_LIB_DIR}/libosapp.a
    ${NAPPGUI_LIB_DIR}/libencode.a
    ${GTK3_LIBRARIES})

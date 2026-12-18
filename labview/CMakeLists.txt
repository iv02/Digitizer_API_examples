cmake_minimum_required(VERSION 3.23)
project(digitizer-labview-example LANGUAGES NONE)
if(NOT WIN32)
    message(FATAL_ERROR "The LabVIEW runtime package example currently targets Windows")
endif()
set(DIGITIZER_LABVIEW_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/../digitizer-api/win64/Release/labview"
    CACHE PATH "Installed Digitizer API labview directory")
foreach(_file digitizer-labview.lvlib digitizer-labview.dll)
    if(NOT EXISTS "${DIGITIZER_LABVIEW_ROOT}/${_file}")
        message(FATAL_ERROR "Missing ${_file}; set DIGITIZER_LABVIEW_ROOT to the API's installed labview directory")
    endif()
endforeach()
add_custom_target(labview-example ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/package/labview"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Acquire.vi" "${CMAKE_CURRENT_SOURCE_DIR}/Decode event.vi"
        "${CMAKE_CURRENT_SOURCE_DIR}/Read event array.vi"
        "${CMAKE_CURRENT_SOURCE_DIR}/Setting choices.vi" "${CMAKE_CURRENT_SOURCE_DIR}/Setting scalar.vi"
        "${CMAKE_BINARY_DIR}/package/labview"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${DIGITIZER_LABVIEW_ROOT}"
        "${CMAKE_BINARY_DIR}/package/digitizer-api/win64/Release/labview"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/package/docs"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/README_LABVIEW_ENG.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/README_LABVIEW_RU.md"
        "${CMAKE_BINARY_DIR}/package/docs"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/../README.md"
        "${CMAKE_BINARY_DIR}/package/README.md"
    VERBATIM)

#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "digiscope-api::protobuf-api" for configuration "Release"
set_property(TARGET digiscope-api::protobuf-api APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::protobuf-api PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/protobuf-api.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::protobuf-api )
list(APPEND _cmake_import_check_files_for_digiscope-api::protobuf-api "${_IMPORT_PREFIX}/lib/protobuf-api.lib" )

# Import target "digiscope-api::event-packet" for configuration "Release"
set_property(TARGET digiscope-api::event-packet APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::event-packet PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/event-packet.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::event-packet )
list(APPEND _cmake_import_check_files_for_digiscope-api::event-packet "${_IMPORT_PREFIX}/lib/event-packet.lib" )

# Import target "digiscope-api::event-packet-adapter" for configuration "Release"
set_property(TARGET digiscope-api::event-packet-adapter APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::event-packet-adapter PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/event-packet-adapter.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::event-packet-adapter )
list(APPEND _cmake_import_check_files_for_digiscope-api::event-packet-adapter "${_IMPORT_PREFIX}/lib/event-packet-adapter.lib" )

# Import target "digiscope-api::networker" for configuration "Release"
set_property(TARGET digiscope-api::networker APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::networker PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/networker.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::networker )
list(APPEND _cmake_import_check_files_for_digiscope-api::networker "${_IMPORT_PREFIX}/lib/networker.lib" )

# Import target "digiscope-api::networker_resources_1" for configuration "Release"
set_property(TARGET digiscope-api::networker_resources_1 APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::networker_resources_1 PROPERTIES
  IMPORTED_COMMON_LANGUAGE_RUNTIME_RELEASE ""
  IMPORTED_OBJECTS_RELEASE "${_IMPORT_PREFIX}/lib/objects-Release/networker_resources_1/mocs_compilation_Release.obj;${_IMPORT_PREFIX}/lib/objects-Release/networker_resources_1/qrc_telemetry_payload.obj"
  )

list(APPEND _cmake_import_check_targets digiscope-api::networker_resources_1 )
list(APPEND _cmake_import_check_files_for_digiscope-api::networker_resources_1 "${_IMPORT_PREFIX}/lib/objects-Release/networker_resources_1/mocs_compilation_Release.obj;${_IMPORT_PREFIX}/lib/objects-Release/networker_resources_1/qrc_telemetry_payload.obj" )

# Import target "digiscope-api::configuration-io" for configuration "Release"
set_property(TARGET digiscope-api::configuration-io APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::configuration-io PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/configuration-io.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::configuration-io )
list(APPEND _cmake_import_check_files_for_digiscope-api::configuration-io "${_IMPORT_PREFIX}/lib/configuration-io.lib" )

# Import target "digiscope-api::muparser" for configuration "Release"
set_property(TARGET digiscope-api::muparser APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::muparser PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/muparser.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::muparser )
list(APPEND _cmake_import_check_files_for_digiscope-api::muparser "${_IMPORT_PREFIX}/lib/muparser.lib" )

# Import target "digiscope-api::digitizer-wrapper" for configuration "Release"
set_property(TARGET digiscope-api::digitizer-wrapper APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::digitizer-wrapper PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/digitizer-wrapper.lib"
  )

list(APPEND _cmake_import_check_targets digiscope-api::digitizer-wrapper )
list(APPEND _cmake_import_check_files_for_digiscope-api::digitizer-wrapper "${_IMPORT_PREFIX}/lib/digitizer-wrapper.lib" )

# Import target "digiscope-api::digitizer-labview" for configuration "Release"
set_property(TARGET digiscope-api::digitizer-labview APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(digiscope-api::digitizer-labview PROPERTIES
  IMPORTED_IMPLIB_RELEASE "${_IMPORT_PREFIX}/labview/digitizer-labview.lib"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/labview/digitizer-labview.dll"
  )

list(APPEND _cmake_import_check_targets digiscope-api::digitizer-labview )
list(APPEND _cmake_import_check_files_for_digiscope-api::digitizer-labview "${_IMPORT_PREFIX}/labview/digitizer-labview.lib" "${_IMPORT_PREFIX}/labview/digitizer-labview.dll" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

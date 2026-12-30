#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "gtaformats::gtaformats" for configuration "Release"
set_property(TARGET gtaformats::gtaformats APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(gtaformats::gtaformats PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "CXX"
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libgtaformats.a"
  )

list(APPEND _cmake_import_check_targets gtaformats::gtaformats )
list(APPEND _cmake_import_check_files_for_gtaformats::gtaformats "${_IMPORT_PREFIX}/lib/libgtaformats.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

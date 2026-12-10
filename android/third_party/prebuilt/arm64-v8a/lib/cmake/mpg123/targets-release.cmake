#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "MPG123::libmpg123" for configuration "Release"
set_property(TARGET MPG123::libmpg123 APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(MPG123::libmpg123 PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libmpg123.so"
  IMPORTED_SONAME_RELEASE "libmpg123.so"
  )

list(APPEND _IMPORT_CHECK_TARGETS MPG123::libmpg123 )
list(APPEND _IMPORT_CHECK_FILES_FOR_MPG123::libmpg123 "${_IMPORT_PREFIX}/lib/libmpg123.so" )

# Import target "MPG123::libsyn123" for configuration "Release"
set_property(TARGET MPG123::libsyn123 APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(MPG123::libsyn123 PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libsyn123.so"
  IMPORTED_SONAME_RELEASE "libsyn123.so"
  )

list(APPEND _IMPORT_CHECK_TARGETS MPG123::libsyn123 )
list(APPEND _IMPORT_CHECK_FILES_FOR_MPG123::libsyn123 "${_IMPORT_PREFIX}/lib/libsyn123.so" )

# Import target "MPG123::mpg123-id3dump" for configuration "Release"
set_property(TARGET MPG123::mpg123-id3dump APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(MPG123::mpg123-id3dump PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/bin/mpg123-id3dump"
  )

list(APPEND _IMPORT_CHECK_TARGETS MPG123::mpg123-id3dump )
list(APPEND _IMPORT_CHECK_FILES_FOR_MPG123::mpg123-id3dump "${_IMPORT_PREFIX}/bin/mpg123-id3dump" )

# Import target "MPG123::mpg123-strip" for configuration "Release"
set_property(TARGET MPG123::mpg123-strip APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(MPG123::mpg123-strip PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/bin/mpg123-strip"
  )

list(APPEND _IMPORT_CHECK_TARGETS MPG123::mpg123-strip )
list(APPEND _IMPORT_CHECK_FILES_FOR_MPG123::mpg123-strip "${_IMPORT_PREFIX}/bin/mpg123-strip" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)

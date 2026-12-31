cmake_minimum_required(VERSION 4.4.0)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/CMake")

include (STDModules)

project(workoutlib 
  VERSION 0.0.1
  DESCRIPTION "C++ Library for opening and saving fit, erg, mrc and plan files."
  LANGUAGES CXX
  HOMEPAGE_URL https://github.com/petrus82/WorkoutEditor
)

# Generate workoutlibConfig.cmake
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(WORKOUTLIB_CMAKE_INSTALL_DIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}"
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/CMake/workoutlibConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/workoutlibConfig.cmake"
    INSTALL_DESTINATION "${WORKOUTLIB_CMAKE_INSTALL_DIR}"
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/workoutlibConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

# Configuration switches
# Build tests only when workoutlib is the top-level project; as a subdirectory
# its own `Tests` target would collide with the consumer's test binaries.
# Windows is excluded: the test binary needs gtest, libmd and the Java-based
# FitCSVTool, none of which are part of the Windows toolchain.
if(PROJECT_IS_TOP_LEVEL AND NOT WIN32)
  set(TESTING ON)
else()
  set(TESTING OFF)
endif()
message("Testing: ${TESTING}")

find_package(GarminFit REQUIRED)

# libmd provides the hash functions used by the test-only sha256 module; the
# library itself does not need it.
if(NOT WIN32)
  find_library(libmd_LIBRARY NAMES libmd.so PATHS /usr/lib/)
  message ("Found libmd at ${libmd_LIBRARY}.")
endif()

set(LIBRARY_TYPE SHARED)

# Generate config.cppm
file(GENERATE
    OUTPUT "workoutlibconfig.cppm"
    CONTENT 
        "
        export module config;
        import std;
        export constexpr const bool TESTING = $<IF:$<STREQUAL:${TESTING},ON>,true,false>;
        "
)

file (GLOB MODULE_FILES
  common_declarations.cppm
  trainingdatawriter.cppm
  filehandling.cppm
  fileconcept.cppm
  textfiles.cppm
  fitfiles.cppm
  locale.cppm
  intensity.cppm
  interval.cppm
  workout.cppm
  fit_profile.cppm
  fit.cppm
)
# config.cppm is emitted by file(GENERATE) during the generate phase, so it
# does not exist on disk yet when the GLOB runs on a fresh build tree.
list(APPEND MODULE_FILES "${CMAKE_CURRENT_BINARY_DIR}/workoutlibconfig.cppm")
message("Module files: ${MODULE_FILES}")

# fit_profile.cppm is generated from the Garmin FIT SDK headers, which declare
# a few scalar-returning functions with a top-level 'const' that has no effect;
# clang flags that under -Wextra. The generated file is not ours to edit, so
# suppress that single diagnostic for it (targeted, justified).
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/fit_profile.cppm"
    PROPERTIES COMPILE_OPTIONS "-Wno-ignored-qualifiers")
endif()

set(BASE_DIRS
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_BINARY_DIR}
)

message("Base dirs: ${BASE_DIRS}")

# LTO
include(CheckIPOSupported)
check_ipo_supported(RESULT LTO_SUPPORTED OUTPUT error)
if (LTO_SUPPORTED AND CMAKE_BUILD_TYPE MATCHES Release)
    message(STATUS "LTO enabled")
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

add_library(${PROJECT_NAME} ${LIBRARY_TYPE} 
  ${SOURCE_FILES}
)

# MinGW's CMake names shared libraries Unix-style (libworkoutlib.dll); the
# editor's CI, packaging verification and docs expect the MSVC-style name
# workoutlib.dll. Pin it for all Windows compilers.
if(WIN32)
  set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "")
endif()

# Namespaced alias so consumers can link workoutlib::workoutlib when workoutlib
# is used via add_subdirectory (the namespaced name otherwise only exists via
# the install/export mechanism).
if(NOT TARGET workoutlib::workoutlib)
  add_library(workoutlib::workoutlib ALIAS workoutlib)
endif()

target_sources(${PROJECT_NAME}

PUBLIC
  FILE_SET CXX_MODULES
  BASE_DIRS ${BASE_DIRS}
  FILES ${MODULE_FILES}
)

message("Include dirs: ${CMAKE_CURRENT_SOURCE_DIR}, ${CMAKE_CURRENT_BINARY_DIR}")

target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/workoutlib>
)

target_link_libraries(${PROJECT_NAME} PRIVATE
  Garmin::GarminFit
)


install(TARGETS ${PROJECT_NAME}
    EXPORT workoutlibTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/workoutlib
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}/workoutlib
    FILE_SET CXX_MODULES
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/workoutlib
    COMPONENT lib
)

install(EXPORT workoutlibTargets
    FILE workoutlibTargets.cmake
    NAMESPACE workoutlib::
    DESTINATION ${WORKOUTLIB_CMAKE_INSTALL_DIR}
    CXX_MODULES_DIRECTORY modules
    COMPONENT lib
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/workoutlibConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/workoutlibConfigVersion.cmake"
    DESTINATION ${WORKOUTLIB_CMAKE_INSTALL_DIR}
    COMPONENT lib
)

if(TESTING)
# Testing


file (GLOB TEST_FILES   
  testing/file_tests.cpp
  testing/intensity_tests.cpp
  testing/interval_tests.cpp
)

add_executable(Tests
  ${TEST_FILES}
)
target_sources(Tests
  PUBLIC
    ${TEST_FILES}
    testing/workout_tests.cpp
  PUBLIC
    FILE_SET CXX_MODULES
    BASE_DIRS ${BASE_DIRS}
    # sha256 is a test-only module (it needs libmd); the library does not
    # export it.
    FILES ${MODULE_FILES} sha256.cppm
)
get_target_property(_all_sets workoutlib CXX_MODULE_SETS)
get_target_property(_public_sets workoutlib INTERFACE_CXX_MODULE_SETS)
get_target_property(_module_files workoutlib CXX_MODULE_SET)

message(STATUS "All module sets: ${_all_sets}")
message(STATUS "Public module sets: ${_public_sets}")
message(STATUS "Default module files: ${_module_files}")

target_link_libraries(Tests PRIVATE
  Garmin::GarminFit
  gtest
  ${libmd_LIBRARY}
)
include(CTest)
enable_testing()

# Enable test coverage data
target_compile_options(Tests PRIVATE -fprofile-instr-generate -fcoverage-mapping)
target_link_options(Tests PRIVATE -fprofile-instr-generate -fcoverage-mapping)

# Copy .fit test files into build
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/testfiles/" DESTINATION ${CMAKE_BINARY_DIR})

add_test(
  NAME WorkoutTests
  COMMAND Tests
  DEPENDS coverage_target
)
# Get test coverage data
include(Coverage)

endif()
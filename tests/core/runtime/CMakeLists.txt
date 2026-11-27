#
# Copyright (C) 2021-2026 Intel Corporation
#
# SPDX-License-Identifier: MIT
#

add_executable(test_runtime src/main.cpp src/runtime.cpp src/feature.cpp
                            src/openclc_types.cpp)

target_link_libraries(test_runtime PRIVATE Catch2::Catch2 cassian::runtime
                                           cassian::vector cassian::utility)

if(BUILD_OCL)
  target_sources(test_runtime PRIVATE src/fp_config_opencl.cpp)
  target_include_directories(test_runtime SYSTEM
                             PRIVATE "${OpenCL_INCLUDE_DIRS}")
  target_compile_definitions(test_runtime PRIVATE CL_TARGET_OPENCL_VERSION=300)
endif()

if(BUILD_L0)
  target_sources(test_runtime PRIVATE src/fp_config_level_zero.cpp)
  target_include_directories(test_runtime SYSTEM
                             PRIVATE "${LevelZero_INCLUDE_DIRS}")
endif()

set_target_properties(test_runtime PROPERTIES FOLDER tests/core)
cassian_install_target(test_runtime)

add_test(NAME test_runtime COMMAND test_runtime)

add_library(ocloc_query_mock SHARED src/ocloc_query_mock.cpp
                                    src/ocloc_query_mock.hpp)
set_target_properties(
  ocloc_query_mock
  PROPERTIES OUTPUT_NAME ocloc
             LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/ocloc_mock"
             RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/ocloc_mock"
             FOLDER tests/core/runtime)
if(WIN32)
  set_target_properties(ocloc_query_mock PROPERTIES OUTPUT_NAME ocloc64)
endif()

add_executable(test_openclc_versions src/main.cpp src/openclc_versions.cpp
                                     src/ocloc_query_mock.hpp)
target_link_libraries(
  test_openclc_versions PRIVATE Catch2::Catch2 cassian::runtime
                                cassian::offline_compiler cassian::utility)
add_dependencies(test_openclc_versions ocloc_query_mock)
set_target_properties(test_openclc_versions PROPERTIES FOLDER
                                                       tests/core/runtime)
add_test(NAME test_openclc_versions COMMAND test_openclc_versions)

if(UNIX)
  set_tests_properties(
    test_openclc_versions
    PROPERTIES ENVIRONMENT
               "LD_LIBRARY_PATH=$<TARGET_FILE_DIR:ocloc_query_mock>")
elseif(WIN32)
  add_custom_command(
    TARGET test_openclc_versions
    POST_BUILD
    COMMAND
      ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:ocloc_query_mock>
      $<TARGET_FILE_DIR:test_openclc_versions>)
endif()

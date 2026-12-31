#  ____   __  ____  __   
# (  _ \ /  \(  _ \(  )  
#  ) __/(  O )) __// (_/\
# (__)   \__/(__)  \____/

# This file is part of popl (program options parser lib)
# Copyright (C) 2015-2021 Johannes Pohl
# Copyright (C) 2026 Pascal JEAN

# This software may be modified and distributed under the terms
# of the MIT license.  See the LICENSE file for details.

cmake_minimum_required(VERSION 3.10)

project(popl VERSION 1.4.1 LANGUAGES CXX)

# Not built when popl is a part of another project
set(POPL_IS_TOP_LEVEL OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  set(POPL_IS_TOP_LEVEL ON)
endif()
option(POPL_BUILD_EXAMPLE "Build the example of popl" ${POPL_IS_TOP_LEVEL})
option(POPL_BUILD_TESTS "Build the tests of popl" ${POPL_IS_TOP_LEVEL})

include(GNUInstallDirs)

# target_link_libraries(my_program popl::popl)
add_library(popl INTERFACE)
add_library(popl::popl ALIAS popl)
target_include_directories(popl INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(popl INTERFACE cxx_std_11)

if(POPL_IS_TOP_LEVEL)
  install(FILES include/popl.hpp DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

  # find_package(popl CONFIG). In share: nothing depends on the processor
  include(CMakePackageConfigHelpers)
  set(POPL_CMAKE_DIR ${CMAKE_INSTALL_DATADIR}/cmake/popl)
  if(NOT CMAKE_VERSION VERSION_LESS 3.14)
    set(POPL_ANY_ARCH ARCH_INDEPENDENT)
  endif()
  write_basic_package_version_file(${PROJECT_BINARY_DIR}/popl-config-version.cmake
    COMPATIBILITY SameMajorVersion ${POPL_ANY_ARCH})
  install(TARGETS popl EXPORT popl)
  install(EXPORT popl NAMESPACE popl:: FILE popl-config.cmake DESTINATION ${POPL_CMAKE_DIR})
  install(FILES ${PROJECT_BINARY_DIR}/popl-config-version.cmake DESTINATION ${POPL_CMAKE_DIR})

  # pkg-config. A relative path, to follow cmake --install --prefix
  file(RELATIVE_PATH POPL_PC_INCLUDEDIR
    ${CMAKE_INSTALL_FULL_DATADIR}/pkgconfig ${CMAKE_INSTALL_FULL_INCLUDEDIR})
  configure_file(popl.pc.in popl.pc @ONLY)
  install(FILES ${PROJECT_BINARY_DIR}/popl.pc DESTINATION ${CMAKE_INSTALL_DATADIR}/pkgconfig)
endif()

if(POPL_BUILD_EXAMPLE OR POPL_BUILD_TESTS)
  if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 11)
  endif()
  set(CMAKE_CXX_EXTENSIONS OFF)
  if(MSVC)
    add_compile_options(/W4 /WX /EHsc /utf-8)
  else()
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)
  endif()
endif()

if(POPL_BUILD_EXAMPLE)
  add_subdirectory(example)
endif()

if(POPL_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

# A project that uses popl: the installed copy, or the sources with POPL_FROM_SOURCE
cmake_minimum_required(VERSION 3.10)
project(use_popl LANGUAGES CXX)

option(POPL_FROM_SOURCE "Use add_subdirectory instead of find_package" OFF)
if(POPL_FROM_SOURCE)
  get_filename_component(POPL_SOURCE ../.. ABSOLUTE)
  add_subdirectory(${POPL_SOURCE} popl)
  # Nothing but the library must be added to the project
  get_property(targets DIRECTORY ${POPL_SOURCE} PROPERTY BUILDSYSTEM_TARGETS)
  if(NOT "${targets}" STREQUAL "popl" OR POPL_BUILD_EXAMPLE OR POPL_BUILD_TESTS)
    message(FATAL_ERROR "popl adds more than its library: ${targets}")
  endif()
else()
  find_package(popl 1.4 CONFIG REQUIRED)
endif()

add_executable(use_popl main.cpp)
target_link_libraries(use_popl PRIVATE popl::popl)
enable_testing()
add_test(NAME use_popl COMMAND use_popl --number 5)

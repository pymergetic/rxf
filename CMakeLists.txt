# The python seat of the object model: the module pymergetic.rxf.core, built with nanobind.
#
# The core is C11 and mostly headers (the doors are snippets); the only C file
# that is linked is the arena. The C++ views are headers too. This module is
# their python face, not their body. One __bind__.cpp per folder registers its
# own doors.
#
# Build it with tools/build_ext.py; it puts the module next to the python files.

cmake_minimum_required(VERSION 3.26)
project(pymergetic_rxf LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RXF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)
set(RXF_PKG ${RXF_SRC}/pymergetic/rxf)

find_package(Python 3.12 REQUIRED COMPONENTS Interpreter Development.Module)
execute_process(
  COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
  OUTPUT_VARIABLE nanobind_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
  COMMAND_ERROR_IS_FATAL ANY)
find_package(nanobind CONFIG REQUIRED)

add_library(rxf_core STATIC ${RXF_PKG}/arena/__impl__.c)
target_include_directories(rxf_core PUBLIC ${RXF_SRC})
target_compile_options(rxf_core PRIVATE -Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic)
set_target_properties(rxf_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

nanobind_add_module(core NB_STATIC
  ${RXF_PKG}/__bind__.cpp
  ${RXF_PKG}/ids/__bind__.cpp
  ${RXF_PKG}/object/__bind__.cpp
  ${RXF_PKG}/arena/__bind__.cpp)
target_link_libraries(core PRIVATE rxf_core)
target_include_directories(core PRIVATE ${RXF_SRC})
# no -Wshadow here: nanobind's own headers trip it, and they are not ours
target_compile_options(core PRIVATE -Wall -Wextra -Werror -Wconversion)

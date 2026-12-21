# The python seat of the new floor: the module pymergetic.rxf.core.
#
# The new tree (docs/specs/architecture/plan.md) has no bindings yet —
# the build order is: Stage 0 headers (done), Stage 1 core doors.
# This file is a placeholder that becomes real the moment the first
# __bind__.cpp lands in the new tree. The old pre-caps tree is gone
# (it lived in _old/ and was removed).
#
# Build order: docs/specs/architecture/plan.md — Build order.

cmake_minimum_required(VERSION 3.26)
project(pymergetic_rxf LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RXF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(RXF_PKG ${RXF_SRC}/pymergetic/rxf)

find_package(Python 3.12 REQUIRED COMPONENTS Interpreter Development.Module)
execute_process(
  COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
  OUTPUT_VARIABLE nanobind_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
  COMMAND_ERROR_IS_FATAL ANY)
find_package(nanobind CONFIG REQUIRED)

# The new floor builds here once its first unit exists. Until then there is
# nothing to compile: the extension module has no sources yet. When the
# core doors land, they join like this:
#
#   add_library(rxf_core STATIC ${RXF_PKG}/intrinsic/core/__init__.c)
#   nanobind_add_module(core NB_STATIC ${RXF_PKG}/intrinsic/core/__bind__.cpp)

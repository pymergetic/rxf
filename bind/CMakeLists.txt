# The python seat of the new floor: the module pymergetic.rxf.core.
#
# The new tree (docs/specs/architecture/plan.md) has no C units yet —
# the doors are written per the build order (Stage 0: headers only).
# This CMake keeps the extension building from the old tree until the
# new reader/writer passes the tests; the _old sources link, the old
# bindings register, and the scheme test guards the migration.
#
# When the first new leaf lands (intrinsic/core/…), it joins the sources
# here and the corresponding _old file drops.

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

# the old floor (quarantine): links while the new tree grows
add_library(rxf_core STATIC ${RXF_PKG}/_old/arena/__impl__.c)
target_include_directories(rxf_core PUBLIC ${RXF_SRC})
target_compile_options(rxf_core PRIVATE -Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic)
set_target_properties(rxf_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

nanobind_add_module(core NB_STATIC
  ${RXF_PKG}/_old/__bind__.cpp
  ${RXF_PKG}/_old/ids/__bind__.cpp
  ${RXF_PKG}/_old/object/__bind__.cpp
  ${RXF_PKG}/_old/arena/__bind__.cpp)
target_link_libraries(core PRIVATE rxf_core)
target_include_directories(core PRIVATE ${RXF_SRC})
# no -Wshadow here: nanobind's own headers trip it, and they are not ours
target_compile_options(core PRIVATE -Wall -Wextra -Werror -Wconversion)

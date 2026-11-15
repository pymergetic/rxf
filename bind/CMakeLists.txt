# The rxf object model's Python seat: the bindings build via nanobind.
#
# The rxf core is pure C11 (no exceptions, no RTTI); this module is the one
# C++ file — the face, not the body. The analysis tools live in python/.

cmake_minimum_required(VERSION 3.26)
project(pymergetic_rxf LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RXF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)

find_package(Python 3.12 REQUIRED COMPONENTS Interpreter Development.Module)
execute_process(
  COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
  OUTPUT_VARIABLE nanobind_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
  COMMAND_ERROR_IS_FATAL ANY)
find_package(nanobind CONFIG REQUIRED)

add_library(rxf_living STATIC
  ${RXF_SRC}/pymergetic/rxf/object/root.c
  ${RXF_SRC}/pymergetic/rxf/object/module.c
  ${RXF_SRC}/pymergetic/rxf/object/words/identity/identity.c
  ${RXF_SRC}/pymergetic/rxf/object/words/ring/ring.c)
target_include_directories(rxf_living PUBLIC ${RXF_SRC})
target_compile_options(rxf_living PRIVATE -std=c11 -Wall -Wextra -Werror)

nanobind_add_module(rxf NB_STATIC
  ${RXF_SRC}/pymergetic/rxf/__bind__.cpp
  ${RXF_SRC}/pymergetic/rxf/object/__bind__.cpp
  ${RXF_SRC}/pymergetic/rxf/object/words/identity/__bind__.cpp
  ${RXF_SRC}/pymergetic/rxf/object/words/ring/__bind__.cpp)
target_link_libraries(rxf PRIVATE rxf_living)
target_include_directories(rxf PRIVATE ${RXF_SRC})
target_compile_options(rxf PRIVATE -Wall -Wextra -Werror)

install(TARGETS rxf LIBRARY DESTINATION pymergetic/rxf)

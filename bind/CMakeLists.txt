# The rxf object model's Python seat: the bindings build via nanobind.
#
# The rxf core is pure C11 (no exceptions, no RTTI); this module is the C++
# face, not the body. One __bind__.cpp per folder registers its own doors.

cmake_minimum_required(VERSION 3.26)
project(pymergetic_rxf LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RXF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)
set(RXF_OBJECT ${RXF_SRC}/pymergetic/rxf/object)

find_package(Python 3.12 REQUIRED COMPONENTS Interpreter Development.Module)
execute_process(
  COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
  OUTPUT_VARIABLE nanobind_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
  COMMAND_ERROR_IS_FATAL ANY)
find_package(nanobind CONFIG REQUIRED)

add_library(rxf_core STATIC
  ${RXF_OBJECT}/bootstrap.c
  ${RXF_OBJECT}/head.c
  ${RXF_OBJECT}/make.c
  ${RXF_OBJECT}/root.c
  ${RXF_OBJECT}/spec.c
  ${RXF_OBJECT}/words/header/caps.c
  ${RXF_OBJECT}/words/hold/hold.c
  ${RXF_OBJECT}/words/identity/identity.c
  ${RXF_OBJECT}/words/ring/ring.c)
target_include_directories(rxf_core PUBLIC ${RXF_SRC})
target_compile_options(rxf_core PRIVATE -std=c11 -Wall -Wextra -Werror -Wconversion -Wshadow)

nanobind_add_module(rxf NB_STATIC
  ${RXF_SRC}/pymergetic/rxf/__bind__.cpp
  ${RXF_OBJECT}/__bind__.cpp
  ${RXF_OBJECT}/words/header/__bind__.cpp
  ${RXF_OBJECT}/words/hold/__bind__.cpp
  ${RXF_OBJECT}/words/identity/__bind__.cpp
  ${RXF_OBJECT}/words/ring/__bind__.cpp)
target_link_libraries(rxf PRIVATE rxf_core)
target_include_directories(rxf PRIVATE ${RXF_SRC})
target_compile_options(rxf PRIVATE -Wall -Wextra -Werror)

install(TARGETS rxf LIBRARY DESTINATION pymergetic/rxf)

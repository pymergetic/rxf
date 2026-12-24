# The python seat of the new floor: the module pymergetic.rxf.core.
#
# Stage 1 (docs/specs/architecture/plan.md — Build order): the core
# doors (measure, word_get, word_set, len_get, bytes_get,
# bytes_set) are real units now. The extension module
# pymergetic.rxf.core binds them; the leaf units compile into it
# directly — the headers are plain C, no wrapper needed (plan.md —
# Reuse). tools/build_ext.py builds this file in-place.
cmake_minimum_required(VERSION 3.26)
project(pymergetic_rxf LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(RXF_SRC ${CMAKE_CURRENT_SOURCE_DIR}/../src)
set(RXF_PKG ${RXF_SRC}/pymergetic/rxf)

find_package(Python 3.12...3.15 REQUIRED COMPONENTS Interpreter Development.Module)
execute_process(
  COMMAND "${Python_EXECUTABLE}" -m nanobind --cmake_dir
  OUTPUT_VARIABLE nanobind_DIR
  OUTPUT_STRIP_TRAILING_WHITESPACE
  COMMAND_ERROR_IS_FATAL ANY)
find_package(nanobind CONFIG REQUIRED)

# The floor units: one unit per leaf (plan.md — the law).
add_library(rxf_floor STATIC
  ${RXF_PKG}/intrinsic/core/measure.c
  ${RXF_PKG}/intrinsic/core/word_get.c
  ${RXF_PKG}/intrinsic/core/word_set.c
  ${RXF_PKG}/intrinsic/core/len_get.c
  ${RXF_PKG}/intrinsic/core/bytes_get.c
  ${RXF_PKG}/intrinsic/core/bytes_set.c
  ${RXF_PKG}/intrinsic/core/find.c
  ${RXF_PKG}/intrinsic/core/make.c
  ${RXF_PKG}/intrinsic/core/call.c
  ${RXF_PKG}/intrinsic/band/open.c
  ${RXF_PKG}/intrinsic/band/walk.c
  ${RXF_PKG}/intrinsic/band/write.c
  ${RXF_PKG}/intrinsic/band/save.c
  ${RXF_PKG}/intrinsic/index/lookup.c
  ${RXF_PKG}/intrinsic/index/next.c
  ${RXF_PKG}/intrinsic/index/build.c
  ${RXF_PKG}/intrinsic/index/chain.c
  ${RXF_PKG}/intrinsic/index/mint_pool.c
  ${RXF_PKG}/intrinsic/index/fill.c
  ${RXF_PKG}/intrinsic/index/take.c
  ${RXF_PKG}/intrinsic/core/init.c
  ${RXF_PKG}/intrinsic/bootstrap/pack.c
  ${RXF_PKG}/intrinsic/bootstrap/unpack.c
  ${RXF_PKG}/intrinsic/bootstrap/setup.c
  ${RXF_PKG}/intrinsic/compiler/lex.c
  ${RXF_PKG}/intrinsic/compiler/parse.c
  ${RXF_PKG}/intrinsic/compiler/emit.c
  ${RXF_PKG}/intrinsic/compiler/compile.c
  ${RXF_PKG}/intrinsic/compiler/tier.c
  ${RXF_PKG}/intrinsic/flow/value.c
  ${RXF_PKG}/intrinsic/flow/compose.c
  ${RXF_PKG}/intrinsic/flow/step.c
  ${RXF_PKG}/intrinsic/flow/run.c
  ${RXF_PKG}/intrinsic/flow/lower.c
  ${RXF_PKG}/intrinsic/flow/print.c
  ${RXF_PKG}/intrinsic/op/__init__.c
  ${RXF_PKG}/intrinsic/op/word_add.c
  ${RXF_PKG}/intrinsic/op/word_sub.c
  ${RXF_PKG}/intrinsic/op/word_mul.c
  ${RXF_PKG}/intrinsic/op/word_div.c
  ${RXF_PKG}/intrinsic/op/word_mod.c
  ${RXF_PKG}/intrinsic/op/word_lt.c
  ${RXF_PKG}/intrinsic/op/word_gt.c
  ${RXF_PKG}/intrinsic/op/word_le.c
  ${RXF_PKG}/intrinsic/op/word_ge.c
  ${RXF_PKG}/intrinsic/op/word_eq.c
  ${RXF_PKG}/intrinsic/op/word_ne.c
  ${RXF_PKG}/intrinsic/op/word_not.c
  ${RXF_PKG}/intrinsic/op/word_neg.c
  ${RXF_PKG}/intrinsic/op/field_get.c
  ${RXF_PKG}/intrinsic/op/field_set.c
  ${RXF_PKG}/intrinsic/op/value_copy.c
  ${RXF_PKG}/intrinsic/edition/make.c
  ${RXF_PKG}/intrinsic/edition/move.c
  ${RXF_PKG}/intrinsic/edition/release.c
  ${RXF_PKG}/intrinsic/compress/deflate.c
  ${RXF_PKG}/intrinsic/compress/inflate.c
)
target_include_directories(rxf_floor PUBLIC ${RXF_SRC})
target_compile_options(rxf_floor PRIVATE
  $<$<COMPILE_LANG_AND_ID:C,GNU,Clang>:-Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic>)

nanobind_add_module(core NB_STATIC
  ${RXF_PKG}/__bind__.cpp
  ${RXF_PKG}/intrinsic/core/__bind__.cpp
  ${RXF_PKG}/intrinsic/band/__bind__.cpp
  ${RXF_PKG}/intrinsic/index/__bind__.cpp
  ${RXF_PKG}/intrinsic/bootstrap/__bind__.cpp
  ${RXF_PKG}/intrinsic/compiler/__bind__.cpp
  ${RXF_PKG}/intrinsic/flow/__bind__.cpp
  ${RXF_PKG}/intrinsic/edition/__bind__.cpp
  ${RXF_PKG}/intrinsic/op/__bind__.cpp)
target_link_libraries(core PRIVATE rxf_floor)
target_include_directories(core PRIVATE ${RXF_SRC})

set(RXF_EXT_DEST "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}")
if(DEFINED SKBUILD_PLATLIB_DIR)
  set(RXF_EXT_DEST "${SKBUILD_PLATLIB_DIR}")
endif()
install(TARGETS core LIBRARY DESTINATION "${RXF_EXT_DEST}")

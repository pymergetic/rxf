# rxf — the band tool. One make: the floor's units as C11 objects,
# the driver as C++20 under the strict flags (the seat law), the
# binary at tools/rxf/rxf.
#
#   make            build tools/rxf/rxf
#   make test       build + the suite's cli proof (pytest tests/test_rxf_cli.py)
#
# The package root is the tree this Makefile lives in (../../).

ROOT := ../..
SRC := $(ROOT)/src/pymergetic/rxf
BIN := rxf
OBJ_DIR := build

C11_FLAGS := -std=c11 -Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic
CPP20_FLAGS := -std=c++20 -Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic

UNITS := $(wildcard $(SRC)/intrinsic/core/*.c) \
         $(wildcard $(SRC)/intrinsic/band/*.c) \
         $(wildcard $(SRC)/intrinsic/index/*.c) \
         $(wildcard $(SRC)/intrinsic/bootstrap/*.c) \
         $(wildcard $(SRC)/intrinsic/compiler/*.c) \
         $(wildcard $(SRC)/intrinsic/flow/*.c) \
         $(wildcard $(SRC)/intrinsic/edition/*.c) \
         $(wildcard $(SRC)/intrinsic/run/*.c) \
         $(wildcard $(SRC)/intrinsic/alloc/*.c) \
         $(wildcard $(SRC)/intrinsic/compress/*.c) \
         $(wildcard $(SRC)/intrinsic/op/*.c)

DRIVERS := main.cpp cmd_cc.cpp cmd_band.cpp cmd_rx.cpp cmd_image.cpp
HEADERS := cli_util.hpp genesis.hpp

OBJS := $(patsubst $(SRC)/intrinsic/%.c,$(OBJ_DIR)/%.o,$(UNITS))

.PHONY: all test clean

all: $(BIN)

$(OBJ_DIR)/%.o: $(SRC)/intrinsic/%.c
	@mkdir -p $(dir $@)
	$(CC) $(C11_FLAGS) -I$(ROOT)/src -c $< -o $@

$(BIN): $(DRIVERS) $(HEADERS) $(OBJS)
	$(CXX) $(CPP20_FLAGS) -I$(ROOT)/src $(DRIVERS) $(OBJS) -o $@

test: $(BIN)
	cd $(ROOT) && .venv/bin/python -m pytest tests/test_rxf_cli.py -v

clean:
	rm -rf $(OBJ_DIR) $(BIN)

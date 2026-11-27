all:
	@echo "Write this Makefile by your self."

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	verilator --cc --exe --build -j 2 --trace-fst vsrc/top.v csrc/main.cpp
	./obj_dir/Vtop

ifneq ($(filter board-switch board-switch-build,$(MAKECMDGOALS)),)
include $(NVBOARD_HOME)/scripts/nvboard.mk

SW_DIR := obj_dir/board-switch
SW_BIND := $(SW_DIR)/switch_bind.cpp
SW_BIN := $(SW_DIR)/Vtop
SW_SRCS := vsrc/top.v csrc/board_switch.cpp $(SW_BIND)

.PHONY: board-switch-build board-switch

board-switch-build: $(SW_BIN)

board-switch: board-switch-build
	$(call git_commit, "sim RTL")
	./$(SW_BIN)

$(SW_BIND): constr/switch.nxdc $(NVBOARD_HOME)/scripts/auto_pin_bind.py $(NVBOARD_HOME)/board/N4
	mkdir -p $(SW_DIR)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $< $@.tmp
	mv $@.tmp $@

$(SW_BIN): $(SW_SRCS) $(NVBOARD_ARCHIVE) Makefile
	verilator --cc --exe --build -j 2 --top-module top \
		--Mdir $(SW_DIR) \
		-CFLAGS "$(addprefix -I,$(INC_PATH)) $(shell sdl2-config --cflags)" \
		-LDFLAGS "$(NVBOARD_ARCHIVE) $(LDFLAGS)" \
		$(abspath $(SW_SRCS))
endif

include ../Makefile

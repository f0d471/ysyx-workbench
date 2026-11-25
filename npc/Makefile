all:
	@echo "Write this Makefile by your self."

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	verilator --cc --exe --build -j 2 --trace-fst vsrc/top.v csrc/main.cpp
	./obj_dir/Vtop

include ../Makefile

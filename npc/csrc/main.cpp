#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <verilated.h>
#include "Vtop.h"

int main(int argc, char** argv, char** envp) {
  Verilated::commandArgs(argc, argv);
  Vtop* top = new Vtop;

  for (int i = 0; i < 100; i++) {
    int a = rand() & 1;
    int b = rand() & 1;
    top->a = a;
    top->b = b;
    top->eval();
    printf("a = %d, b = %d, f = %d\n", a, b, top->f);
    assert(top->f == (a ^ b));
  }

  top->final();
  delete top;
  return 0;
}
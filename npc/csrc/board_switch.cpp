#include <SDL.h>
#include <nvboard.h>
#include "Vtop.h"

void nvboard_bind_all_pins(Vtop* top);

int main(){
    Vtop dut;
    dut.a = 0;
    dut.b = 0;
    dut.eval();

    nvboard_bind_all_pins(&dut);
    nvboard_init();

    for (;;) {
      nvboard_update();
      dut.eval();
      SDL_Delay(5);
    }
}
#include "pico/stdlib.h"

/* Build probe only. This is not flight-controller firmware. */
int main(void) {
    for (;;) {
        tight_loop_contents();
    }
}

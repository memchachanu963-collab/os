#include "exception_metadata.h"
#include "interrupt.h"
#include "serial.h"

static void halt_forever(void)
{
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

void interrupt_dispatch(interrupt_frame_t *frame)
{
    serial_write("EXCEPTION ");
    serial_write_dec(frame->vector);
    serial_write(": ");

    if (frame->vector < CPU_EXCEPTION_COUNT) {
        serial_write(cpu_exception_names[frame->vector]);
    } else {
        serial_write("Unexpected interrupt");
    }

    serial_write("; error code: ");
    if (frame->vector < CPU_EXCEPTION_COUNT &&
        cpu_exception_has_error_code(frame->vector)) {
        serial_write_hex(frame->error_code);
    } else {
        serial_write("none");
    }
    serial_write("; RIP=");
    serial_write_hex(frame->rip);
    serial_write("\n");

    if (frame->vector == 3) {
        return;
    }

    serial_write("Fatal CPU exception; halting\n");
    halt_forever();
}

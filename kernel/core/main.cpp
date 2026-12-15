#include <stdint.h>
#include "console.hpp"
#include "../../system/shell/shell.hpp"
#include "../include/atl2s/ring3.hpp"

static void square_halt() {
    console_write("System halted.\n");
    for (;;) __asm__ __volatile__("cli; hlt");
}

static void square_reboot() {
    console_write("Rebooting...\n");
    uint8_t status = 0x02;
    while (status & 0x02)
        __asm__ __volatile__("inb $0x64,%0" : "=a"(status));
    __asm__ __volatile__("outb %0,$0x64" : : "a"((uint8_t)0xFE));
    square_halt();
}

extern "C" void kernel_main(void* boot) {
    (void)boot;
    console_clear();
    console_write("ATL2S SQUARE kernel 0.2.0-dev\n");
    console_write("A2BP boot handoff received.\n");

    if (ATL2S::Arch::initialize_userspace())
        console_write("[RING3] i386 user-mode environment initialized.\n\n");
    else
        console_write("[RING3] User-mode initialization failed.\n\n");

    shell_run(
        "SQUARE",
        "ATL2S SQUARE: power-of-two PC edition. Legacy BIOS / 32-bit kernel.",
        "ATL2S SQUARE 0.2.0-dev | A2BP 1",
        square_halt,
        square_reboot
    );
}

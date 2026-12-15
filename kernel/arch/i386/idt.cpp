#include <stdint.h>
#include <stddef.h>
#include "../../include/atl2s/ring3.hpp"
#include "../../core/console.hpp"

namespace {
struct __attribute__((packed)) IdtEntry { uint16_t low; uint16_t selector; uint8_t zero; uint8_t flags; uint16_t high; };
struct __attribute__((packed)) IdtPointer { uint16_t limit; uint32_t base; };
IdtEntry idt[256];
extern "C" void i386_isr0(); extern "C" void i386_isr1(); extern "C" void i386_isr2(); extern "C" void i386_isr3();
extern "C" void i386_isr4(); extern "C" void i386_isr5(); extern "C" void i386_isr6(); extern "C" void i386_isr7();
extern "C" void i386_isr8(); extern "C" void i386_isr9(); extern "C" void i386_isr10(); extern "C" void i386_isr11();
extern "C" void i386_isr12(); extern "C" void i386_isr13(); extern "C" void i386_isr14(); extern "C" void i386_isr15();
extern "C" void i386_isr16(); extern "C" void i386_isr17(); extern "C" void i386_isr18(); extern "C" void i386_isr19();
extern "C" void i386_isr20(); extern "C" void i386_isr21(); extern "C" void i386_isr22(); extern "C" void i386_isr23();
extern "C" void i386_isr24(); extern "C" void i386_isr25(); extern "C" void i386_isr26(); extern "C" void i386_isr27();
extern "C" void i386_isr28(); extern "C" void i386_isr29(); extern "C" void i386_isr30(); extern "C" void i386_isr31();
extern "C" void i386_isr128();
void* const handlers[32] = { (void*)i386_isr0,(void*)i386_isr1,(void*)i386_isr2,(void*)i386_isr3,(void*)i386_isr4,(void*)i386_isr5,(void*)i386_isr6,(void*)i386_isr7,(void*)i386_isr8,(void*)i386_isr9,(void*)i386_isr10,(void*)i386_isr11,(void*)i386_isr12,(void*)i386_isr13,(void*)i386_isr14,(void*)i386_isr15,(void*)i386_isr16,(void*)i386_isr17,(void*)i386_isr18,(void*)i386_isr19,(void*)i386_isr20,(void*)i386_isr21,(void*)i386_isr22,(void*)i386_isr23,(void*)i386_isr24,(void*)i386_isr25,(void*)i386_isr26,(void*)i386_isr27,(void*)i386_isr28,(void*)i386_isr29,(void*)i386_isr30,(void*)i386_isr31 };
void set_gate(uint8_t vector, void* handler, uint8_t flags) {
    uint32_t address = reinterpret_cast<uint32_t>(handler);
    idt[vector].low = address & 0xFFFF; idt[vector].selector = 0x08;
    idt[vector].zero = 0; idt[vector].flags = flags; idt[vector].high = address >> 16;
}
}
extern "C" void i386_idt_initialize() {
    for (unsigned i=0;i<256;++i) { idt[i].low=0; idt[i].selector=0; idt[i].zero=0; idt[i].flags=0; idt[i].high=0; }
    for (uint8_t i=0;i<32;++i) set_gate(i, handlers[i], 0x8E);
    set_gate(0x80, (void*)i386_isr128, 0xEE); // present, DPL3, 32-bit interrupt gate
    IdtPointer pointer = { static_cast<uint16_t>(sizeof(idt)-1), reinterpret_cast<uint32_t>(idt) };
    __asm__ __volatile__("lidt %0" : : "m"(pointer));
}

extern "C" volatile uint32_t ring3_saved_esp;
extern "C" volatile uint32_t ring3_exit_code;
extern "C" uint32_t i386_exception_dispatch(uint32_t vector, uint32_t error, uint32_t eip, uint32_t cs) {
    if ((cs & 3u) == 3u) {
        const uint32_t fault_vector = vector;
        console_write("\n[SQUARE] User process faulted: vector ");
        char digits[12]; unsigned n=0; do { digits[n++]=(char)('0'+vector%10); vector/=10; } while(vector && n<sizeof(digits));
        while(n) console_put(digits[--n]);
        console_write(". Process terminated.\n");
        ring3_exit_code = 128u + fault_vector;
        return 1;
    }
    (void)error; (void)eip;
    console_write("\n[SQUARE] Fatal kernel exception. System halted.\n");
    for (;;) __asm__ __volatile__("cli; hlt");
}

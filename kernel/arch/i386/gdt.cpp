#include <stdint.h>
#include <stddef.h>

namespace {
struct __attribute__((packed)) GdtEntry { uint16_t limit_low; uint16_t base_low; uint8_t base_mid; uint8_t access; uint8_t granularity; uint8_t base_high; };
struct __attribute__((packed)) GdtPointer { uint16_t limit; uint32_t base; };
struct __attribute__((packed)) Tss32 {
    uint16_t prev, prev_hi; uint32_t esp0; uint16_t ss0, ss0_hi;
    uint32_t esp1; uint16_t ss1, ss1_hi; uint32_t esp2; uint16_t ss2, ss2_hi;
    uint32_t cr3, eip, eflags, eax, ecx, edx, ebx, esp, ebp, esi, edi;
    uint16_t es, es_hi, cs, cs_hi, ss, ss_hi, ds, ds_hi, fs, fs_hi, gs, gs_hi, ldt, ldt_hi;
    uint16_t trap, iomap;
};
GdtEntry gdt[6];
Tss32 tss;
uint8_t syscall_stack[16384] __attribute__((aligned(16)));
void set_entry(unsigned i, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags) {
    gdt[i].limit_low = limit & 0xFFFF; gdt[i].base_low = base & 0xFFFF;
    gdt[i].base_mid = (base >> 16) & 0xFF; gdt[i].access = access;
    gdt[i].granularity = ((limit >> 16) & 0x0F) | (flags & 0xF0);
    gdt[i].base_high = (base >> 24) & 0xFF;
}
extern "C" void i386_load_gdt(const GdtPointer*);
extern "C" void i386_load_tr(uint16_t);
}

extern "C" { volatile uint32_t ring3_saved_esp = 0; }

extern "C" void i386_gdt_initialize() {
    set_entry(0, 0, 0, 0, 0);
    set_entry(1, 0, 0xFFFFF, 0x9A, 0xC0); // Ring 0 code
    set_entry(2, 0, 0xFFFFF, 0x92, 0xC0); // Ring 0 data
    set_entry(3, 0, 0xFFFFF, 0xFA, 0xC0); // Ring 3 code
    set_entry(4, 0, 0xFFFFF, 0xF2, 0xC0); // Ring 3 data
    for (unsigned i = 0; i < sizeof(tss); ++i) reinterpret_cast<uint8_t*>(&tss)[i] = 0;
    tss.ss0 = 0x10;
    tss.esp0 = reinterpret_cast<uint32_t>(syscall_stack + sizeof(syscall_stack));
    tss.iomap = sizeof(tss);
    set_entry(5, reinterpret_cast<uint32_t>(&tss), sizeof(tss) - 1, 0x89, 0x00);
    GdtPointer pointer = { static_cast<uint16_t>(sizeof(gdt) - 1), reinterpret_cast<uint32_t>(gdt) };
    i386_load_gdt(&pointer);
    i386_load_tr(0x28);
}

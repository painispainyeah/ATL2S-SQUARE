#include <stdint.h>
#include <stddef.h>
#include "../../include/atl2s/ring3.hpp"

extern "C" uint8_t __bss_end;

namespace {
static constexpr uint32_t PAGE_PRESENT=0x001, PAGE_WRITE=0x002, PAGE_USER=0x004;
static constexpr uint32_t USER_BASE=0x40000000u;
static constexpr uint32_t USER_IMAGE_SIZE=2u*1024u*1024u;
static constexpr uint32_t USER_STACK_SIZE=64u*1024u;
static constexpr uint32_t PAGE_SIZE=4096u;
uint32_t page_directory[1024] __attribute__((aligned(4096)));
uint32_t kernel_page_table[1024] __attribute__((aligned(4096)));
uint32_t user_page_table[1024] __attribute__((aligned(4096)));
uint8_t user_image[USER_IMAGE_SIZE] __attribute__((aligned(4096)));
uint8_t user_stack[USER_STACK_SIZE] __attribute__((aligned(4096)));
bool initialized=false;
extern "C" void i386_gdt_initialize();
extern "C" void i386_idt_initialize();
}

namespace ATL2S { namespace Arch {
bool initialize_userspace() {
    if (initialized) return true;
    const uint32_t limit = 4u * 1024u * 1024u;
    const uint32_t pd = reinterpret_cast<uint32_t>(page_directory);
    const uint32_t kt = reinterpret_cast<uint32_t>(kernel_page_table);
    const uint32_t ut = reinterpret_cast<uint32_t>(user_page_table);
    const uint32_t image = reinterpret_cast<uint32_t>(user_image);
    const uint32_t stack = reinterpret_cast<uint32_t>(user_stack);
    if (reinterpret_cast<uint32_t>(&__bss_end) > limit ||
        pd + sizeof(page_directory) > limit ||
        kt + sizeof(kernel_page_table) > limit ||
        ut + sizeof(user_page_table) > limit ||
        image + sizeof(user_image) > limit ||
        stack + sizeof(user_stack) > limit)
        return false;
    for (unsigned i=0;i<1024;++i) { page_directory[i]=0; kernel_page_table[i]=0; user_page_table[i]=0; }
    // Identity-map the first 4 MiB as supervisor-only. The BIOS kernel, stack,
    // VGA memory and statically allocated page structures all live in this range.
    for (uint32_t i=0;i<1024;++i) kernel_page_table[i]=(i*PAGE_SIZE)|PAGE_PRESENT|PAGE_WRITE;
    page_directory[0]=(reinterpret_cast<uint32_t>(kernel_page_table))|PAGE_PRESENT|PAGE_WRITE;
    // Map user image and stack into a separate 32-bit virtual region.
    const uint32_t image_phys=reinterpret_cast<uint32_t>(user_image);
    const uint32_t stack_phys=reinterpret_cast<uint32_t>(user_stack);
    for (uint32_t i=0;i<USER_IMAGE_SIZE/PAGE_SIZE;++i)
        user_page_table[i]=(image_phys+i*PAGE_SIZE)|PAGE_PRESENT|PAGE_WRITE|PAGE_USER;
    const uint32_t stack_index=USER_IMAGE_SIZE/PAGE_SIZE;
    for (uint32_t i=0;i<USER_STACK_SIZE/PAGE_SIZE;++i)
        user_page_table[stack_index+i]=(stack_phys+i*PAGE_SIZE)|PAGE_PRESENT|PAGE_WRITE|PAGE_USER;
    page_directory[USER_BASE>>22]=(reinterpret_cast<uint32_t>(user_page_table))|PAGE_PRESENT|PAGE_WRITE|PAGE_USER;
    i386_gdt_initialize();
    i386_idt_initialize();
    uint32_t cr3=reinterpret_cast<uint32_t>(page_directory);
    __asm__ __volatile__("mov %0, %%cr3" : : "r"(cr3) : "memory");
    uint32_t cr0; __asm__ __volatile__("mov %%cr0,%0":"=r"(cr0));
    cr0 |= 0x80010000u; // paging + supervisor write protect
    __asm__ __volatile__("mov %0,%%cr0"::"r"(cr0):"memory");
    initialized=true;
    return true;
}

extern "C" uint8_t* i386_user_image_base() { return user_image; }
extern "C" uint32_t i386_user_image_capacity() { return USER_IMAGE_SIZE; }
extern "C" uint32_t i386_user_stack_top() { return USER_BASE+USER_IMAGE_SIZE+USER_STACK_SIZE-16; }
extern "C" void i386_clear_user_stack() { for (uint32_t i=0;i<USER_STACK_SIZE;++i) user_stack[i]=0; }
}}

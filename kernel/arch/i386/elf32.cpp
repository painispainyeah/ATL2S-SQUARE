#include <stdint.h>
#include <stddef.h>
#include "../../include/atl2s/ring3.hpp"
#include "../../core/console.hpp"
#include <a2fs/ondisk.hpp>

extern "C" uint8_t* i386_user_image_base();
extern "C" uint32_t i386_user_image_capacity();
extern "C" uint32_t i386_user_stack_top();
extern "C" void i386_clear_user_stack();
extern "C" void i386_enter_user(uint32_t entry,uint32_t stack);
extern "C" volatile uint32_t ring3_exit_code;

namespace {
uint16_t u16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1])<<8); }
uint32_t u32(const uint8_t* p) { return uint32_t(p[0]) | (uint32_t(p[1])<<8) | (uint32_t(p[2])<<16) | (uint32_t(p[3])<<24); }
}
namespace ATL2S { namespace Arch {
bool run_user_elf32(const uint8_t* elf,uint32_t size,uint32_t* exit_code) {
    if (!elf || size<52 || !initialize_userspace()) return false;
    if (elf[0]!=0x7F || elf[1]!='E' || elf[2]!='L' || elf[3]!='F' || elf[4]!=1 || elf[5]!=1 || elf[6]!=1) return false;
    if (u16(elf+16)!=2 || u16(elf+18)!=3 || u32(elf+20)!=1) return false;
    uint32_t entry=u32(elf+24), phoff=u32(elf+28);
    uint16_t ehsize=u16(elf+40), phentsize=u16(elf+42), phnum=u16(elf+44);
    if (ehsize<52 || phentsize<32 || !phnum || phoff>size || uint32_t(phnum)>(size-phoff)/phentsize) return false;
    uint8_t* image=i386_user_image_base(); uint32_t capacity=i386_user_image_capacity();
    for (uint32_t i=0;i<capacity;++i) image[i]=0;
    i386_clear_user_stack();
    bool loaded=false, executable_entry=false;
    for (uint16_t i=0;i<phnum;++i) {
        const uint8_t* ph=elf+phoff+uint32_t(i)*phentsize;
        uint32_t type=u32(ph);
        if (type==2 || type==3) return false; // no dynamic linker / interpreter
        if (type!=1) continue;
        uint32_t offset=u32(ph+4), vaddr=u32(ph+8), filesz=u32(ph+16), memsz=u32(ph+20), flags=u32(ph+24);
        if (!memsz || filesz>memsz || offset>size || filesz>size-offset) return false;
        if (vaddr<0x40000000u || vaddr-0x40000000u>=capacity || memsz>capacity-(vaddr-0x40000000u)) return false;
        uint32_t relative=vaddr-0x40000000u;
        for (uint32_t j=0;j<filesz;++j) image[relative+j]=elf[offset+j];
        loaded=true;
        if ((flags&1u) && entry>=vaddr && entry-vaddr<memsz) executable_entry=true;
    }
    if (!loaded || !executable_entry) return false;
    ring3_exit_code=0;
    console_write("[RING3] Entering i386 userspace...\n");
    i386_enter_user(entry,i386_user_stack_top());
    if (exit_code) *exit_code=ring3_exit_code;
    console_write("[RING3] Process returned to shell. Exit code: ");
    uint32_t value=ring3_exit_code; char digits[12]; unsigned n=0;
    do { digits[n++]=char('0'+value%10); value/=10; } while(value && n<sizeof(digits));
    while (n) console_put(digits[--n]);
    console_put('\n');
    return true;
}

bool run_user_a2ex(const uint8_t* file,uint32_t size,uint32_t* exit_code) {
    if (!file || size<64 || file[0]!='A' || file[1]!='2' || file[2]!='E' || file[3]!='X') return false;
    if (u16(file+4)!=1 || u16(file+6)>0 || u32(file+8)!=64 || u16(file+12)!=1 || u16(file+14)!=1 || u32(file+16)!=0) return false;
    uint32_t offset=u32(file+20); // low half of payload_offset
    if (u32(file+24)!=0) return false; // payload_offset must fit 32 bits
    uint32_t payload_size=u32(file+28);
    if (u32(file+32)!=0 || offset!=64 || payload_size!=size-offset) return false;
    uint32_t payload_crc=u32(file+36), header_crc=u32(file+40);
    uint8_t header[64]; for (unsigned i=0;i<64;++i) header[i]=file[i];
    header[40]=header[41]=header[42]=header[43]=0;
    if (a2fs::crc32c(header,64)!=header_crc || a2fs::crc32c(file+offset,payload_size)!=payload_crc) return false;
    return run_user_elf32(file+offset,payload_size,exit_code);
}
}}

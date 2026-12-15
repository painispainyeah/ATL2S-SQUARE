#include <stdint.h>
#include "../../include/atl2s/ring3.hpp"
#include "../../core/console.hpp"
#include "../../drivers/storage/a2fs.hpp"
#include "../../include/atl2s/keyboard.hpp"

static constexpr uint32_t USER_BASE=0x40000000u;
static constexpr uint32_t USER_END=0x40210000u;
static constexpr uint32_t EXIT_MAGIC=0xA2E00001u;
extern "C" { volatile uint32_t ring3_exit_code = 0; }

struct SyscallFrame {
    uint32_t edi,esi,ebp,esp_dummy,ebx,edx,ecx,eax;
    uint32_t eip,cs,eflags,useresp,ss;
};
static bool valid_range(uint32_t p,uint32_t n) {
    if (p<USER_BASE || p>USER_END) return false;
    return n<=USER_END-p;
}
static bool copy_path(uint32_t p,char* out) {
    if (!out || !valid_range(p,1)) return false;
    const char* s=reinterpret_cast<const char*>(p);
    for (uint32_t i=0;i<256;++i) {
        if (!valid_range(p+i,1)) return false;
        out[i]=s[i];
        if (!out[i]) return i!=0;
    }
    out[255]=0; return false;
}
extern "C" void i386_syscall_dispatch(SyscallFrame* f) {
    if (!f) return;
    switch (f->eax) {
        case 0: ring3_exit_code=f->ebx; f->eax=EXIT_MAGIC; return;
        case 1: {
            if (!valid_range(f->ebx,f->ecx)) { f->eax=static_cast<uint32_t>(-14); return; }
            const char* s=reinterpret_cast<const char*>(f->ebx);
            for (uint32_t i=0;i<f->ecx;++i) console_put(s[i]);
            f->eax=f->ecx; return;
        }
        case 2: f->eax=static_cast<uint8_t>(keyboard_getchar()); return;
        case 3: {
            char path[256];
            if (!copy_path(f->ebx,path) || !valid_range(f->ecx,f->edx) || !f->edx) { f->eax=static_cast<uint32_t>(-14); return; }
            uint64_t bytes=0;
            auto status=ATL2S::A2FS::read(path,reinterpret_cast<void*>(f->ecx),f->edx,&bytes);
            f->eax=status==ATL2S::A2FS::Status::OK ? static_cast<uint32_t>(bytes) : static_cast<uint32_t>(-static_cast<int32_t>(status));
            return;
        }
        case 4: {
            char path[256];
            if (!copy_path(f->ebx,path) || !valid_range(f->ecx,f->edx)) { f->eax=static_cast<uint32_t>(-14); return; }
            auto status=ATL2S::A2FS::write(path,reinterpret_cast<const void*>(f->ecx),f->edx);
            f->eax=status==ATL2S::A2FS::Status::OK ? 0u : static_cast<uint32_t>(-static_cast<int32_t>(status));
            return;
        }
        case 5: console_clear(); f->eax=0; return;
        default: f->eax=static_cast<uint32_t>(-38); return;
    }
}

#ifndef ATL2S_USER_SYSCALL_H
#define ATL2S_USER_SYSCALL_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline int32_t atl2s_syscall0(uint32_t number) {
    uint32_t result=number;
    __asm__ __volatile__("int $0x80" : "+a"(result) : : "memory", "cc");
    return (int32_t)result;
}
static inline int32_t atl2s_syscall1(uint32_t number,uint32_t a) {
    uint32_t result=number;
    __asm__ __volatile__("int $0x80" : "+a"(result) : "b"(a) : "memory", "cc");
    return (int32_t)result;
}
static inline int32_t atl2s_syscall2(uint32_t number,uint32_t a,uint32_t b) {
    uint32_t result=number;
    __asm__ __volatile__("int $0x80" : "+a"(result) : "b"(a),"c"(b) : "memory", "cc");
    return (int32_t)result;
}
static inline int32_t atl2s_syscall3(uint32_t number,uint32_t a,uint32_t b,uint32_t c) {
    uint32_t result=number;
    __asm__ __volatile__("int $0x80" : "+a"(result) : "b"(a),"c"(b),"d"(c) : "memory", "cc");
    return (int32_t)result;
}

static inline __attribute__((noreturn)) void atl2s_exit(uint32_t code) { (void)atl2s_syscall1(0,code); for (;;) __asm__ __volatile__("hlt"); }
static inline int32_t atl2s_write(const void* data,uint32_t length) { return atl2s_syscall2(1,(uint32_t)data,length); }
static inline int32_t atl2s_read_key(void) { return atl2s_syscall0(2); }
static inline int32_t atl2s_read_file(const char* path,void* buffer,uint32_t capacity) { return atl2s_syscall3(3,(uint32_t)path,(uint32_t)buffer,capacity); }
static inline int32_t atl2s_write_file(const char* path,const void* buffer,uint32_t length) { return atl2s_syscall3(4,(uint32_t)path,(uint32_t)buffer,length); }
static inline int32_t atl2s_clear(void) { return atl2s_syscall0(5); }

#ifdef __cplusplus
}
#endif
#endif

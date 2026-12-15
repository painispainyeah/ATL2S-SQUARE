#ifndef ATL2S_RING3_HPP
#define ATL2S_RING3_HPP

#include <stdint.h>

namespace ATL2S { namespace Arch {
bool initialize_userspace();
bool run_user_elf32(const uint8_t* elf, uint32_t size, uint32_t* exit_code);
bool run_user_a2ex(const uint8_t* file, uint32_t size, uint32_t* exit_code);
}}

#endif

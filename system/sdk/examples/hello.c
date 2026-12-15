#include <atl2s/syscall.h>

int main(void) {
    static const char message[] = "Hello from ATL2S SQUARE Ring 3!\n";
    atl2s_write(message, (uint32_t)(sizeof(message) - 1));
    return 0;
}

#include <stdint.h>

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ __volatile__("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

namespace
{
/* Set-1 scan-code tables. The second table is used while Shift is held. */
static const char normal_map[128] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=','\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n',0,'a','s',
    'd','f','g','h','j','k','l',';','\'','`',0,'\\','z','x','c','v',
    'b','n','m',',','.','/',0,'*',0,' ',0
};

static const char shifted_map[128] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+','\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n',0,'A','S',
    'D','F','G','H','J','K','L',':','"','~',0,'|','Z','X','C','V',
    'B','N','M','<','>','?',0,'*',0,' ',0
};

bool left_shift = false;
bool right_shift = false;
bool control = false;
bool caps_lock = false;
}

char keyboard_getchar()
{
    bool extended = false;

    for (;;)
    {
        /* Poll the controller. Ring 3 is entered with IF clear, intentionally. */
        if ((inb(0x64) & 0x01u) == 0)
            continue;

        const uint8_t scan = inb(0x60);

        if (scan == 0xE0)
        {
            extended = true;
            continue;
        }

        const bool released = (scan & 0x80u) != 0;
        const uint8_t code = scan & 0x7Fu;

        if (!extended && code == 0x2A) { left_shift = !released; continue; }
        if (!extended && code == 0x36) { right_shift = !released; continue; }
        if (code == 0x1D) { control = !released; extended = false; continue; }
        if (!extended && code == 0x3A)
        {
            if (!released) caps_lock = !caps_lock;
            continue;
        }

        if (released)
        {
            extended = false;
            continue;
        }

        if (extended)
        {
            extended = false;
            switch (code)
            {
                case 0x48: return static_cast<char>(0x80); /* Up */
                case 0x50: return static_cast<char>(0x81); /* Down */
                case 0x4B: return static_cast<char>(0x82); /* Left */
                case 0x4D: return static_cast<char>(0x83); /* Right */
                case 0x47: return static_cast<char>(0x84); /* Home */
                case 0x4F: return static_cast<char>(0x85); /* End */
                case 0x53: return static_cast<char>(0x86); /* Delete */
                default: continue;
            }
        }

        if (control)
        {
            /* The editor's Ctrl+Q and Ctrl+S shortcuts. */
            if (code == 0x10) return static_cast<char>(0x11); /* Ctrl+Q */
            if (code == 0x1F) return static_cast<char>(0x13); /* Ctrl+S */
            if (code == 0x2E) return static_cast<char>(0x03); /* Ctrl+C */
            continue;
        }

        if (code >= sizeof(normal_map))
            continue;

        const bool shift = left_shift || right_shift;
        char value = shift ? shifted_map[code] : normal_map[code];
        if (!value)
            continue;

        /* Caps Lock affects letters only; Shift reverses its effect. */
        if (code >= 0x10 && code <= 0x32)
        {
            const bool letter = (value >= 'a' && value <= 'z') ||
                                (value >= 'A' && value <= 'Z');
            if (letter && caps_lock != shift)
            {
                if (value >= 'a' && value <= 'z') value = char(value - 'a' + 'A');
                else if (value >= 'A' && value <= 'Z') value = char(value - 'A' + 'a');
            }
        }
        return value;
    }
}

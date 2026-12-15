
#include <stdint.h>

/*
 * GCC's freestanding 32-bit runtime helper for unsigned 64-bit division.
 *
 * Implements binary long division without using / or %, so the compiler
 * cannot recursively generate another __udivmoddi4 reference.
 */
uint64_t __udivmoddi4(
    uint64_t numerator,
    uint64_t denominator,
    uint64_t* remainder
)
{
    if (denominator == 0)
    {
        if (remainder)
            *remainder = 0;

        return UINT64_MAX;
    }

    uint64_t quotient = 0;
    uint64_t rem = 0;

    for (int bit = 63; bit >= 0; --bit)
    {
        uint64_t carry = rem >> 63;

        rem = (rem << 1) | ((numerator >> bit) & 1ULL);

        if (carry || rem >= denominator)
        {
            rem -= denominator;
            quotient |= (1ULL << bit);
        }
    }

    if (remainder)
        *remainder = rem;

    return quotient;
}

uint64_t __udivdi3(uint64_t numerator, uint64_t denominator)
{
    return __udivmoddi4(numerator, denominator, 0);
}

uint64_t __umoddi3(uint64_t numerator, uint64_t denominator)
{
    uint64_t remainder = 0;

    __udivmoddi4(numerator, denominator, &remainder);

    return remainder;
}

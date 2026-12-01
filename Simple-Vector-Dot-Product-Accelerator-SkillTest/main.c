#include <stdint.h>

#define LENGTH 16
#define DPC ((volatile uint32_t *)0x20000000UL)
enum { CONTROL = 32, STATUS, RESULT };
enum { IDLE, BUSY, DONE };

extern uint64_t mac_probe(void);

static void print(const char *text)
{
    register unsigned long operation asm("a0") = 4;
    register const char *argument asm("a1") = text;
    asm volatile(
        ".option push\n.option norvc\n.balign 16\n"
        "slli zero, zero, 0x1f\nebreak\nsrai zero, zero, 7\n"
        ".option pop"
        : "+r"(operation) : "r"(argument) : "memory");
}

static void print_results(unsigned test, uint32_t cpu, uint32_t dpc, uint32_t expected)
{
    char line[] = "DOT test=0 cpu=00000000 dpc=00000000 expected=00000000\n";
    static const char hex[] = "0123456789abcdef";
    uint32_t results[] = {cpu, dpc, expected};
    const unsigned offsets[] = {15, 28, 46};
    line[9] = '0' + test;
    for (unsigned i = 0; i < 3; ++i)
        for (unsigned digit = 0; digit < 8; ++digit)
            line[offsets[i] + digit] = hex[(results[i] >> (28 - 4 * digit)) & 15];
    print(line);
}

static int exercise(unsigned test)
{
    uint32_t a[LENGTH], b[LENGTH];
    uint32_t expected = 0;
    uint64_t cpu_acc = 0;
    for (unsigned i = 0; i < LENGTH; ++i)
    {
        a[i] = test == 1 ? UINT32_MAX - i : i + 1;
        b[i] = test == 0 ? 1 : test == 1 ? 0x80000001u + i : 0;
        expected += a[i] * b[i];
    }
    for (unsigned i = 0; i < LENGTH; ++i)
    {
        asm volatile(".insn r 0x0b, 0, 0x2a, %0, %1, %2"
                     : "+r"(cpu_acc) : "r"((uint64_t)a[i]), "r"((uint64_t)b[i]));
    }
    if (DPC[STATUS] != IDLE)
        return 1;
    for (unsigned i = 0; i < LENGTH; ++i)
    {
        DPC[i] = a[i];
        DPC[LENGTH + i] = b[i];
    }
    DPC[CONTROL] = 1;
    unsigned seen_busy = 0;
    for (unsigned poll = 0; poll < 32; ++poll)
    {
        const uint32_t state = DPC[STATUS];
        if (state == DONE)
        {
            const uint32_t result = DPC[RESULT];
            print_results(test, (uint32_t)cpu_acc, result, expected);
            DPC[CONTROL] = 0;
            return !seen_busy || result != expected || (uint32_t)cpu_acc != expected
                || (test == 0 && result != 136);
        }
        if (state == BUSY)
            seen_busy = 1;
    }
    return 1;
}

int main(void)
{
    if (mac_probe() != UINT64_C(0x40000000a))
    {
        print("MAC probe failed\n");
        return 1;
    }
    print("MAC probe passed\n");
    for (unsigned test = 0; test < 3; ++test)
        if (exercise(test))
            return 1;
    print("All dot-product cases passed\n");
    return 0;
}

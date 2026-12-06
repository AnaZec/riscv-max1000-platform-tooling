
#include <stdint.h>

int main()
{
    constexpr uintptr_t leds_address = 0x10000000u;
    constexpr uint8_t led_pattern = 0x21u;  // LED1 and LED6 on.

    volatile uint8_t* const leds =
        reinterpret_cast<volatile uint8_t*>(leds_address);
    *leds = led_pattern;

    for (;;) {
    }
}

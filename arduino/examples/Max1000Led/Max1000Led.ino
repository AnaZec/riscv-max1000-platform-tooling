#include <stdint.h>

void setup()
{
    constexpr uintptr_t leds_address = 0x10000000u;
    constexpr uint8_t led_pattern = 0x21u;
    volatile uint8_t* const leds =
        reinterpret_cast<volatile uint8_t*>(leds_address);
    *leds = led_pattern;
}

void loop()
{
}

/**
 * Copyright (c) 2021 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <array>
#include <cstdint>
#include <cstdio>
#include <string_view>

#include "pico/binary_info.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "raspberry26x32.h"
#include "ssd1306.hpp"

/* Example code to talk to an SSD1306-based OLED display

   The SSD1306 is an OLED/PLED driver chip, capable of driving displays up to
   128x64 pixels.

   NOTE: Ensure the device is capable of being driven at 3.3v NOT 5v. The Pico
   GPIO (and therefore I2C) cannot be used at 5v.

   You will need to use a level shifter on the I2C lines if you want to run the
   board at 5v.

   Connections on Raspberry Pi Pico board, other boards may vary.

   GPIO PICO_DEFAULT_I2C_SDA_PIN (on Pico this is GP4 (pin 6)) -> SDA on display
   board
   GPIO PICO_DEFAULT_I2C_SCL_PIN (on Pico this is GP5 (pin 7)) -> SCL on
   display board
   3.3v (pin 36) -> VCC on display board
   GND (pin 38)  -> GND on display board
*/

#ifdef i2c_default

namespace {

constexpr std::array<std::string_view, 8> story_text{
    "A long time ago",
    "  on an OLED ",
    "   display",
    " far far away",
    "Lived a small",
    "red raspberry",
    "by the name of",
    "    PICO",
};

void flash_intro(ssd1306::Ssd1306 &display) noexcept {
    for (int i = 0; i < 3; i++) {
        display.all_pixels_on();
        sleep_ms(500);
        display.use_ram_content();
        sleep_ms(500);
    }
}

void render_raspberries(ssd1306::Ssd1306 &display) noexcept {
    ssd1306::RenderArea area{
        .start_col = 0,
        .end_col = 0,
        .start_page = 0,
        .end_page = static_cast<uint8_t>((assets::raspberry_height / ssd1306::page_height) - 1),
    };

    area.start_col = 0;
    area.end_col = assets::raspberry_width - 1;

    const uint8_t offset = 5 + assets::raspberry_width;

    for (int i = 0; i < 3; i++) {
        display.render(assets::raspberry26x32, area);
        area.start_col += offset;
        area.end_col += offset;
    }
}

void show_story_text(ssd1306::Ssd1306 &display) noexcept {
    int y = 0;
    for (const std::string_view line : story_text) {
        display.write_string(5, y, line);
        y += 8;
    }
    display.render_frame();
}

void show_inverted_pause(ssd1306::Ssd1306 &display) noexcept {
    sleep_ms(3000);
    display.invert();
    sleep_ms(3000);
    display.normal();
}

void run_line_animation(ssd1306::Ssd1306 &display) noexcept {
    bool pix = true;
    for (int i = 0; i < 2; i++) {
        for (int x = 0; x < ssd1306::width; x++) {
            display.draw_line(x, 0, ssd1306::width - 1 - x, ssd1306::height - 1, pix);
            display.render_frame();
        }

        for (int y = ssd1306::height - 1; y >= 0; y--) {
            display.draw_line(0, y, ssd1306::width - 1, ssd1306::height - 1 - y, pix);
            display.render_frame();
        }
        pix = false;
    }
}

void run_demo(ssd1306::Ssd1306 &display) noexcept {
    while (true) {
        render_raspberries(display);
        display.scroll(true);
        sleep_ms(5000);
        display.scroll(false);
        show_story_text(display);
        show_inverted_pause(display);
        run_line_animation(display);
    }
}

} // namespace

#endif

int main() {
    stdio_init_all();

#if !defined(i2c_default) || !defined(PICO_DEFAULT_I2C_SDA_PIN) || !defined(PICO_DEFAULT_I2C_SCL_PIN)
#warning i2c / SSD1306_i2d example requires a board with I2C pins
    puts("Default I2C pins were not defined");
#else
    bi_decl(bi_2pins_with_func(PICO_DEFAULT_I2C_SDA_PIN, PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C));
    bi_decl(bi_program_description("SSD1306 OLED driver I2C example for the Raspberry Pi Pico"));

    printf("Hello, SSD1306 OLED display! Look at my raspberries..\n");

    i2c_init(i2c_default, ssd1306::i2c_clock_khz * 1000);
    gpio_set_function(PICO_DEFAULT_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PICO_DEFAULT_I2C_SDA_PIN);
    gpio_pull_up(PICO_DEFAULT_I2C_SCL_PIN);

    ssd1306::Ssd1306 display{i2c_default};
    display.init();
    display.clear();

    flash_intro(display);
    run_demo(display);

#endif
    return 0;
}

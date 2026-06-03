#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "hardware/i2c.h"
#include "ssd1306_core.hpp"

namespace ssd1306 {

class Ssd1306 {
public:
    explicit constexpr Ssd1306(i2c_inst_t *i2c) noexcept : i2c_{i2c} {}

    void init() noexcept;
    void clear() noexcept;
    void render(std::span<const uint8_t> source, const RenderArea &area) noexcept;
    void scroll(bool on) noexcept;
    void all_pixels_on() noexcept;
    void use_ram_content() noexcept;
    void invert() noexcept;
    void normal() noexcept;
    void set_pixel(int x, int y, bool on) noexcept;
    void draw_line(int x0, int y0, int x1, int y1, bool on) noexcept;
    void write_string(int16_t x, int16_t y, std::string_view text) noexcept;
    void render_frame() noexcept;

private:
    void write_char(int16_t x, int16_t y, char ch) noexcept;
    void send_command(uint8_t command) noexcept;
    void send_commands(std::span<const uint8_t> commands) noexcept;
    void send_buffer(std::span<const uint8_t> source) noexcept;

    i2c_inst_t *i2c_;
    std::array<uint8_t, buffer_len> framebuffer_{};
    std::array<uint8_t, buffer_len + 1> tx_buffer_{};
};

} // namespace ssd1306

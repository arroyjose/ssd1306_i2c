#include "ssd1306.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cctype>
#include <cstdlib>

#include "ssd1306_font.h"

namespace ssd1306 {

void Ssd1306::init() noexcept {
    const std::array<uint8_t, 26> commands{
        value(Command::set_disp),
        value(Command::set_mem_mode),
        0x00,
        value(Command::set_disp_start_line),
        value(Command::set_seg_remap, 0x01),
        value(Command::set_mux_ratio),
        height - 1,
        value(Command::set_com_out_dir, 0x08),
        value(Command::set_disp_offset),
        0x00,
        value(Command::set_com_pin_cfg),
        com_pin_config(),
        value(Command::set_disp_clk_div),
        0x80,
        value(Command::set_precharge),
        0xf1,
        value(Command::set_vcom_desel),
        0x30,
        value(Command::set_contrast),
        0xff,
        value(Command::set_entire_on),
        value(Command::set_norm_disp),
        value(Command::set_charge_pump),
        0x14,
        value(Command::set_scroll, 0x00),
        value(Command::set_disp, 0x01),
    };

    send_commands(commands);
}

void Ssd1306::clear() noexcept {
    framebuffer_.fill(0);
    render(framebuffer_, full_area());
}

void Ssd1306::render(std::span<const uint8_t> source, const RenderArea &area) noexcept {
    assert(source.size() >= area.buffer_length());

    const std::array<uint8_t, 6> commands{
        value(Command::set_col_addr),
        area.start_col,
        area.end_col,
        value(Command::set_page_addr),
        area.start_page,
        area.end_page,
    };

    send_commands(commands);
    send_buffer(source.first(area.buffer_length()));
}

void Ssd1306::scroll(bool on) noexcept {
    const std::array<uint8_t, 8> commands{
        value(Command::set_horiz_scroll, 0x00),
        0x00,
        0x00,
        0x00,
        num_pages - 1,
        0x00,
        0xff,
        value(Command::set_scroll, on ? 0x01 : 0x00),
    };

    send_commands(commands);
}

void Ssd1306::all_pixels_on() noexcept {
    send_command(value(Command::set_all_on));
}

void Ssd1306::use_ram_content() noexcept {
    send_command(value(Command::set_entire_on));
}

void Ssd1306::invert() noexcept {
    send_command(value(Command::set_inv_disp));
}

void Ssd1306::normal() noexcept {
    send_command(value(Command::set_norm_disp));
}

void Ssd1306::set_pixel(int x, int y, bool on) noexcept {
    assert(x >= 0 && x < width && y >= 0 && y < height);

    constexpr int bytes_per_row = width;
    const int byte_idx = (y / 8) * bytes_per_row + x;
    uint8_t byte = framebuffer_[byte_idx];

    if (on) {
        byte |= static_cast<uint8_t>(1 << (y % 8));
    } else {
        byte &= static_cast<uint8_t>(~(1 << (y % 8)));
    }

    framebuffer_[byte_idx] = byte;
}

void Ssd1306::draw_line(int x0, int y0, int x1, int y1, bool on) noexcept {
    const int dx = std::abs(x1 - x0);
    const int sx = x0 < x1 ? 1 : -1;
    const int dy = -std::abs(y1 - y0);
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        set_pixel(x0, y0, on);
        if (x0 == x1 && y0 == y1) {
            break;
        }

        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void Ssd1306::write_string(int16_t x, int16_t y, std::string_view text) noexcept {
    if (x > width - 8 || y > height - 8) {
        return;
    }

    for (const char ch : text) {
        write_char(x, y, ch);
        x += 8;
    }
}

void Ssd1306::render_frame() noexcept {
    render(framebuffer_, full_area());
}

void Ssd1306::write_char(int16_t x, int16_t y, char ch) noexcept {
    if (x > width - 8 || y > height - 8) {
        return;
    }

    y = y / 8;

    const uint8_t upper = static_cast<uint8_t>(std::toupper(static_cast<unsigned char>(ch)));
    const int idx = font_index(upper);
    int fb_idx = y * width + x;

    for (int i = 0; i < 8; i++) {
        framebuffer_[fb_idx++] = assets::font[idx * 8 + i];
    }
}

void Ssd1306::send_command(uint8_t command) noexcept {
    const std::array<uint8_t, 2> bytes{0x80, command};
    i2c_write_blocking(i2c_, i2c_address, bytes.data(), bytes.size(), false);
}

void Ssd1306::send_commands(std::span<const uint8_t> commands) noexcept {
    for (const uint8_t command : commands) {
        send_command(command);
    }
}

void Ssd1306::send_buffer(std::span<const uint8_t> source) noexcept {
    assert(source.size() <= buffer_len);

    tx_buffer_[0] = 0x40;
    std::copy(source.begin(), source.end(), tx_buffer_.begin() + 1);

    i2c_write_blocking(i2c_, i2c_address, tx_buffer_.data(), source.size() + 1, false);
}

} // namespace ssd1306

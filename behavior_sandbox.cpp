#include <array>
#include <cstdint>
#include <string_view>

#include "raspberry26x32.h"
#include "ssd1306_core.hpp"
#include "ssd1306_font.h"

namespace {

using Framebuffer = std::array<uint8_t, ssd1306::buffer_len>;

namespace legacy {

struct RenderArea {
    uint8_t start_col;
    uint8_t end_col;
    uint8_t start_page;
    uint8_t end_page;
    int buflen;
};

constexpr void calc_render_area_buflen(RenderArea &area) {
    area.buflen = (area.end_col - area.start_col + 1) * (area.end_page - area.start_page + 1);
}

constexpr int abs_int(int value) {
    return value < 0 ? -value : value;
}

constexpr char upper_ascii(char ch) {
    return ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
}

constexpr int get_font_index(uint8_t ch) {
    if (ch >= 'A' && ch <= 'Z') {
        return ch - 'A' + 1;
    }
    if (ch >= '0' && ch <= '9') {
        return ch - '0' + 27;
    }
    return 0;
}

constexpr void set_pixel(Framebuffer &buf, int x, int y, bool on) {
    constexpr int bytes_per_row = ssd1306::width;
    const int byte_idx = (y / 8) * bytes_per_row + x;
    uint8_t byte = buf[byte_idx];

    if (on) {
        byte |= static_cast<uint8_t>(1 << (y % 8));
    } else {
        byte &= static_cast<uint8_t>(~(1 << (y % 8)));
    }

    buf[byte_idx] = byte;
}

constexpr void draw_line(Framebuffer &buf, int x0, int y0, int x1, int y1, bool on) {
    const int dx = abs_int(x1 - x0);
    const int sx = x0 < x1 ? 1 : -1;
    const int dy = -abs_int(y1 - y0);
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        set_pixel(buf, x0, y0, on);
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

constexpr void write_char(Framebuffer &buf, int16_t x, int16_t y, char ch) {
    if (x > ssd1306::width - 8 || y > ssd1306::height - 8) {
        return;
    }

    y = y / 8;
    const int idx = get_font_index(static_cast<uint8_t>(upper_ascii(ch)));
    int fb_idx = y * ssd1306::width + x;

    for (int i = 0; i < 8; i++) {
        buf[fb_idx++] = assets::font[idx * 8 + i];
    }
}

constexpr void write_string(Framebuffer &buf, int16_t x, int16_t y, std::string_view str) {
    if (x > ssd1306::width - 8 || y > ssd1306::height - 8) {
        return;
    }

    for (const char ch : str) {
        write_char(buf, x, y, ch);
        x += 8;
    }
}

constexpr std::array<uint8_t, 26> init_commands() {
    return {
        0xae, 0x20, 0x00, 0x40, 0xa1, 0xa8, 31, 0xc8, 0xd3, 0x00, 0xda, 0x02, 0xd5, 0x80, 0xd9,
        0xf1, 0xdb, 0x30, 0x81, 0xff, 0xa4, 0xa6, 0x8d, 0x14, 0x2e, 0xaf,
    };
}

constexpr std::array<uint8_t, 8> scroll_commands(bool on) {
    return {0x26, 0x00, 0x00, 0x00, 0x03, 0x00, 0xff, static_cast<uint8_t>(0x2e | (on ? 0x01 : 0x00))};
}

constexpr std::array<uint8_t, 6> render_commands(const RenderArea &area) {
    return {0x21, area.start_col, area.end_col, 0x22, area.start_page, area.end_page};
}

} // namespace legacy

namespace modern {

constexpr int abs_int(int value) {
    return value < 0 ? -value : value;
}

constexpr char upper_ascii(char ch) {
    return ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch;
}

constexpr void set_pixel(Framebuffer &buf, int x, int y, bool on) {
    constexpr int bytes_per_row = ssd1306::width;
    const int byte_idx = (y / 8) * bytes_per_row + x;
    uint8_t byte = buf[byte_idx];

    if (on) {
        byte |= static_cast<uint8_t>(1 << (y % 8));
    } else {
        byte &= static_cast<uint8_t>(~(1 << (y % 8)));
    }

    buf[byte_idx] = byte;
}

constexpr void draw_line(Framebuffer &buf, int x0, int y0, int x1, int y1, bool on) {
    const int dx = abs_int(x1 - x0);
    const int sx = x0 < x1 ? 1 : -1;
    const int dy = -abs_int(y1 - y0);
    const int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        set_pixel(buf, x0, y0, on);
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

constexpr void write_char(Framebuffer &buf, int16_t x, int16_t y, char ch) {
    if (x > ssd1306::width - 8 || y > ssd1306::height - 8) {
        return;
    }

    y = y / 8;
    const int idx = ssd1306::font_index(static_cast<uint8_t>(upper_ascii(ch)));
    int fb_idx = y * ssd1306::width + x;

    for (int i = 0; i < 8; i++) {
        buf[fb_idx++] = assets::font[idx * 8 + i];
    }
}

constexpr void write_string(Framebuffer &buf, int16_t x, int16_t y, std::string_view str) {
    if (x > ssd1306::width - 8 || y > ssd1306::height - 8) {
        return;
    }

    for (const char ch : str) {
        write_char(buf, x, y, ch);
        x += 8;
    }
}

constexpr std::array<uint8_t, 26> init_commands() {
    return {
        ssd1306::value(ssd1306::Command::set_disp),
        ssd1306::value(ssd1306::Command::set_mem_mode),
        0x00,
        ssd1306::value(ssd1306::Command::set_disp_start_line),
        ssd1306::value(ssd1306::Command::set_seg_remap, 0x01),
        ssd1306::value(ssd1306::Command::set_mux_ratio),
        ssd1306::height - 1,
        ssd1306::value(ssd1306::Command::set_com_out_dir, 0x08),
        ssd1306::value(ssd1306::Command::set_disp_offset),
        0x00,
        ssd1306::value(ssd1306::Command::set_com_pin_cfg),
        ssd1306::com_pin_config(),
        ssd1306::value(ssd1306::Command::set_disp_clk_div),
        0x80,
        ssd1306::value(ssd1306::Command::set_precharge),
        0xf1,
        ssd1306::value(ssd1306::Command::set_vcom_desel),
        0x30,
        ssd1306::value(ssd1306::Command::set_contrast),
        0xff,
        ssd1306::value(ssd1306::Command::set_entire_on),
        ssd1306::value(ssd1306::Command::set_norm_disp),
        ssd1306::value(ssd1306::Command::set_charge_pump),
        0x14,
        ssd1306::value(ssd1306::Command::set_scroll, 0x00),
        ssd1306::value(ssd1306::Command::set_disp, 0x01),
    };
}

constexpr std::array<uint8_t, 8> scroll_commands(bool on) {
    return {
        ssd1306::value(ssd1306::Command::set_horiz_scroll, 0x00),
        0x00,
        0x00,
        0x00,
        ssd1306::num_pages - 1,
        0x00,
        0xff,
        ssd1306::value(ssd1306::Command::set_scroll, on ? 0x01 : 0x00),
    };
}

constexpr std::array<uint8_t, 6> render_commands(const ssd1306::RenderArea &area) {
    return {
        ssd1306::value(ssd1306::Command::set_col_addr),
        area.start_col,
        area.end_col,
        ssd1306::value(ssd1306::Command::set_page_addr),
        area.start_page,
        area.end_page,
    };
}

} // namespace modern

constexpr bool command_sequences_match() {
    constexpr legacy::RenderArea legacy_frame{0, ssd1306::width - 1, 0, ssd1306::num_pages - 1, 0};
    constexpr ssd1306::RenderArea modern_frame{
        .start_col = 0,
        .end_col = ssd1306::width - 1,
        .start_page = 0,
        .end_page = ssd1306::num_pages - 1,
    };

    return legacy::init_commands() == modern::init_commands()
        && legacy::scroll_commands(true) == modern::scroll_commands(true)
        && legacy::scroll_commands(false) == modern::scroll_commands(false)
        && legacy::render_commands(legacy_frame) == modern::render_commands(modern_frame);
}

constexpr bool render_area_lengths_match() {
    legacy::RenderArea legacy_frame{0, ssd1306::width - 1, 0, ssd1306::num_pages - 1, 0};
    legacy::calc_render_area_buflen(legacy_frame);

    legacy::RenderArea legacy_raspberry{
        0,
        assets::raspberry_width - 1,
        0,
        static_cast<uint8_t>((assets::raspberry_height / ssd1306::page_height) - 1),
        0,
    };
    legacy::calc_render_area_buflen(legacy_raspberry);

    constexpr ssd1306::RenderArea modern_frame{
        .start_col = 0,
        .end_col = ssd1306::width - 1,
        .start_page = 0,
        .end_page = ssd1306::num_pages - 1,
    };
    constexpr ssd1306::RenderArea modern_raspberry{
        .start_col = 0,
        .end_col = assets::raspberry_width - 1,
        .start_page = 0,
        .end_page = static_cast<uint8_t>((assets::raspberry_height / ssd1306::page_height) - 1),
    };

    return legacy_frame.buflen == modern_frame.buffer_length()
        && legacy_raspberry.buflen == modern_raspberry.buffer_length()
        && assets::raspberry26x32.size() == modern_raspberry.buffer_length();
}

constexpr bool framebuffer_mutations_match() {
    constexpr std::array<std::string_view, 8> text{
        "A long time ago",
        "  on an OLED ",
        "   display",
        " far far away",
        "Lived a small",
        "red raspberry",
        "by the name of",
        "    PICO",
    };

    Framebuffer legacy_buffer{};
    Framebuffer modern_buffer{};

    int y = 0;
    for (const std::string_view line : text) {
        legacy::write_string(legacy_buffer, 5, y, line);
        modern::write_string(modern_buffer, 5, y, line);
        y += 8;
    }

    bool pix = true;
    for (int i = 0; i < 2; i++) {
        for (int x = 0; x < ssd1306::width; x++) {
            legacy::draw_line(legacy_buffer, x, 0, ssd1306::width - 1 - x, ssd1306::height - 1, pix);
            modern::draw_line(modern_buffer, x, 0, ssd1306::width - 1 - x, ssd1306::height - 1, pix);
        }

        for (int line_y = ssd1306::height - 1; line_y >= 0; line_y--) {
            legacy::draw_line(legacy_buffer, 0, line_y, ssd1306::width - 1, ssd1306::height - 1 - line_y, pix);
            modern::draw_line(modern_buffer, 0, line_y, ssd1306::width - 1, ssd1306::height - 1 - line_y, pix);
        }
        pix = false;
    }

    return legacy_buffer == modern_buffer;
}

static_assert(command_sequences_match());
static_assert(render_area_lengths_match());
static_assert(framebuffer_mutations_match());

} // namespace

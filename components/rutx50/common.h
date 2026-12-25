#pragma once
// What the tiles, the popups and the keyboard share: copying texts, a key and where a finger hits it.
#include <algorithm>
#include <cstring>
#include <string>
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::rutx50 {

using tessera::Font;
using tessera::Tone;
namespace ui = tessera::ui;

// Icons of Tessera's fixed set (screen_manager/app/tile_icons.py).
static constexpr uint32_t ICON_ROUTER = 0xF0469, ICON_WIFI = 0xF05A9, ICON_PHONE = 0xF03F2, ICON_SHIELD = 0xF099D,
                          ICON_PLUS = 0xF0415, ICON_CONNECT = 0xF0C54, ICON_TRASH = 0xF0A79, ICON_RESTART = 0xF0709,
                          ICON_LOGIN = 0xF0054, ICON_CHECK = 0xF012C, ICON_DOWN = 0xF0140, ICON_LEFT = 0xF0141,
                          ICON_RIGHT = 0xF0142, ICON_EYE = 0xF0208, ICON_SHIFT = 0xF005D, ICON_ERASE = 0xF004D,
                          ICON_LOCK = 0xF033E;

inline void copy(char *to, size_t room, const char *from) {
  strncpy(to, from ? from : "", room - 1);
  to[room - 1] = '\0';
}

// A state Home Assistant has no value for.
inline bool no_value(const char *state) {
  return !state[0] || strcmp(state, "unavailable") == 0 || strcmp(state, "unknown") == 0;
}

inline void shown(lv_obj_t *o, bool on) {
  if (!o) return;
  if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

inline void place(lv_obj_t *o, int x, int y, int w, int h) {
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, std::max(1, w), std::max(1, h));
}

// A label of one line, in the middle of the height of a row.
inline lv_obj_t *line(lv_obj_t *parent, Font font, theme::Role role, int x, int y, int w, int h,
                      lv_text_align_t align = LV_TEXT_ALIGN_LEFT) {
  lv_obj_t *l = ui::label(parent, font, role);
  const int text_h = ui::line_height(font);
  place(l, x, y + (h - text_h) / 2, w, text_h);
  lv_obj_set_style_text_align(l, align, 0);
  return l;
}

struct Box {
  int x = 0, y = 0, w = 0, h = 0;
  bool hit(const tessera::Point &p) const { return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h; }
};

// A key: a block that lights under a finger, with a text in its middle and, when it has one, an icon before it.
struct Key {
  Box box;
  lv_obj_t *back{}, *icon{}, *text{};

  void make(lv_obj_t *parent, const Box &b, Font font, uint32_t glyph = 0) {
    box = b;
    back = ui::block(parent, theme::BUTTON);
    place(back, b.x, b.y, b.w, b.h);
    ui::takes_taps(back);
    if (glyph) {
      icon = ui::label(back, Font::ICON_SMALL, theme::INK);
      ui::set_text(icon, ui::icon(glyph));
    }
    text = ui::label(back, font, theme::INK);
    font_ = font;
  }

  // The words, centred with the icon as one group.
  void say(const std::string &words) {
    const int text_h = ui::line_height(font_), gap = icon ? ui::px(10) : 0;
    const int icon_w = icon ? ui::line_height(Font::ICON_SMALL) : 0;
    const int most = std::max(1, box.w - 2 * ui::px(8) - icon_w - gap);
    const int text_w = std::min(most, ui::text_width(words, font_) + 2);
    const int x = (box.w - icon_w - gap - text_w) / 2;
    if (icon) place(icon, x, (box.h - icon_w) / 2, icon_w, icon_w);
    place(text, x + icon_w + gap, (box.h - text_h) / 2, text_w, text_h);
    ui::set_text(text, words);
  }

  void paint(theme::Role ground, theme::Role ink, Tone ink_tone = Tone::NORMAL, Tone ground_tone = Tone::NORMAL) {
    ui::set_fill(back, ground_tone, ground);
    ui::set_tone(text, ink_tone, ink);
    if (icon) ui::set_tone(icon, ink_tone, ink);
  }

 private:
  Font font_ = Font::BODY_LARGE;
};

}  // namespace esphome::rutx50

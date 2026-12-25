#include "password_card.h"

namespace esphome::rutx50 {

// The page of signs, row by row; `.`, `-` and `_` stand beside the space bar on both pages.
static const char *const SIGN_ROWS[4] = {"!\"#$%&'()*", "+,/:;<=>?@", "[\\]^`{|}~", ""};
static const char *const DIGITS = "1234567890";

PasswordCard::~PasswordCard() {
  volatile char *at = typed_;
  for (size_t i = 0; i < sizeof(typed_); ++i) at[i] = '\0';
}

PasswordCard::Cap &PasswordCard::add(lv_obj_t *parent, const Box &box, uint8_t code, bool fixed, bool icon) {
  Cap &cap = caps_[std::min(count_, MOST_KEYS - 1)];
  if (count_ < MOST_KEYS) ++count_;
  cap.key.make(parent, box, icon ? Font::ICON_SMALL : Font::BODY_LARGE);
  cap.code = code;
  cap.fixed = fixed;
  return cap;
}

void PasswordCard::open(const tessera::CardContext &c) {
  copy(entity_, sizeof(entity_), c.entity);
  // The letters in the order of the language's own keyboard: "qwertzuiop asdfghjkl yxcvbnm".
  const char *at = plugin_->text("keyboard");
  for (int r = 0; r < 3 && *at; ++r) {
    const size_t n = strcspn(at, " ");
    if (n && n < sizeof(rows_[r])) {
      memcpy(rows_[r], at, n);
      rows_[r][n] = '\0';
    }
    at += n;
    while (*at == ' ') ++at;
  }

  const int width = std::min<int>(c.width, ui::mm(190)), left = (c.width - width) / 2;
  const int gap = ui::px(8), note_h = ui::line_height(Font::BODY);
  // Five rows of keys and the field above them, as high as there is room for, at most a thumb's width.
  const int key_h = std::min((c.height - note_h - 7 * gap) / 6, ui::mm(13));
  const int key_w = (width - 9 * gap) / 10;

  // The field: what was typed, a key that shows it, and the key that takes it over.
  const int done_w = 2 * key_w + gap, field_w = width - done_w - key_w - 2 * gap, pad = ui::px(14);
  field_ = ui::block(c.parent, theme::CARD);
  place(field_, left, 0, field_w, key_h);
  text_w_ = field_w - 2 * pad;
  text_ = line(field_, Font::BODY_LARGE, theme::INK, pad, 0, text_w_, key_h);
  add(c.parent, {left + field_w + gap, 0, key_w, key_h}, EYE, true, true).key.say(ui::icon(ICON_EYE));
  add(c.parent, {left + width - done_w, 0, done_w, key_h}, DONE, true, false).key.say(plugin_->text("take_over"));
  note_ = line(c.parent, Font::BODY, theme::MUTED, left + pad, key_h + gap / 2, width - 2 * pad, note_h);

  int y = key_h + note_h + 2 * gap;
  for (int r = 0; r < 4; ++r, y += key_h + gap) {
    const int n = r == 0 ? 10 : static_cast<int>(strlen(rows_[r - 1]));
    int x = left + (width - n * key_w - (n - 1) * gap) / 2;
    for (int i = 0; i < n; ++i, x += key_w + gap) {
      Cap &cap = add(c.parent, {x, y, key_w, key_h}, NONE, false, false);
      cap.row = static_cast<uint8_t>(r);
      cap.column = static_cast<uint8_t>(i);
    }
    if (r == 3) {
      const int side = (width - n * key_w - (n - 1) * gap) / 2 - gap;
      add(c.parent, {left, y, side, key_h}, SHIFT, true, true).key.say(ui::icon(ICON_SHIFT));
      add(c.parent, {left + width - side, y, side, key_h}, ERASE, true, true).key.say(ui::icon(ICON_ERASE));
    }
  }
  const int signs_w = 2 * key_w + gap;
  add(c.parent, {left, y, signs_w, key_h}, SIGNS, true, false);
  const int space_w = width - signs_w - 3 * key_w - 4 * gap;
  add(c.parent, {left + signs_w + gap, y, space_w, key_h}, ' ', true, false).key.say(plugin_->text("space"));
  int x = left + signs_w + space_w + 2 * gap;
  for (const char *s = ".-_"; *s; ++s, x += key_w + gap)
    add(c.parent, {x, y, key_w, key_h}, static_cast<uint8_t>(*s), true, false).key.say(std::string(1, *s));
  label_keys();
  paint();
}

void PasswordCard::label_keys() {
  for (int i = 0; i < count_; ++i) {
    Cap &cap = caps_[i];
    if (cap.code == SIGNS) cap.key.say(signs_ ? "abc" : "#+=");
    if (cap.fixed) continue;
    const char *row = signs_ ? SIGN_ROWS[cap.row] : cap.row == 0 ? DIGITS : rows_[cap.row - 1];
    char c = cap.column < strlen(row) ? row[cap.column] : '\0';
    if (!signs_ && shift_ && c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    cap.code = static_cast<uint8_t>(c);
    shown(cap.key.back, c != '\0');
    if (c) cap.key.say(std::string(1, c));
  }
}

void PasswordCard::paint() {
  const bool ready = may_send();
  ui::set_fill(field_, Tone::NORMAL, theme::CARD);
  // The end of what was typed stays in sight: a long one loses its first characters.
  const int room = text_w_ - ui::px(4);
  std::string words;
  if (!length_) {
    words = plugin_->text("type_password");
  } else {
    if (seen_) words = typed_;
    else for (int i = 0; i < length_; ++i) words += "•";
    const size_t step = seen_ ? 1 : strlen("•");
    while (words.size() > step && ui::text_width(words, Font::BODY_LARGE) > room) words.erase(0, step);
  }
  ui::set_text(text_, words);
  ui::set_color(text_, length_ ? theme::INK : theme::MUTED);
  ui::set_color(note_, theme::MUTED);
  ui::set_text(note_, length_ ? tessera::format(plugin_->text(ready ? "password_length" : "password_short"), length_)
                              : std::string(plugin_->text("password_none")));
  for (int i = 0; i < count_; ++i) {
    const Cap &cap = caps_[i];
    Key key = cap.key;
    const bool lit = (cap.code == DONE && ready) || (cap.code == SHIFT && shift_ && !signs_) ||
                     (cap.code == EYE && seen_);
    if (lit) key.paint(theme::ACCENT, theme::ON_ACCENT);
    else if (cap.code == DONE || (cap.code == SHIFT && signs_)) key.paint(theme::KEY, theme::OFF);
    else key.paint(cap.fixed && cap.code < ' ' ? theme::KEY : theme::CARD, theme::INK);
  }
}

// Typing goes as fast as the fingers; the key that sends counts once.
bool PasswordCard::tap_repeats() {
  const tessera::Point p = tessera::tap_point();
  for (int i = 0; i < count_; ++i)
    if (caps_[i].key.box.hit(p)) return caps_[i].code != DONE;
  return false;
}

void PasswordCard::on_tap() {
  const tessera::Point p = tessera::tap_point();
  const Cap *cap = nullptr;
  for (int i = 0; i < count_ && !cap; ++i)
    if (caps_[i].code != NONE && caps_[i].key.box.hit(p)) cap = &caps_[i];
  if (!cap) return;
  switch (cap->code) {
    case SHIFT:
      if (!signs_) shift_ = (shift_ + 1) % 3;
      label_keys();
      break;
    case ERASE:
      if (length_) typed_[--length_] = '\0';
      break;
    case SIGNS:
      signs_ = !signs_;
      label_keys();
      break;
    case EYE:
      seen_ = !seen_;
      break;
    case DONE: {
      if (!may_send()) return;
      JsonDocument fields;
      fields["value"] = typed_;
      const bool ok = tessera::action("text.set_value", entity_, fields.as<JsonVariantConst>());
      plugin_->sent(entity_, ok);
      if (!ok) {
        ui::set_text(note_, plugin_->text("not_sent"));
        ui::set_tone(note_, Tone::ALERT, theme::MUTED);
        return;
      }
      tessera::close_card();
      return;
    }
    default:
      if (length_ >= LONGEST) return;
      typed_[length_++] = static_cast<char>(cap->code);
      typed_[length_] = '\0';
      if (shift_ == 1 && !signs_) {
        shift_ = 0;
        label_keys();
      }
  }
  paint();
}

}  // namespace esphome::rutx50

#pragma once
// The card for the Wi-Fi password: a field, and a keyboard with the characters a WPA password can hold (the printable
// ones of ASCII). It never shows the password Home Assistant holds, and forgets what was typed when it closes.
#include "common.h"
#include "rutx50.h"

namespace esphome::rutx50 {

class PasswordCard : public tessera::Card {
 public:
  explicit PasswordCard(Rutx50 *plugin) : plugin_(plugin) {}
  ~PasswordCard() override;
  void open(const tessera::CardContext &c) override;
  void on_theme() override { paint(); }
  bool tap_repeats() override;
  void on_tap() override;

 private:
  static constexpr int SHORTEST = 8, LONGEST = 63;  // of a WPA password
  static constexpr int MOST_KEYS = 48;
  enum Code : uint8_t { NONE = 0, SHIFT = 1, ERASE = 2, SIGNS = 3, DONE = 4, EYE = 5 };  // else the character itself
  struct Cap {
    Key key;
    uint8_t row = 0, column = 0;
    uint8_t code = NONE;  // what it types or does now
    bool fixed = false;   // the same on both pages
  };
  Cap &add(lv_obj_t *parent, const Box &box, uint8_t code, bool fixed, bool icon);
  // A whole password, or none: an open network needs none, and nothing typed takes back the one that is set.
  bool may_send() const { return !length_ || length_ >= SHORTEST; }
  void label_keys();
  void paint();
  Rutx50 *plugin_;
  char entity_[96] = "";
  char typed_[LONGEST + 1] = "";
  int length_ = 0;
  char rows_[3][12] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
  bool signs_ = false, seen_ = false;
  uint8_t shift_ = 0;  // 0 small, 1 the next letter is a capital, 2 all are
  Cap caps_[MOST_KEYS];
  int count_ = 0, text_w_ = 0;
  lv_obj_t *field_{}, *text_{}, *note_{};
};

}  // namespace esphome::rutx50

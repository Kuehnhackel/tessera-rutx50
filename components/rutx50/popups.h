#pragma once
// The two popups: Ask, a question before something that costs money or cuts the connection, and Picker, one of the
// options of a select.
#include "common.h"
#include "rutx50.h"

namespace esphome::rutx50 {

// What a yes sends. `service` is a literal of the code; a switch goes as a wish, so it shows at once.
struct Order {
  enum class How : uint8_t { PRESS, SWITCH, PORTAL } how = How::PRESS;
  char entity[96] = "";
  bool on = false;     // SWITCH: what it becomes
  int minutes = 10;    // PORTAL: how long
};
bool carry_out(Rutx50 *plugin, const Order &order);

struct Question {
  char title[96] = "";
  const char *text = "";  // of the plugin's texts, which stay
  const char *yes = "";
  bool danger = false;    // the yes key in red
  Order order;
};

class Ask : public tessera::Popup {
 public:
  Ask(Rutx50 *plugin, const Question &question) : plugin_(plugin), q_(question) {}
  void open(const tessera::PopupContext &c) override;
  void on_theme() override { paint(); }
  void on_tap() override;

 private:
  void paint();
  Rutx50 *plugin_;
  Question q_;
  lv_obj_t *title_{}, *text_{};
  Key no_, yes_;
};

class Picker : public tessera::Popup {
 public:
  // `option` is the tile's entity option it chooses for, whose options come in on_state.
  Picker(Rutx50 *plugin, const char *option, const char *entity, const char *title) : plugin_(plugin) {
    copy(option_, sizeof(option_), option);
    copy(entity_, sizeof(entity_), entity);
    copy(name_, sizeof(name_), title);
  }
  void open(const tessera::PopupContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override { paint(); }
  bool tap_repeats() override;
  void on_tap() override;

 private:
  static constexpr int MOST_ROWS = 7;
  int pages() const { return rows_ ? std::max(1, (static_cast<int>(options_.size()) + rows_ - 1) / rows_) : 1; }
  void paint();
  bool networks() const { return strcmp(option_, "found") == 0; }
  // An option the app cut, which Home Assistant would not know: it is chosen by its place in the list.
  bool cut(size_t at) const;
  bool is_chosen(size_t at) const;
  int bars(size_t at) const;
  void choose(size_t at);
  Rutx50 *plugin_;
  char option_[24], entity_[96], name_[64];
  tessera::Text chosen_;
  tessera::List<tessera::Text> options_;
  int rows_ = 0, page_ = 0;
  bool placed_ = false;  // the page of the chosen one was opened
  lv_obj_t *title_{}, *empty_{}, *count_{};
  struct Row {
    Box box;
    lv_obj_t *back{}, *text{}, *check{};
    lv_obj_t *band{}, *lock{}, *bar[4]{};  // of a found network, in place of the check
  } row_[MOST_ROWS];
  Key before_, after_;
};

}  // namespace esphome::rutx50

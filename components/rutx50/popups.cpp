#include "popups.h"

namespace esphome::rutx50 {

bool carry_out(Rutx50 *plugin, const Order &order) {
  bool ok = false;
  switch (order.how) {
    case Order::How::PRESS:
      ok = tessera::action("button.press", order.entity);
      break;
    case Order::How::SWITCH:
      return tessera::wish(order.entity, tessera::Wish::ON_OFF, order.on ? "on" : "off");
    case Order::How::PORTAL: {
      JsonDocument fields;
      fields["minutes"] = order.minutes;
      ok = tessera::action("teltonika_control.portal_mode", order.entity, fields.as<JsonVariantConst>());
      break;
    }
  }
  plugin->sent(order.entity, ok);
  tessera::refresh();
  return ok;
}

// How many lines a text takes at a width, broken between words as a label breaks them.
static int lines_of(const char *text, Font font, int width) {
  int lines = 1;
  std::string so_far;
  for (const char *at = text; *at;) {
    const size_t length = strcspn(at, " ");
    const std::string word(at, length), longer = so_far.empty() ? word : so_far + " " + word;
    if (!so_far.empty() && ui::text_width(longer, font) > width) {
      ++lines;
      so_far = word;
    } else {
      so_far = longer;
    }
    at += length;
    while (*at == ' ') ++at;
  }
  return lines;
}

void Ask::open(const tessera::PopupContext &c) {
  title_ = line(c.parent, Font::HEADLINE, theme::INK, 0, 0, c.width - c.corner, c.key);
  ui::set_text(title_, q_.title);

  const int gap = ui::px(16), key_h = ui::mm(10);
  const int text_y = c.key + gap;
  // A line of a label is its font's height and LVGL's space between lines; a sixth more covers both.
  const int wanted = lines_of(q_.text, Font::BODY_LARGE, c.width - ui::px(8)) * ui::line_height(Font::BODY_LARGE) * 7 / 6;
  const int text_h = std::min(wanted, c.height - text_y - 2 * gap - key_h);
  text_ = ui::text(c.parent, Font::BODY_LARGE, theme::INK_SOFT);
  place(text_, 0, text_y, c.width, text_h);
  ui::set_text(text_, q_.text);

  const int keys_y = text_y + text_h + gap + gap / 2, key_w = (c.width - gap) / 2;
  no_.make(c.parent, {0, keys_y, key_w, key_h}, Font::BODY_LARGE);
  no_.say(plugin_->text("cancel"));
  yes_.make(c.parent, {key_w + gap, keys_y, key_w, key_h}, Font::BODY_LARGE);
  yes_.say(q_.yes);
  paint();
}

void Ask::paint() {
  ui::set_color(title_, theme::INK);
  ui::set_color(text_, theme::INK_SOFT);
  no_.paint(theme::BUTTON, theme::INK);
  yes_.paint(theme::ACCENT, theme::ON_ACCENT, Tone::NORMAL, q_.danger ? Tone::ALERT : Tone::NORMAL);
}

void Ask::on_tap() {
  const tessera::Point p = tessera::tap_point();
  if (yes_.box.hit(p)) carry_out(plugin_, q_.order);
  else if (!no_.box.hit(p)) return;
  tessera::close_popup(plugin_);
}

void Picker::open(const tessera::PopupContext &c) {
  title_ = line(c.parent, Font::HEADLINE, theme::INK, 0, 0, c.width - c.corner, c.key);
  ui::set_text(title_, name_);
  const int gap = ui::px(8), row_h = ui::mm(8), pad = ui::px(14), icon = ui::line_height(Font::ICON_SMALL);
  const int top = c.key + 2 * gap;
  rows_ = std::clamp((c.height - top - row_h) / (row_h + gap), 1, MOST_ROWS);
  // The keys to turn the page stand under a full page, so they never move; with one page they are not there.
  const int pager_y = top + rows_ * (row_h + gap);
  empty_ = ui::text(c.parent, Font::BODY_LARGE, theme::MUTED);
  place(empty_, 0, top, c.width, 2 * ui::line_height(Font::BODY_LARGE) * 7 / 6);
  for (int i = 0; i < rows_; ++i) {
    Row &r = row_[i];
    r.box = {0, top + i * (row_h + gap), c.width, row_h};
    r.back = ui::block(c.parent, theme::BUTTON);
    place(r.back, r.box.x, r.box.y, r.box.w, r.box.h);
    ui::takes_taps(r.back);
    if (networks()) {
      // The name, then the band, a lock and how strong it is, each in a column of its own.
      const int bar_w = ui::px(6), bar_gap = ui::px(3), bars = 4 * bar_w + 3 * bar_gap, tallest = ui::px(24);
      int x = c.width - pad - bars;
      for (int k = 0; k < 4; ++k) {
        const int h = tallest * (k + 1) / 4;
        r.bar[k] = ui::block(r.back, theme::INK);
        lv_obj_set_style_radius(r.bar[k], ui::px(2), 0);
        place(r.bar[k], x + k * (bar_w + bar_gap), (row_h + tallest) / 2 - h, bar_w, h);
      }
      x -= gap + icon;
      r.lock = line(r.back, Font::ICON_SMALL, theme::MUTED, x, 0, icon, row_h);
      ui::set_text(r.lock, ui::icon(ICON_LOCK));
      const int band_w = ui::text_width(plugin_->band("2.4 GHz"), Font::BODY) + 2;
      x -= gap + band_w;
      r.band = line(r.back, Font::BODY, theme::MUTED, x, 0, band_w, row_h, LV_TEXT_ALIGN_RIGHT);
      r.text = line(r.back, Font::BODY_LARGE, theme::INK, pad, 0, x - gap - pad, row_h);
      continue;
    }
    r.text = line(r.back, Font::BODY_LARGE, theme::INK, pad, 0, c.width - 3 * pad - icon, row_h);
    r.check = line(r.back, Font::ICON_SMALL, theme::ON_ACCENT, c.width - pad - icon, 0, icon, row_h);
    ui::set_text(r.check, ui::icon(ICON_CHECK));
  }
  const int side = ui::mm(16);
  before_.make(c.parent, {0, pager_y, side, row_h}, Font::ICON_SMALL);
  before_.say(ui::icon(ICON_LEFT));
  after_.make(c.parent, {c.width - side, pager_y, side, row_h}, Font::ICON_SMALL);
  after_.say(ui::icon(ICON_RIGHT));
  count_ = line(c.parent, Font::BODY_LARGE, theme::MUTED, side, pager_y, c.width - 2 * side, row_h,
                LV_TEXT_ALIGN_CENTER);
  paint();
}

void Picker::on_state(JsonObjectConst data) {
  JsonObjectConst entity = data["entities"][option_];
  if (entity.isNull()) return;
  const char *state = entity["state"] | "";
  chosen_ = no_value(state) ? "" : state;
  options_.clear();
  for (JsonVariantConst o : entity["attributes"]["options"].as<JsonArrayConst>())
    if (const char *text = o | (const char *) nullptr) options_.push_back(tessera::Text(text));
  if (!placed_ && !options_.empty()) {
    placed_ = true;
    for (size_t i = 0; i < options_.size(); ++i)
      if (is_chosen(i)) page_ = static_cast<int>(i) / rows_;
  }
  page_ = std::min(page_, pages() - 1);
  paint();
}

bool Picker::cut(size_t at) const {
  const std::string text = options_[at].c_str();
  return networks() && text.size() >= CUT_FROM && text.back() != ']';
}

// The chosen one comes whole.
bool Picker::is_chosen(size_t at) const {
  if (options_[at] == chosen_) return true;
  return cut(at) && strncmp(options_[at].c_str(), chosen_.c_str(), strlen(options_[at].c_str())) == 0;
}

// How strong a network is. A cut one does not say it; the list runs from the strongest to the weakest, so it has what the
// next one has that says it, or else the one before.
int Picker::bars(size_t at) const {
  Network n;
  if (cut(at) && is_chosen(at) && read_network(chosen_.c_str(), n)) return n.bars;
  for (size_t i = at; i < options_.size(); ++i)
    if (read_network(options_[i].c_str(), n) && n.bars) return n.bars;
  for (size_t i = at; i-- > 0;)
    if (read_network(options_[i].c_str(), n) && n.bars) return n.bars;
  return 0;
}

void Picker::choose(size_t at) {
  if (!cut(at)) {
    tessera::wish(entity_, tessera::Wish::OPTION, roomy::plain(options_[at]));
    return;
  }
  // From the chosen one to this one, a step at a time. With none chosen the first step goes to the first of the list.
  int from = -1;
  for (size_t i = 0; i < options_.size(); ++i)
    if (is_chosen(i)) from = static_cast<int>(i);
  bool ok = from >= 0 || !chosen_.c_str()[0];
  const int steps = static_cast<int>(at) - from;
  JsonDocument fields;
  fields["entity_id"] = entity_;
  for (int i = 0; ok && i < std::abs(steps); ++i)
    ok = steps > 0 ? tessera::action("select.select_next", "", fields.as<JsonVariantConst>())
                   : tessera::action("select.select_previous", "", fields.as<JsonVariantConst>());
  if (!ok) plugin_->sent(entity_, false);
  tessera::refresh();
}

void Picker::paint() {
  ui::set_color(title_, theme::INK);
  ui::set_color(empty_, theme::MUTED);
  ui::set_text(empty_, plugin_->text("nothing_to_choose"));
  shown(empty_, options_.empty());
  for (int i = 0; i < rows_; ++i) {
    const size_t at = static_cast<size_t>(page_ * rows_ + i);
    Row &r = row_[i];
    const bool there = at < options_.size(), chosen = there && is_chosen(at);
    shown(r.back, there);
    if (!there) continue;
    ui::set_fill(r.back, Tone::NORMAL, chosen ? theme::ACCENT : theme::BUTTON);
    ui::set_color(r.text, chosen ? theme::ON_ACCENT : theme::INK);
    if (networks()) {
      Network n;
      const bool read = read_network(options_[at].c_str(), n);
      if (read) n.bars = bars(at);
      ui::set_text(r.text, read ? n.name : std::string(options_[at].c_str()));
      ui::set_text(r.band, read ? plugin_->band(n.band) : std::string());
      ui::set_color(r.band, chosen ? theme::ON_ACCENT : theme::MUTED);
      ui::set_color(r.lock, chosen ? theme::ON_ACCENT : theme::MUTED);
      shown(r.lock, read && n.secured);
      for (int k = 0; k < 4; ++k) {
        shown(r.bar[k], read && n.bars > 0);
        ui::set_fill(r.bar[k], Tone::NORMAL, chosen ? theme::ON_ACCENT : theme::INK);
        lv_obj_set_style_bg_opa(r.bar[k], k < n.bars ? LV_OPA_COVER : LV_OPA_20, 0);
      }
      continue;
    }
    ui::set_text(r.text, plugin_->word(option_, options_[at].c_str()));
    ui::set_color(r.check, theme::ON_ACCENT);
    shown(r.check, chosen);
  }
  const bool several = pages() > 1;
  shown(before_.back, several);
  shown(after_.back, several);
  shown(count_, several);
  before_.paint(theme::BUTTON, page_ > 0 ? theme::INK : theme::OFF);
  after_.paint(theme::BUTTON, page_ + 1 < pages() ? theme::INK : theme::OFF);
  ui::set_color(count_, theme::MUTED);
  ui::set_text(count_, std::to_string(page_ + 1) + " / " + std::to_string(pages()));
}

// Turning pages may go fast; choosing is one tap.
bool Picker::tap_repeats() {
  const tessera::Point p = tessera::tap_point();
  return pages() > 1 && (before_.box.hit(p) || after_.box.hit(p));
}

void Picker::on_tap() {
  const tessera::Point p = tessera::tap_point();
  if (pages() > 1 && (before_.box.hit(p) || after_.box.hit(p))) {
    page_ = std::clamp(page_ + (after_.box.hit(p) ? 1 : -1), 0, pages() - 1);
    paint();
    return;
  }
  for (int i = 0; i < rows_; ++i) {
    const size_t at = static_cast<size_t>(page_ * rows_ + i);
    if (at >= options_.size() || !row_[i].box.hit(p)) continue;
    if (!is_chosen(at)) choose(at);
    tessera::close_popup(plugin_);
    return;
  }
}

}  // namespace esphome::rutx50

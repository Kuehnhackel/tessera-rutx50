#include "rutx50.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "esphome/core/hal.h"
#include "common.h"
#include "password_card.h"
#include "popups.h"

namespace esphome::rutx50 {

// ---- What each tile shows: a table of rows, drawn by one class. A row is there when its entity is chosen.

enum class Kind : uint8_t {
  HEADING,   // a word over the rows under it
  VALUE,     // a name and what the entity says
  NOTE,      // the same, with room for a sentence under the name
  SELECT,    // a key that opens the list of a select's options
  SWITCH,    // a key with a switch, which asks first
  PRESS,     // a key that presses a button entity
  PORTAL,    // a key that opens the router for a hotspot's own login page
  PASSWORD,  // a key that opens the keyboard; it says whether a password is set, never which
};
// How good a value is, for its colour.
// PATH is a way to the internet that may be off without anything being wrong; ABROAD is on in a foreign network.
enum class Judge : uint8_t { NONE, ONLINE, PATH, WIFI, RSRP, SINR, ABROAD, LIMIT };

struct Item {
  Kind kind;
  const char *id;                 // the tile's entity option; "" for a heading
  const char *label;              // a text key of part "screen"
  uint8_t section = 0;            // a wide tile puts the second section beside the first
  uint32_t icon = 0;
  const char *question = nullptr;  // a text key: it asks this first
  Judge judge = Judge::NONE;
  Tone on = Tone::ACCENT;         // a switch that is on
};

struct Panel {
  const char *id, *title;
  uint32_t icon;
  const Item *items;
  int count;
};

static const Item CONNECTION[] = {
    {Kind::VALUE, "uplink", "uplink"},
    {Kind::VALUE, "internet", "internet", 0, 0, nullptr, Judge::ONLINE},
    {Kind::VALUE, "wifi_name", "wifi_name"},
    {Kind::VALUE, "wifi_signal", "wifi_signal", 0, 0, nullptr, Judge::WIFI},
    {Kind::VALUE, "portal", "portal"},
    {Kind::VALUE, "over_wifi", "over_wifi", 0, 0, nullptr, Judge::PATH},
    {Kind::VALUE, "over_mobile", "over_mobile", 0, 0, nullptr, Judge::PATH},
    {Kind::VALUE, "clients", "clients"},
    {Kind::SELECT, "priority", "priority"},
    {Kind::PORTAL, "portal", "portal_start", 0, ICON_LOGIN, "portal_question"},
};
static const Item WIFI[] = {
    {Kind::HEADING, "", "new_network", 0},
    {Kind::PRESS, "scan", "scan", 0, ICON_WIFI},
    {Kind::SELECT, "found", "found", 0},
    {Kind::PASSWORD, "password", "password", 0},
    {Kind::PRESS, "add", "add", 0, ICON_PLUS},
    {Kind::NOTE, "result", "result", 0},
    {Kind::HEADING, "", "saved_networks", 1},
    {Kind::SELECT, "saved", "saved", 1},
    {Kind::PRESS, "connect", "connect", 1, ICON_CONNECT},
    {Kind::PRESS, "remove", "remove", 1, ICON_TRASH, "remove_question"},
};
static const Item MOBILE[] = {
    {Kind::HEADING, "", "reception", 0},
    {Kind::VALUE, "operator", "operator", 0},
    {Kind::VALUE, "network", "network", 0},
    {Kind::VALUE, "band", "band", 0},
    {Kind::VALUE, "rsrp", "rsrp", 0, 0, nullptr, Judge::RSRP},
    {Kind::VALUE, "sinr", "sinr", 0, 0, nullptr, Judge::SINR},
    {Kind::SELECT, "sim", "sim", 0},
    {Kind::HEADING, "", "usage", 1},
    {Kind::VALUE, "today", "today", 1},
    {Kind::VALUE, "month", "month", 1},
    {Kind::VALUE, "limit", "limit", 1, 0, nullptr, Judge::LIMIT},
    {Kind::VALUE, "abroad", "abroad", 1, 0, nullptr, Judge::ABROAD},
    {Kind::SWITCH, "roaming1", "roaming1", 1, 0, "roaming_question", Judge::NONE, Tone::BUSY},
    {Kind::SWITCH, "roaming2", "roaming2", 1, 0, "roaming_question", Judge::NONE, Tone::BUSY},
};
static const Item ACCESS[] = {
    {Kind::SWITCH, "http", "http", 0, 0, "access_question", Judge::NONE, Tone::ALERT},
    {Kind::SWITCH, "https", "https", 0, 0, "access_question", Judge::NONE, Tone::ALERT},
    {Kind::SWITCH, "ssh", "ssh", 0, 0, "access_question", Judge::NONE, Tone::ALERT},
    {Kind::PRESS, "restart", "restart", 0, ICON_RESTART, "restart_question"},
};
template<int N> static constexpr int size(const Item (&)[N]) { return N; }
static const Panel PANELS[] = {
    {"connection", "connection", ICON_ROUTER, CONNECTION, size(CONNECTION)},
    {"wifi", "wifi", ICON_WIFI, WIFI, size(WIFI)},
    {"mobile", "mobile", ICON_PHONE, MOBILE, size(MOBILE)},
    {"access", "access", ICON_SHIELD, ACCESS, size(ACCESS)},
};
static constexpr int MOST_ITEMS = 16;
static constexpr int DOT = 12;  // the dot of a judged value

static bool is_key(Kind k) { return k != Kind::HEADING && k != Kind::VALUE && k != Kind::NOTE; }

// ---- Values

static bool number_of(const char *text, float &out) {
  char *end = nullptr;
  out = strtof(text, &end);
  return end != text && *end == '\0' && std::isfinite(out);
}

static Tone judged(Judge judge, const char *state, const char *unit) {
  if (judge == Judge::NONE || no_value(state)) return Tone::NORMAL;
  if (judge == Judge::ONLINE) return strcmp(state, "on") == 0 ? Tone::GOOD : Tone::ALERT;
  if (judge == Judge::PATH) return strcmp(state, "on") == 0 ? Tone::GOOD : Tone::NORMAL;
  if (judge == Judge::ABROAD) return strcmp(state, "on") == 0 ? Tone::BUSY : Tone::NORMAL;
  float v;
  if (!number_of(state, v)) return Tone::NORMAL;
  if (judge == Judge::LIMIT) return v >= 95 ? Tone::ALERT : v >= 80 ? Tone::BUSY : Tone::GOOD;
  float good = 0, fair = 0;
  switch (judge) {
    case Judge::WIFI:
      if (unit[0] == '%') good = 60, fair = 35;
      else good = -67, fair = -75;
      break;
    case Judge::RSRP: good = -95, fair = -110; break;
    case Judge::SINR: good = 13, fair = 0; break;
    default: break;
  }
  return v >= good ? Tone::GOOD : v >= fair ? Tone::BUSY : Tone::ALERT;
}

// One tile of the table above, in one column, or with its two sections beside each other where it is wide enough.
class PanelTile : public tessera::Tile {
 public:
  PanelTile(Rutx50 *plugin, const Panel &panel) : plugin_(plugin), panel_(panel) {}

  void create(const tessera::TileContext &c) override {
    tile_ = c.tile;
    minutes_ = c.options["portal_minutes"] | 10;
    const int icon = ui::line_height(Font::ICON_SMALL), gap = ui::px(10);
    const int head_h = std::max(icon, ui::line_height(Font::HEADLINE));
    icon_ = line(c.parent, Font::ICON_SMALL, theme::ACCENT, 0, 0, icon, head_h);
    ui::set_text(icon_, ui::icon(panel_.icon));
    // Two sensors of the same kind (one per Wi-Fi band) are shown as one number.
    both_clients_ = strcmp(c.options["clients"] | "", c.options["clients2"] | "") != 0;
    title_ = line(c.parent, Font::HEADLINE, theme::INK, icon + gap, 0, c.width - icon - gap, head_h);
    ui::set_text(title_, c.name && c.name[0] ? c.name : plugin_->text(panel_.title));

    bool sections[2] = {false, false};  // which hold more than their heading
    for (int i = 0; i < panel_.count && count_ < MOST_ITEMS; ++i) {
      const Item &item = panel_.items[i];
      const char *entity = item.id[0] ? c.options[item.id] | "" : "";
      if (item.kind != Kind::HEADING && !entity[0]) continue;
      Row &r = rows_[count_++];
      r.item = &item;
      copy(r.entity, sizeof(r.entity), entity);
      if (item.kind != Kind::HEADING) sections[item.section] = true;
    }
    // A heading over nothing is left out.
    int kept = 0;
    for (int i = 0; i < count_; ++i)
      if (rows_[i].item->kind != Kind::HEADING || sections[rows_[i].item->section]) rows_[kept++] = rows_[i];
    count_ = kept;
    const int top = head_h + ui::px(14), room = c.height - top, between = ui::px(28);
    if (!sections[0] && !sections[1]) {
      empty_ = ui::text(c.parent, Font::BODY_LARGE, theme::MUTED);
      place(empty_, 0, top, c.width, std::max(room, ui::line_height(Font::BODY_LARGE)));
      ui::set_text(empty_, plugin_->text("choose_entities"));
    } else if (sections[0] && sections[1] && c.width >= ui::px(680)) {
      const int w = (c.width - between) / 2;
      lay_out(c.parent, 0, top, w, room, 1);
      lay_out(c.parent, w + between, top, w, room, 2);
    } else {
      lay_out(c.parent, 0, top, c.width, room, 3);
    }
    paint();
  }

  void on_state(JsonObjectConst data) override {
    JsonObjectConst entities = data["entities"];
    for (int i = 0; i < count_; ++i) {
      Row &r = rows_[i];
      if (r.item->kind == Kind::HEADING) continue;
      JsonObjectConst e = entities[r.item->id];
      const char *state = e["state"] | "";
      // Of the password only whether there is one is kept.
      if (r.item->kind == Kind::PASSWORD) state = no_value(state) ? "" : "*";
      copy(r.state, sizeof(r.state), state);
      float one, other;
      if (both_clients_ && strcmp(r.item->id, "clients") == 0 && number_of(state, one) &&
          number_of(entities["clients2"]["state"] | "", other))
        snprintf(r.state, sizeof(r.state), "%d", static_cast<int>(one + other));
      copy(r.unit, sizeof(r.unit), e["attributes"]["unit_of_measurement"] | "");
    }
    paint();
  }

  void on_tick(uint32_t epoch) override { paint(); }  // "Sent" goes after a few seconds
  void on_theme() override { paint(); }

  void on_tap() override {
    const tessera::Point p = tessera::tap_point();
    for (int i = 0; i < count_; ++i) {
      const Row &r = rows_[i];
      if (!r.drawn || !is_key(r.item->kind) || !r.key.box.hit(p)) continue;
      press(r);
      return;
    }
  }

 private:
  struct Row {
    const Item *item{};
    char entity[96] = "", state[96] = "", unit[12] = "";
    bool drawn = false, stacked = false;
    Key key;                              // PRESS and PORTAL whole; of the others its block alone
    lv_obj_t *label{}, *value{}, *mark{}, *rule{};  // mark: a select's arrow, a switch's knob, a value's dot
    lv_obj_t *track{};
    Box said;                             // where the value stands; its font is the largest of two that fits
    int knob_off = 0, knob_on = 0, knob_y = 0;
  };

  // The least height of a row that can be read and hit, and the most it takes.
  static int least(Kind k) {
    if (k == Kind::HEADING) return ui::line_height(Font::TITLE) + ui::px(4);
    if (k == Kind::VALUE) return ui::line_height(Font::BODY_LARGE) + ui::px(8);
    if (k == Kind::NOTE) return ui::line_height(Font::BODY) + ui::line_height(Font::BODY_LARGE) + ui::px(8);
    return std::max(ui::mm(8), ui::line_height(Font::BODY_LARGE) + ui::px(12));
  }
  static int most(Kind k) {
    if (k == Kind::HEADING) return least(k);
    if (k == Kind::VALUE) return ui::mm(13);
    if (k == Kind::NOTE) return ui::line_height(Font::BODY) + ui::line_height(Font::BODY_LARGE) * 5 / 2 + ui::px(8);
    return ui::mm(18);
  }

  // Whether a key's words fit half a line, so it can share one.
  bool halves(const Row &r, int half) {
    const Kind k = r.item->kind;
    const int words = ui::text_width(plugin_->text(r.item->label), Font::BODY_LARGE) + 2 + ui::px(10);
    if (k == Kind::PRESS) return words + ui::line_height(Font::ICON_SMALL) + 2 * ui::px(8) <= half;
    if (k == Kind::PASSWORD) return words + ui::line_height(Font::ICON_SMALL) + 2 * ui::px(14) <= half;
    return k == Kind::SWITCH && words + ui::px(50) + 2 * ui::px(14) <= half;
  }

  // The rows of the sections in `which` (1 the first, 2 the second, 3 both) into a column. Where they do not all fit,
  // the headings go first, then short keys share a line, then the values that only tell something go, from the last.
  void lay_out(lv_obj_t *parent, int x, int top, int w, int room, int which) {
    const int gap = ui::px(8);
    Row *in[MOST_ITEMS];
    bool beside[MOST_ITEMS] = {};  // on the line of the row before it
    int n = 0, half = (w - gap) / 2;
    for (int i = 0; i < count_; ++i) {
      if (which & (1 << rows_[i].item->section)) in[n++] = &rows_[i];
    }
    auto needed = [&]() {
      int sum = n ? -gap : 0;
      for (int i = 0; i < n; ++i)
        if (!beside[i]) sum += least(in[i]->item->kind) + gap;
      return sum;
    };
    auto drop = [&](auto goes) {
      for (int i = n - 1; i >= 0 && needed() > room; --i)
        if (goes(in[i]->item->kind)) {
          if (i + 1 < n && beside[i + 1]) beside[i + 1] = false;
          for (int k = i; k + 1 < n; ++k) in[k] = in[k + 1], beside[k] = beside[k + 1];
          --n;
        }
    };
    drop([](Kind k) { return k == Kind::HEADING; });
    for (int i = n - 1; i > 0 && needed() > room; --i)
      if (in[i]->item->section == in[i - 1]->item->section && halves(*in[i], half) && halves(*in[i - 1], half))
        beside[i--] = true;
    drop([](Kind k) { return k == Kind::VALUE || k == Kind::NOTE; });
    drop([](Kind) { return true; });
    // What is left over goes to the rows alike, each up to its most.
    int heights[MOST_ITEMS], spare = room - needed();
    for (int i = 0; i < n; ++i) heights[i] = least(in[i]->item->kind);
    for (bool grew = true; grew && spare > 0;) {
      grew = false;
      for (int i = 0; i < n && spare > 0; ++i)
        if (!beside[i] && heights[i] < most(in[i]->item->kind)) ++heights[i], --spare, grew = true;
    }
    int y = top;
    for (int i = 0; i < n; ++i) {
      if (i + 1 < n && beside[i + 1]) {
        make(parent, *in[i], {x, y, half, heights[i]}, 0);
        make(parent, *in[i + 1], {x + w - half, y, half, heights[i]}, 0);
        y += heights[i++] + gap;
        continue;
      }
      const bool ruled = i + 1 < n && in[i]->item->kind == Kind::VALUE && in[i + 1]->item->kind == Kind::VALUE;
      make(parent, *in[i], {x, y, w, heights[i]}, ruled ? gap / 2 : 0);
      y += heights[i] + gap;
    }
  }

  void make(lv_obj_t *parent, Row &r, const Box &b, int rule_below) {
    const Item &item = *r.item;
    const char *words = plugin_->text(item.label);
    const int pad = ui::px(14), body = ui::line_height(Font::BODY), large = ui::line_height(Font::BODY_LARGE);
    r.drawn = true;
    r.key.box = b;
    switch (item.kind) {
      case Kind::HEADING:
        r.label = line(parent, Font::TITLE, theme::MUTED, b.x, b.y, b.w, b.h);
        ui::set_text(r.label, words);
        return;
      case Kind::VALUE: {
        // The name takes what it needs, up to half; the value has the rest.
        const int name_w = std::min(b.w * 11 / 20, ui::text_width(words, Font::BODY_LARGE) + 2), gap = ui::px(10);
        r.label = line(parent, Font::BODY_LARGE, theme::MUTED, b.x, b.y, name_w, b.h);
        r.said = {b.x + name_w + gap, b.y, b.w - name_w - gap, b.h};
        // How good a value is says a dot before it: amber words do not read on the light look's white.
        if (r.item->judge != Judge::NONE) {
          const int dot = ui::px(DOT), room = dot + ui::px(8);
          r.said.x += room;
          r.said.w -= room;
          r.mark = ui::block(parent, theme::LINE);
          lv_obj_set_style_radius(r.mark, dot / 2, 0);
          place(r.mark, r.said.x - room, b.y + (b.h - dot) / 2, dot, dot);
        }
        r.value = line(parent, Font::BODY_LARGE, theme::INK, r.said.x, r.said.y, r.said.w, r.said.h, LV_TEXT_ALIGN_RIGHT);
        ui::set_text(r.label, words);
        if (rule_below) {
          r.rule = ui::block(parent, theme::LINE);
          lv_obj_set_style_radius(r.rule, 0, 0);
          place(r.rule, b.x, b.y + b.h + rule_below, b.w, 1);
        }
        return;
      }
      case Kind::NOTE:
        r.label = line(parent, Font::BODY, theme::MUTED, b.x, b.y, b.w, body);
        r.value = ui::text(parent, Font::BODY_LARGE, theme::INK);
        place(r.value, b.x, b.y + body + ui::px(4), b.w, b.h - body - ui::px(4));
        ui::set_text(r.label, words);
        return;
      case Kind::PRESS:
      case Kind::PORTAL:
        r.key.make(parent, b, Font::BODY_LARGE, item.icon);
        return;
      default: break;
    }
    // A key with a name, what it says now, and an arrow or a switch at its end.
    r.key.back = ui::block(parent, theme::BUTTON);
    place(r.key.back, b.x, b.y, b.w, b.h);
    ui::takes_taps(r.key.back);
    int end;
    if (item.kind == Kind::SWITCH) {
      const int track_h = ui::px(28), track_w = ui::px(50), rim = ui::px(3), knob = track_h - 2 * rim;
      end = track_w;
      r.track = ui::block(r.key.back, theme::PANEL_TOGGLE_OFF);
      lv_obj_set_style_radius(r.track, track_h / 2, 0);
      place(r.track, b.w - pad - track_w, (b.h - track_h) / 2, track_w, track_h);
      r.mark = ui::block(r.track, theme::KNOB);
      lv_obj_set_style_radius(r.mark, knob / 2, 0);
      r.knob_off = rim, r.knob_on = track_w - rim - knob, r.knob_y = rim;
      place(r.mark, r.knob_off, r.knob_y, knob, knob);
    } else {
      end = ui::line_height(Font::ICON_SMALL);
      r.mark = line(r.key.back, Font::ICON_SMALL, theme::MUTED, b.w - pad - end, 0, end, b.h);
      ui::set_text(r.mark, ui::icon(item.kind == Kind::SELECT ? ICON_DOWN : ICON_RIGHT));
    }
    const int inner = b.w - 2 * pad - end - ui::px(10);
    r.stacked = b.h >= body + large + ui::px(10);
    if (r.stacked) {  // the name over what it says
      const int most = std::max(large, std::min(ui::line_height(Font::HEADLINE), b.h - body - ui::px(10)));
      const int y = (b.h - body - most) / 2;
      r.label = line(r.key.back, Font::BODY, theme::MUTED, pad, y, inner, body);
      r.said = {pad, y + body, inner, most};
      r.value = line(r.key.back, Font::BODY_LARGE, theme::INK, r.said.x, r.said.y, r.said.w, r.said.h);
    } else {
      const int name_w = std::min(inner * 11 / 20, ui::text_width(words, Font::BODY_LARGE) + 2), gap = ui::px(10);
      r.label = line(r.key.back, Font::BODY_LARGE, theme::INK, pad, 0, name_w, b.h);
      r.value = line(r.key.back, Font::BODY_LARGE, theme::MUTED, pad + name_w + gap, 0, inner - name_w - gap, b.h,
                     LV_TEXT_ALIGN_RIGHT);
    }
    ui::set_text(r.label, words);
  }

  // What a row's entity says, in the screen's words.
  std::string said(const Row &r) const {
    const Kind kind = r.item->kind;
    if (kind == Kind::PASSWORD) {
      if (plugin_->sent_now(r.entity) == Rutx50::Sent::FAILED) return plugin_->text("not_sent");
      return plugin_->text(r.state[0] ? "password_set" : "password_empty");
    }
    if (r.item->judge == Judge::LIMIT && no_value(r.state)) return plugin_->text("no_limit");
    if (no_value(r.state)) return kind == Kind::SELECT && strcmp(r.state, "unknown") == 0 ? plugin_->text("choose") : "–";
    if (kind == Kind::SWITCH) return plugin_->text(strcmp(r.state, "on") == 0 ? "on" : "off");
    if (r.item->judge == Judge::ABROAD) return plugin_->text(strcmp(r.state, "on") == 0 ? "yes" : "no");
    if (r.item->judge == Judge::ONLINE || r.item->judge == Judge::PATH)
      return plugin_->text(strcmp(r.state, "on") == 0 ? "online" : "offline");
    float v;
    if (!r.unit[0] || !number_of(r.state, v)) {
      return plugin_->word(r.item->id, r.state);
    }
    const char *unit = r.unit;
    if (strcmp(unit, "MB") == 0 && std::fabs(v) >= 1000) v /= 1000, unit = "GB";
    const float size = std::fabs(v);
    const int digits = v == std::round(v) || size >= 100 ? 0 : size >= 10 ? 1 : 2;
    char number[32];
    snprintf(number, sizeof(number), "%.*f", digits, static_cast<double>(v));
    for (char *c = number; *c; ++c)
      if (*c == '.') *c = plugin_->text("decimal")[0];
    return std::string(number) + " " + unit;
  }

  // A value in the larger font where its row and its width take it, else in the smaller one.
  static void show(const Row &r, const std::string &words) {
    const bool large = r.said.h >= ui::line_height(Font::HEADLINE) && ui::text_width(words, Font::HEADLINE) <= r.said.w;
    const Font font = large ? Font::HEADLINE : Font::BODY_LARGE;
    const int h = ui::line_height(font);
    ui::set_font(r.value, font);
    lv_obj_set_pos(r.value, r.said.x, r.said.y + (r.said.h - h) / 2);
    ui::set_text(r.value, words);
    if (r.item->kind != Kind::VALUE || !r.mark) return;
    // The label is as wide as its words, so the dot stands beside it and not in its empty part.
    const int w = std::min(r.said.w, ui::text_width(words, font) + 2);
    lv_obj_set_width(r.value, w);
    lv_obj_set_x(r.value, r.said.x + r.said.w - w);
    lv_obj_set_x(r.mark, r.said.x + r.said.w - w - ui::px(DOT) - ui::px(8));
  }

  void paint() {
    Tone head = Tone::ACCENT;
    for (int i = 0; i < count_; ++i) {
      Row &r = rows_[i];
      const Kind kind = r.item->kind;
      // The connection's icon says whether the internet is there.
      if (r.item->judge == Judge::ONLINE && !no_value(r.state)) head = judged(Judge::ONLINE, r.state, "");
      if (!r.drawn) continue;
      const bool there = strcmp(r.state, "unavailable") != 0 && r.state[0];
      switch (kind) {
        case Kind::HEADING:
          ui::set_color(r.label, theme::MUTED);
          break;
        case Kind::VALUE:
        case Kind::NOTE:
          ui::set_color(r.label, theme::MUTED);
          if (kind == Kind::VALUE) show(r, said(r));
          else ui::set_text(r.value, said(r));
          ui::set_color(r.value, theme::INK);
          if (r.mark) {
            const Tone tone = judged(r.item->judge, r.state, r.unit);
            shown(r.mark, tone != Tone::NORMAL);
            ui::set_fill(r.mark, tone, theme::LINE);
          }
          if (r.rule) ui::set_fill(r.rule, Tone::NORMAL, theme::LINE);
          break;
        case Kind::PRESS:
        case Kind::PORTAL: {
          const Rutx50::Sent sent = plugin_->sent_now(r.entity);
          r.key.say(plugin_->text(sent == Rutx50::Sent::YES      ? "sent"
                                  : sent == Rutx50::Sent::FAILED ? "not_sent"
                                                                        : r.item->label));
          const bool danger = !strcmp(r.item->id, "restart") || !strcmp(r.item->id, "remove");
          const Tone tone = sent == Rutx50::Sent::YES ? Tone::GOOD
                            : sent == Rutx50::Sent::FAILED || danger ? Tone::ALERT : Tone::NORMAL;
          r.key.paint(theme::BUTTON, there ? theme::INK : theme::OFF, there ? tone : Tone::NORMAL);
          break;
        }
        case Kind::SWITCH: {
          const bool on = strcmp(r.state, "on") == 0;
          ui::set_fill(r.track, on ? r.item->on : Tone::NORMAL, theme::PANEL_TOGGLE_OFF);
          ui::set_fill(r.mark, Tone::NORMAL, theme::KNOB);
          lv_obj_set_pos(r.mark, on ? r.knob_on : r.knob_off, r.knob_y);
          // Amber is for the switch alone: as words it is too pale on the light look.
          paint_named(r, on && r.item->on != Tone::BUSY ? r.item->on : Tone::NORMAL);
          break;
        }
        default:
          ui::set_color(r.mark, theme::MUTED);
          paint_named(r, Tone::NORMAL);
      }
    }
    ui::set_tone(icon_, head, theme::ACCENT);
    ui::set_color(title_, theme::INK);
    if (empty_) ui::set_color(empty_, theme::MUTED);
  }

  void paint_named(const Row &r, Tone tone) {
    ui::set_fill(r.key.back, Tone::NORMAL, theme::BUTTON);
    ui::set_color(r.label, r.stacked ? theme::MUTED : theme::INK);
    if (r.stacked) show(r, said(r));
    else ui::set_text(r.value, said(r));
    ui::set_tone(r.value, tone, r.stacked ? theme::INK : theme::MUTED);
  }

  void press(const Row &r) {
    const Item &item = *r.item;
    if (!r.state[0] && item.kind != Kind::PASSWORD) return;       // nothing heard of it yet
    if (strcmp(r.state, "unavailable") == 0) return;
    Rutx50 *plugin = plugin_;
    if (item.kind == Kind::SELECT) {
      const char *option = item.id;
      const tessera::Text entity(r.entity), title(plugin_->text(item.label));
      tessera::show_popup(plugin_, [plugin, option, entity, title]() {
        return new Picker(plugin, option, entity.c_str(), title.c_str());
      });
      return;
    }
    if (item.kind == Kind::PASSWORD) {
      tessera::open_card(plugin_->plugin_id(), "password", r.entity, tile_, plugin_->text("password_title"));
      return;
    }
    Order order;
    copy(order.entity, sizeof(order.entity), r.entity);
    if (item.kind == Kind::SWITCH) {
      if (strcmp(r.state, "on") != 0 && strcmp(r.state, "off") != 0) return;
      order.how = Order::How::SWITCH;
      order.on = strcmp(r.state, "on") != 0;
    } else if (item.kind == Kind::PORTAL) {
      order.how = Order::How::PORTAL;
      order.minutes = minutes_;
    }
    if (!item.question) {
      carry_out(plugin_, order);
      paint();
      return;
    }
    Question q;
    q.order = order;
    q.text = plugin_->text(item.question);
    const char *name = plugin_->text(item.label);
    if (item.kind == Kind::SWITCH) {
      copy(q.title, sizeof(q.title), tessera::fill(plugin_->text(order.on ? "turn_on" : "turn_off"), "name", name).c_str());
      q.yes = plugin_->text(order.on ? "yes_on" : "yes_off");
      q.danger = order.on;
    } else {
      copy(q.title, sizeof(q.title), name);
      q.yes = plugin_->text(item.kind == Kind::PORTAL ? "yes_start" : !strcmp(item.id, "remove") ? "yes_remove" : "yes_restart");
      q.danger = item.kind != Kind::PORTAL;
    }
    tessera::show_popup(plugin_, [plugin, q]() { return new Ask(plugin, q); });
  }

  Rutx50 *plugin_;
  const Panel &panel_;
  int tile_ = -1, minutes_ = 10, count_ = 0;
  bool both_clients_ = false;
  Row rows_[MOST_ITEMS];
  lv_obj_t *icon_{}, *title_{}, *empty_{};
};

// ---- The plugin

void Rutx50::setup() {
  add_tile("connection", [this]() { return new PanelTile(this, PANELS[0]); });
  add_tile("wifi", [this]() { return new PanelTile(this, PANELS[1]); });
  add_tile("mobile", [this]() { return new PanelTile(this, PANELS[2]); });
  add_tile("access", [this]() { return new PanelTile(this, PANELS[3]); });
  add_card("password", [this]() { return new PasswordCard(this); }, true);
}

std::string Rutx50::word(const char *option, const char *state) const {
  for (const char *has_words : {"uplink", "portal", "priority", "sim"})
    if (strcmp(option, has_words) == 0) {
      const char *known = text((std::string("state_") + state).c_str());
      if (known && known[0]) return known;
    }
  if (strcmp(option, "result") == 0) return message(state);
  Network found;
  if (strcmp(option, "found") == 0 && read_network(state, found)) return found.name + " · " + band(found.band);
  return state;
}

std::string Rutx50::band(const std::string &band) const {
  std::string out = band;
  for (char &c : out)
    if (c == '.') c = text("decimal")[0];
  return out;
}

// What the integration says of the last thing done with a network. It says so in English whatever the language of Home
// Assistant; a sentence it does not say here, and the router's own reason, stay as they are.
std::string Rutx50::message(const std::string &said) const {
  using tessera::fill;
  static constexpr struct {
    const char *between, *key;
  } FAILED[] = {{" not saved: ", "msg_not_saved"}, {" not removed: ", "msg_not_removed"}, {" not connected: ", "msg_not_connected"}};
  for (const auto &f : FAILED) {
    const size_t at = said.find(f.between);
    if (at != std::string::npos)
      return fill(text(f.key), "name", said.substr(0, at).c_str()) + " " + said.substr(at + strlen(f.between));
  }
  auto after = [&](const char *start) { return said.rfind(start, 0) == 0 ? said.substr(strlen(start)) : std::string(); };
  if (!after("Scanning for networks").empty()) return text("msg_scanning");
  std::string rest = after("Scan failed: ");
  if (!rest.empty()) return std::string(text("msg_scan_failed")) + " " + rest;
  rest = after("Saved ");
  if (!rest.empty()) return fill(text("msg_saved"), "name", rest.c_str());
  rest = after("Removed ");
  if (!rest.empty()) return fill(text("msg_removed"), "name", rest.c_str());
  rest = after("Connecting to ");
  if (rest.size() > 4 && rest.compare(rest.size() - 4, 4, " ...") == 0)
    return fill(text("msg_connecting"), "name", rest.substr(0, rest.size() - 4).c_str());
  int fresh, seen, saved;
  if (sscanf(said.c_str(), "%d new networks (%d seen, %d already saved)", &fresh, &seen, &saved) == 3) {
    std::string out = fill(text("msg_found"), "n", std::to_string(fresh).c_str());
    out = fill(out.c_str(), "seen", std::to_string(seen).c_str());
    return fill(out.c_str(), "saved", std::to_string(saved).c_str());
  }
  return said;
}

bool read_network(const std::string &text, Network &out) {
  static const std::string DOT_BETWEEN = " · ";
  const size_t open = text.rfind(" [");
  if (open == std::string::npos || open == 0) return false;
  const bool whole = text.back() == ']';
  if (!whole && text.size() < CUT_FROM) return false;
  const std::string inside = text.substr(open + 2, text.size() - open - 2 - (whole ? 1 : 0));
  const size_t first = inside.find(DOT_BETWEEN);
  if (first == std::string::npos) return false;
  const std::string rest = inside.substr(first + DOT_BETWEEN.size());
  const size_t second = rest.find(DOT_BETWEEN);
  const std::string security = rest.substr(0, rest.find(' '));
  auto says = [&](const char *word) { return whole ? security == word : std::string(word).rfind(security, 0) == 0; };
  if (security.empty() || (!says("secured") && !says("open"))) return false;
  out.name = text.substr(0, open);
  out.band = inside.substr(0, first);
  out.secured = says("secured");
  out.bars = 0;
  if (whole && second != std::string::npos) {
    const int dbm = atoi(rest.c_str() + second + DOT_BETWEEN.size());
    if (dbm < 0) out.bars = dbm >= -55 ? 4 : dbm >= -67 ? 3 : dbm >= -75 ? 2 : 1;
  }
  return true;
}

void Rutx50::sent(const char *entity, bool ok) {
  copy(sent_entity_, sizeof(sent_entity_), entity);
  sent_at_ = millis();
  sent_ok_ = ok;
}

Rutx50::Sent Rutx50::sent_now(const char *entity) const {
  if (!sent_entity_[0] || strcmp(sent_entity_, entity) != 0 || millis() - sent_at_ > 3000) return Sent::NO;
  return sent_ok_ ? Sent::YES : Sent::FAILED;
}

}  // namespace esphome::rutx50

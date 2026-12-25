#pragma once
#include <cstdint>
#include <string>
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::rutx50 {

// A network the router found, out of the one text the integration makes of it: "Camping [5 GHz · secured · -61 dBm]".
struct Network {
  std::string name, band;
  bool secured = false;
  int bars = 0;  // 1 to 4; 0 when it does not say how strong it is
};
// False for a text of another shape, which is shown as it is. The app cuts a text of a list to 48 bytes, so the end of
// a long one may be missing: the name (at most 32 bytes) and the band are always whole, the security has its first letter,
// and how strong it is stays 0.
bool read_network(const std::string &text, Network &out);
constexpr size_t CUT_FROM = 45;  // a cut text is 45 to 48 bytes long, as no character is broken

// The plugin: four tiles (connection, wifi, mobile, access) that show a router's entities and switch them, a popup that
// asks first, a popup to choose from a list, and a card with a keyboard for the Wi-Fi password.
class Rutx50 : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // The key pressed last, so the tile says "Sent" on it for a moment, also when a popup sent it.
  void sent(const char *entity, bool ok);
  enum class Sent : uint8_t { NO, YES, FAILED };
  Sent sent_now(const char *entity) const;
  // What an entity option says, as the screen writes it: the integration's own words ("wifi_first", "sim_1",
  // "login_required") in the screen's language, and every other text, such as the name of a network, as it is.
  std::string word(const char *option, const char *state) const;
  // A band as the integration writes it ("2.4 GHz"), with the screen's decimal sign.
  std::string band(const std::string &band) const;

 protected:
  std::string message(const std::string &said) const;
  char sent_entity_[96] = "";
  uint32_t sent_at_{0};  // millis()
  bool sent_ok_{false};
};

}  // namespace esphome::rutx50

#pragma once
#include <cstdint>
#include <string>
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::rutx50 {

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

 protected:
  char sent_entity_[96] = "";
  uint32_t sent_at_{0};  // millis()
  bool sent_ok_{false};
};

}  // namespace esphome::rutx50

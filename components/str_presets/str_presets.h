#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::str_presets {

// The plugin: the tile "presets", the six preset keys of a SoundTouch speaker running ST Reborn.
class StrPresets : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
};

}  // namespace esphome::str_presets

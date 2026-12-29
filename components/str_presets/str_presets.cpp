#include "str_presets.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace esphome::str_presets {

using tessera::Font;
namespace ui = tessera::ui;

// ST Reborn has twelve preset keys: the speaker's six, and the six of the second row (a double press on the speaker).
// They stand in the player's source list as "1: Name" ... "12: Name", next to the inputs (AUX IN, Bluetooth).
static constexpr int PRESETS = 12;
static constexpr int PER_PAGE = 6;  // keys of a page; a tile wide and high enough shows all twelve at once
static constexpr uint32_t ICON_PLAY = 0xF040A, ICON_PAUSE = 0xF03E4, ICON_POWER = 0xF0425, ICON_DOWN = 0xF075E,
                          ICON_UP = 0xF075D;

// How long the tile shows what was asked for (a preset, power) while Home Assistant has not said yet that the speaker
// agrees. The ST Reborn player asks a speaker in standby only once a minute, so its word can come late.
static constexpr uint32_t PENDING_SECONDS = 25;

static void copy(char *to, size_t room, const char *from) {
  strncpy(to, from ? from : "", room - 1);
  to[room - 1] = '\0';
}

// The colours of the keys come from the look, as every colour of a tile: the screen's accent, the four colours of the
// Tessera mark and the red of an alert. "Each" gives the tab of every preset a colour of its own, by its number.
enum Hue { H_ACCENT, H_GREEN, H_AMBER, H_BLUE, H_PURPLE, H_RED, H_EACH };
static constexpr int EACH[6] = {H_BLUE, H_GREEN, H_AMBER, H_RED, H_PURPLE, H_ACCENT};

static int hue_of(const char *name) {
  static const char *const names[] = {"accent", "green", "amber", "blue", "purple", "red", "each"};
  for (int i = 0; i < 7; ++i)
    if (name && strcmp(name, names[i]) == 0) return i;
  return H_ACCENT;
}

static lv_color_t hue_color(int hue) {
  switch (hue) {
    case H_GREEN: return ui::color(theme::MARK_GREEN);
    case H_AMBER: return ui::color(theme::MARK_AMBER);
    case H_BLUE: return ui::color(theme::MARK_BLUE);
    case H_PURPLE: return ui::color(theme::MARK_PURPLE);
    case H_RED: return ui::tone_color(tessera::Tone::ALERT, theme::ACCENT);
    default: return ui::color(theme::ACCENT);
  }
}

// The role of what stands on such a colour: amber is a light colour, so its text is dark.
static theme::Role on_role(int hue) { return hue == H_AMBER ? theme::INSTRUMENT : theme::ON_ACCENT; }

class PresetsTile : public tessera::Tile {
 public:
  explicit PresetsTile(StrPresets *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    copy(entity_, sizeof(entity_), c.entity);
    tab_hue_ = hue_of(c.options["tab_color"] | "accent");
    lit_hue_ = hue_of(c.options["lit_color"] | "accent");
    if (lit_hue_ == H_EACH) lit_hue_ = H_ACCENT;

    // From the top: the preset that plays and what it plays (two lines), the six keys of a page in two columns,
    // and at the bottom a row of five: power, quieter, play or pause, louder, and the other page of presets.
    // A tile too low for all that drops the two lines first, then the row, and shows as many keys as fit.
    const int gap = ui::px(ui::large() ? 10 : 6);
    const int title_h = ui::line_height(Font::TITLE), sub_h = ui::line_height(Font::BODY);
    const int min_h = std::max(ui::line_height(Font::BODY_LARGE) + ui::px(16), ui::mm(8));
    const int head_h = title_h + sub_h;

    // A wide, high tile (the 10-inch screens) shows all twelve presets at once, in 3 or 4 columns, and has no key for
    // the other page. Everything else shows six, in 1 to 3 columns, and a key that switches the page.
    int columns = width_ >= ui::px(260) ? 2 : 1;
    if (width_ >= ui::px(620)) columns = 3;
    const int columns12 = width_ >= ui::px(800) ? 4 : 3;
    const int rows12 = PRESETS / columns12;
    const int keys12_min = rows12 * min_h + (rows12 - 1) * gap;
    all_ = width_ >= ui::px(520) && height_ >= head_h + gap + keys12_min + gap + min_h;
    if (all_) columns = columns12;
    per_page_ = all_ ? PRESETS : PER_PAGE;
    controls_n_ = all_ ? 4 : 5;
    const int rows_wanted = per_page_ / columns;
    const int keys_min = rows_wanted * min_h + (rows_wanted - 1) * gap;

    has_head_ = height_ >= head_h + gap + keys_min + gap + min_h;
    has_controls_ = height_ >= keys_min + gap + min_h;
    const int top = has_head_ ? head_h + gap : 0;
    const int controls_h = has_controls_ ? min_h : 0;
    const int region = height_ - top - (has_controls_ ? controls_h + gap : 0);
    const int rows_fit = std::max(1, (region + gap) / (min_h + gap));
    const int rows = std::min(rows_wanted, rows_fit);
    shown_ = std::min(per_page_, rows * columns);
    const int key_h = (region - (rows - 1) * gap) / rows;
    const int key_w = (width_ - (columns - 1) * gap) / columns;

    if (has_head_) {
      name_ = ui::label(c.parent, Font::TITLE, theme::INK);
      lv_obj_set_size(name_, width_, title_h);
      lv_obj_set_pos(name_, 0, 0);
      sub_ = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_size(sub_, width_, sub_h);
      lv_obj_set_pos(sub_, 0, title_h);
    }
    for (int i = 0; i < shown_; ++i) {
      const int row = i / columns, column = i % columns;
      make_preset_key(c.parent, keys_[i], column * (key_w + gap), top + row * (key_h + gap), key_w, key_h);
      ui::takes_taps(keys_[i].back);  // the key lights under the finger by itself, the tile around it does not
    }
    if (has_controls_) {
      const int y = height_ - controls_h;
      const int w = (width_ - (controls_n_ - 1) * gap) / controls_n_;
      for (int i = 0; i < controls_n_; ++i)
        make_control_key(c.parent, controls_[i], i * (w + gap), y, w, controls_h,
                         i == 4 ? Font::BODY_LARGE : Font::ICON_SMALL);
      for (int i = 0; i < controls_n_; ++i) ui::takes_taps(controls_[i].back);
      ui::set_text(controls_[0].text, ui::icon(ICON_POWER));
      ui::set_text(controls_[1].text, ui::icon(ICON_DOWN));
      ui::set_text(controls_[3].text, ui::icon(ICON_UP));
    }

    // The word that stands in for everything until there is something to press: made last, so it is drawn on top.
    note_ = ui::label(c.parent, Font::BODY_LARGE, theme::MUTED);
    lv_obj_set_size(note_, width_, ui::line_height(Font::BODY_LARGE));
    lv_obj_set_style_text_align(note_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(note_, LV_ALIGN_CENTER, 0, 0);
    paint();
  }

  // The speaker's player: whether it is on, what it plays, how loud, and the list of sources in which the presets
  // stand as "1: Name".
  void on_state(JsonObjectConst data) override {
    got_state_ = true;
    copy(state_, sizeof(state_), data["state"] | "");
    JsonObjectConst attributes = data["attributes"];
    copy(source_, sizeof(source_), attributes["source"] | "");
    copy(title_, sizeof(title_), attributes["media_title"] | "");
    volume_ = attributes["volume_level"].is<float>() ? attributes["volume_level"].as<float>() : -1.0f;

    for (auto &s : sources_) s[0] = '\0';
    found_ = 0;
    for (JsonVariantConst item : attributes["source_list"].as<JsonArrayConst>()) {
      const char *text = item | "";
      char *end = nullptr;
      const long n = strtol(text, &end, 10);
      if (end == text || *end != ':' || n < 1 || n > PRESETS) continue;
      copy(sources_[n - 1], sizeof(sources_[0]), text);
      ++found_;
    }

    // The player agrees with what was asked for: its own word counts again.
    if (want_on_ >= 0 && real_on() == (want_on_ == 1)) want_on_ = -1;
    if (pending_ >= 0 && real_on() && real_current() == pending_) pending_ = -1;
    if (pending_ < 0 && want_on_ < 0) pending_until_ = 0;
    paint();
  }

  void on_theme() override {
    // The lines over the keys and the note keep the colour they were made with, so they get the new look's here.
    if (name_) ui::set_color(name_, theme::INK);
    if (sub_) ui::set_color(sub_, theme::MUTED);
    if (note_) ui::set_color(note_, theme::MUTED);
    paint();
  }

  // Once a second: what was asked for stops being shown when the player does not agree for too long, and a few seconds
  // after a command Home Assistant is asked to read the speaker again.
  void on_tick(uint32_t epoch) override {
    now_ = epoch ? epoch : now_ + 1;
    bool changed = false;
    if (pending_until_ && now_ >= pending_until_) {
      pending_until_ = 0, pending_ = -1, want_on_ = -1;
      changed = true;
    }
    if (kick_a_ && now_ >= kick_a_) kick_a_ = 0, kick();
    if (kick_b_ && now_ >= kick_b_) kick_b_ = 0, kick();
    if (changed) paint();
  }

  void on_tap() override {
    if (!entity_[0]) return;
    const tessera::Point p = tessera::tap_point();
    for (int i = 0; i < shown_; ++i)
      if (inside(keys_[i], p)) {
        select(page_ * per_page_ + i);
        return;
      }
    if (!has_controls_) return;
    if (inside(controls_[0], p)) power();
    else if (inside(controls_[1], p)) tessera::action("media_player.volume_down", entity_);
    else if (inside(controls_[2], p)) {
      tessera::action(playing() ? "media_player.media_pause" : "media_player.media_play", entity_);
      kick_soon();
    } else if (inside(controls_[3], p)) tessera::action("media_player.volume_up", entity_);
    else if (controls_n_ == 5 && inside(controls_[4], p)) {
      page_ = 1 - page_;
      paint();
    }
  }

 private:
  struct Key {
    int x = 0, y = 0, w = 0, h = 0;
    int badge_w = 0, badge_h = 0, text_x = 0, text_w = 0, area_top = 0, area_h = 0, lines_max = 1;
    lv_obj_t *back{}, *badge{}, *num{}, *text{};
  };

  // A preset key: its number in a tab in the top left corner (the key clips it to its own rounded corner), and its name
  // in up to two lines. On a key high enough the name stands under the tab over the whole width; on a lower one beside
  // the tab, and on the lowest in one line.
  static void make_preset_key(lv_obj_t *parent, Key &k, int x, int y, int w, int h) {
    k.x = x, k.y = y, k.w = w, k.h = h;
    k.back = ui::block(parent, theme::ACCENT);
    lv_obj_set_size(k.back, w, h);
    lv_obj_set_pos(k.back, x, y);
    lv_obj_set_style_clip_corner(k.back, true, 0);

    const int pad = ui::px(10), line = ui::line_height(Font::BODY_LARGE);
    const int num_line = ui::line_height(Font::BODY);
    k.badge_h = num_line + ui::px(8);
    k.badge_w = std::max(k.badge_h + ui::px(6), ui::text_width("12", Font::BODY) + ui::px(18));
    k.badge = ui::block(k.back, theme::ACCENT);
    lv_obj_set_size(k.badge, k.badge_w, k.badge_h);
    lv_obj_set_pos(k.badge, 0, 0);
    lv_obj_set_style_radius(k.badge, ui::px(9), 0);
    k.num = ui::label(k.badge, Font::BODY, theme::ON_ACCENT);
    lv_obj_set_size(k.num, k.badge_w, num_line);
    lv_obj_set_style_text_align(k.num, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(k.num, LV_ALIGN_CENTER, 0, 0);

    k.text = ui::text(k.back, Font::BODY_LARGE, theme::INK);
    if (h >= k.badge_h + 2 * line + ui::px(8)) {          // high: under the tab, the whole width
      k.text_x = pad, k.text_w = std::max(1, w - 2 * pad);
      k.area_top = k.badge_h, k.area_h = h - k.badge_h;
    } else {                                               // lower: beside the tab
      k.text_x = k.badge_w + ui::px(8), k.text_w = std::max(1, w - k.text_x - pad);
      k.area_top = 0, k.area_h = h;
    }
    k.lines_max = k.area_h >= 2 * line + ui::px(6) ? 2 : 1;
    lv_obj_set_width(k.text, k.text_w);
    place_text(k, 1);
  }

  // The name in one line or two, in the middle of its room.
  static void place_text(const Key &k, int lines) {
    const int line = ui::line_height(Font::BODY_LARGE);
    lv_obj_set_size(k.text, k.text_w, lines * line);
    lv_obj_set_pos(k.text, k.text_x, k.area_top + (k.area_h - lines * line) / 2);
  }

  // A key of the row at the bottom: an icon or a few characters in the middle.
  static void make_control_key(lv_obj_t *parent, Key &k, int x, int y, int w, int h, Font font) {
    k.x = x, k.y = y, k.w = w, k.h = h;
    k.back = ui::block(parent, theme::ACCENT);
    lv_obj_set_size(k.back, w, h);
    lv_obj_set_pos(k.back, x, y);
    k.text = ui::label(k.back, font, theme::INK);
    lv_obj_set_size(k.text, std::max(1, w - 2 * ui::px(4)), ui::line_height(font));
    lv_obj_set_style_text_align(k.text, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(k.text, LV_ALIGN_CENTER, 0, 0);
  }

  // A finger counts for a key with a bit of room around it, as the keys stand close.
  static bool inside(const Key &k, const tessera::Point &p) {
    if (!k.back || p.x < 0) return false;
    const int slack = ui::px(4);
    return p.x >= k.x - slack && p.x < k.x + k.w + slack && p.y >= k.y - slack && p.y < k.y + k.h + slack;
  }

  // What the player says: on or not, playing or not.
  bool real_on() const {
    return strcmp(state_, "off") != 0 && strcmp(state_, "standby") != 0 && strcmp(state_, "unavailable") != 0 &&
           strcmp(state_, "unknown") != 0 && state_[0];
  }
  // What the tile shows: what was asked for until the player agrees, else the player's word.
  bool on() const { return want_on_ >= 0 ? want_on_ == 1 : real_on(); }
  bool playing() const {
    if (want_on_ == 0) return false;
    if (want_on_ == 1 && !real_on()) return true;
    return strcmp(state_, "playing") == 0 || strcmp(state_, "buffering") == 0;
  }
  int tab_hue_for(int index) const { return tab_hue_ == H_EACH ? EACH[index % 6] : tab_hue_; }

  // The name of a preset without its "3: ", or "" when the speaker has no preset there.
  const char *label(int index) const {
    const char *s = sources_[index];
    const char *colon = strchr(s, ':');
    if (!colon) return "";
    ++colon;
    while (*colon == ' ') ++colon;
    return colon;
  }

  // The preset the player reports as its source, while it is on: -1 for none (an input, or off).
  int real_current() const {
    if (!real_on() || !source_[0]) return -1;
    for (int i = 0; i < PRESETS; ++i)
      if (sources_[i][0] && strcmp(sources_[i], source_) == 0) return i;
    return -1;
  }
  // The preset the tile shows: the one just asked for until the player agrees, else the player's.
  int current() const {
    if (!on()) return -1;
    return pending_ >= 0 ? pending_ : real_current();
  }

  // A tap on a preset: the key answers at once, and the player's own word takes over when it agrees.
  void select(int index) {
    if (!sources_[index][0]) return;
    JsonDocument d;
    d["source"] = sources_[index];
    tessera::action("media_player.select_source", entity_, d.as<JsonVariantConst>());
    if (!(real_on() && real_current() == index)) {
      pending_ = index;
      want_on_ = 1;
      pending_until_ = now_ + PENDING_SECONDS;
    }
    kick_soon();
    paint();
  }

  void power() {
    const bool turn_on = !on();
    tessera::action(turn_on ? "media_player.turn_on" : "media_player.turn_off", entity_);
    want_on_ = turn_on ? 1 : 0;
    pending_ = -1;
    pending_until_ = now_ + PENDING_SECONDS;
    kick_soon();
    paint();
  }

  // The speaker answers a command in a second or two, but the ST Reborn player in Home Assistant asks a speaker in
  // standby only once a minute. So a few seconds after a command Home Assistant is asked to read the speaker again.
  void kick_soon() { kick_a_ = now_ + 4, kick_b_ = now_ + 14; }
  void kick() {
    if (entity_[0]) tessera::action("homeassistant.update_entity", entity_);
  }

  // A key in its colour while it is lit, else a soft key in the card's own colour, as Tessera's own keys. The tab with the
  // number turns the colours round on a key that is lit, so that it still stands out.
  static void paint_key(const Key &k, bool lit, bool dim, int tab_hue, int lit_hue) {
    if (!k.back) return;
    if (lit) {
      const lv_color_t fill = hue_color(lit_hue);
      lv_obj_set_style_bg_color(k.back, fill, 0);
      ui::set_color(k.text, on_role(lit_hue));
      if (k.badge) {
        lv_obj_set_style_bg_color(k.badge, ui::color(on_role(lit_hue)), 0);
        lv_obj_set_style_text_color(k.num, fill, 0);
      }
    } else {
      lv_obj_set_style_bg_color(k.back, lv_color_mix(ui::color(theme::INK), ui::card_color(), 26), 0);
      ui::set_color(k.text, dim ? theme::MUTED : theme::INK);
      if (k.badge) {
        lv_obj_set_style_bg_color(
            k.badge, dim ? lv_color_mix(ui::color(theme::INK), ui::card_color(), 40) : hue_color(tab_hue), 0);
        ui::set_color(k.num, on_role(tab_hue));
      }
    }
  }

  static void show(lv_obj_t *obj, bool visible) {
    if (!obj) return;
    if (visible) lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  }

  void paint() {
    const bool chosen = entity_[0] != '\0';
    const bool presets = chosen && !(got_state_ && found_ == 0);
    ui::set_text(note_, !chosen ? plugin_->text("no_player") : presets ? "" : plugin_->text("no_presets"));

    // The two lines over the keys: the preset that plays, and what it plays and how loud.
    show(name_, chosen);
    show(sub_, chosen);
    if (chosen && name_) {
      const bool is_on = on();
      const bool starting = pending_ >= 0 || (want_on_ == 1 && !real_on());
      const int now = current();
      const char *title = !is_on ? plugin_->text("off") : now >= 0 ? label(now) : source_[0] ? source_ : plugin_->text("ready");
      ui::set_text(name_, title);
      std::string what = starting ? std::string(plugin_->text("starting"))
                         : !is_on ? std::string()
                         : playing() ? std::string(title_)
                                     : std::string(plugin_->text("paused"));
      if (volume_ >= 0 && is_on) {
        if (!what.empty()) what += "  ·  ";
        what += std::to_string(static_cast<int>(volume_ * 100.0f + 0.5f)) + " %";
      }
      ui::set_text(sub_, what);
    }

    const int now = current();
    for (int i = 0; i < shown_; ++i) {
      const int index = page_ * per_page_ + i;
      show(keys_[i].back, presets);
      char number[8];
      snprintf(number, sizeof(number), "%d", index + 1);
      ui::set_text(keys_[i].num, number);
      const bool set = sources_[index][0] != '\0';
      const char *name = set ? label(index) : plugin_->text("empty");
      ui::set_text(keys_[i].text, name);
      const int lines = keys_[i].lines_max > 1 && ui::text_width(name, Font::BODY_LARGE) > keys_[i].text_w ? 2 : 1;
      place_text(keys_[i], lines);
      paint_key(keys_[i], index == now, !set, tab_hue_for(index), lit_hue_);
    }
    for (int i = 0; i < controls_n_; ++i) {
      show(controls_[i].back, chosen);
      if (!has_controls_) continue;
      paint_key(controls_[i], i == 0 && on(), false, H_ACCENT, lit_hue_);
    }
    if (has_controls_) {
      ui::set_text(controls_[2].text, ui::icon(playing() ? ICON_PAUSE : ICON_PLAY));
      if (controls_n_ == 5) ui::set_text(controls_[4].text, page_ == 0 ? "7-12" : "1-6");
    }
  }

  StrPresets *plugin_;
  int width_ = 0, height_ = 0, shown_ = 0, found_ = 0, page_ = 0, per_page_ = PER_PAGE, controls_n_ = 5;
  bool all_ = false, has_head_ = false, has_controls_ = false, got_state_ = false;
  int tab_hue_ = H_ACCENT, lit_hue_ = H_ACCENT;
  // What was asked for and the player has not yet agreed to: a preset, and on (1) or off (0); -1 for nothing.
  int pending_ = -1, want_on_ = -1;
  uint32_t now_ = 0, pending_until_ = 0, kick_a_ = 0, kick_b_ = 0;
  float volume_ = -1.0f;
  char entity_[64] = "";
  char state_[24] = "";
  char source_[64] = "";
  char title_[64] = "";
  char sources_[PRESETS][64] = {};
  Key keys_[PRESETS], controls_[5];
  lv_obj_t *name_{}, *sub_{}, *note_{};
};

void StrPresets::setup() {
  add_tile("presets", [this]() { return new PresetsTile(this); });
}

}  // namespace esphome::str_presets

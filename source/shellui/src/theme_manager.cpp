/* Copyright (C) 2026 MaxHEN / LightningMods */
#include "theme_manager.hpp"

#include "ipc.hpp"
#include "ps5_settings_ui.hpp"
#include "toolbox_i18n.hpp"

#include <max_cjson.hpp>

#include <cerrno>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <memory>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace max::shellui::themes {
namespace {

constexpr const char *kStorePath = "/data/MaxHEN/ui_themes.json";
constexpr const char *kTempPath = "/data/MaxHEN/ui_themes.shellui.tmp";
constexpr size_t kMaxStoreBytes = 64 * 1024;

using JsonPtr = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

struct ThemeProfile {
  std::string id;
  std::string name;
  std::string accent;
  std::string text;
  std::string panel;
  std::string density;
};

struct ThemeCatalog {
  JsonPtr root{nullptr, &cJSON_Delete};
  std::vector<ThemeProfile> profiles;
  std::string selected = "cyan";
  bool writable = false;
};

const ThemeProfile kBuiltins[] = {
    {"cyan", "Cyber Cyan", "#38bdf8", "#eef2ff", "#101624", "comfortable"},
    {"ps5", "PS5 Cobalt", "#0099ff", "#f8fafc", "#0a142e", "comfortable"},
    {"crimson", "Crimson Neon", "#fb7185", "#fff1f2", "#200e18", "comfortable"},
    {"emerald", "Emerald", "#34d399", "#ecfdf5", "#0c1e18", "comfortable"},
    {"amber", "Sunset Amber", "#fbbf24", "#fffbeb", "#20160a", "comfortable"},
    {"violet", "Royal Violet", "#c084fc", "#faf5ff", "#18102a", "comfortable"},
    {"light", "Light Frost", "#0284c7", "#0f172a", "#ffffff", "comfortable"},
};

bool valid_custom_id(const char *id) {
  if (!id || std::strncmp(id, "custom-", 7) != 0)
    return false;
  const size_t length = std::strlen(id);
  if (length < 9 || length > 64)
    return false;
  for (size_t i = 7; i < length; ++i) {
    const unsigned char c = static_cast<unsigned char>(id[i]);
    const bool lower = c >= 'a' && c <= 'z';
    const bool upper = c >= 'A' && c <= 'Z';
    const bool digit = c >= '0' && c <= '9';
    if (!lower && !upper && !digit && c != '-')
      return false;
  }
  return true;
}

bool valid_color(const char *color) {
  if (!color || std::strlen(color) != 7 || color[0] != '#')
    return false;
  for (size_t i = 1; i < 7; ++i) {
    if (!std::isxdigit(static_cast<unsigned char>(color[i])))
      return false;
  }
  return true;
}

bool read_all(int fd, char *buffer, size_t size) {
  size_t offset = 0;
  while (offset < size) {
    const ssize_t count = ::read(fd, buffer + offset, size - offset);
    if (count < 0 && errno == EINTR)
      continue;
    if (count <= 0)
      return false;
    offset += static_cast<size_t>(count);
  }
  return true;
}

JsonPtr make_default_store() {
  JsonPtr root(cJSON_CreateObject(), &cJSON_Delete);
  if (!root)
    return root;
  if (!cJSON_AddArrayToObject(root.get(), "themes") ||
      !cJSON_AddStringToObject(root.get(), "selected", "cyan") ||
      !cJSON_AddStringToObject(root.get(), "density", "comfortable"))
    return JsonPtr(nullptr, &cJSON_Delete);
  return root;
}

ThemeCatalog load_catalog() {
  ThemeCatalog catalog;
  struct stat info {};
  if (::stat(kStorePath, &info) != 0) {
    if (errno == ENOENT) {
      catalog.root = make_default_store();
      catalog.writable = static_cast<bool>(catalog.root);
    }
  } else if (S_ISREG(info.st_mode) && info.st_size > 0 &&
             static_cast<uint64_t>(info.st_size) <= kMaxStoreBytes) {
    const int fd = ::open(kStorePath, O_RDONLY);
    if (fd >= 0) {
      std::string bytes(static_cast<size_t>(info.st_size), '\0');
      const bool read_ok = read_all(fd, bytes.data(), bytes.size());
      ::close(fd);
      if (read_ok) {
        cJSON *parsed = cJSON_Parse(bytes.c_str());
        if (cJSON_IsObject(parsed) &&
            cJSON_IsArray(cJSON_GetObjectItemCaseSensitive(parsed, "themes"))) {
          catalog.root.reset(parsed);
          catalog.writable = true;
        } else if (parsed) {
          cJSON_Delete(parsed);
        }
      }
    }
  }

  for (const auto &profile : kBuiltins)
    catalog.profiles.push_back(profile);

  if (!catalog.root)
    return catalog;

  const cJSON *themes =
      cJSON_GetObjectItemCaseSensitive(catalog.root.get(), "themes");
  const int count = cJSON_GetArraySize(themes);
  for (int i = 0; i < count && i < 12; ++i) {
    const cJSON *theme = cJSON_GetArrayItem(themes, i);
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(theme, "id");
    const cJSON *name = cJSON_GetObjectItemCaseSensitive(theme, "name");
    const cJSON *palette = cJSON_GetObjectItemCaseSensitive(theme, "palette");
    const cJSON *layout = cJSON_GetObjectItemCaseSensitive(theme, "layout");
    const cJSON *accent = cJSON_GetObjectItemCaseSensitive(palette, "accent");
    const cJSON *text = cJSON_GetObjectItemCaseSensitive(palette, "text");
    const cJSON *panel = cJSON_GetObjectItemCaseSensitive(palette, "panel");
    const cJSON *density = cJSON_GetObjectItemCaseSensitive(layout, "density");
    if (!cJSON_IsString(id) || !valid_custom_id(id->valuestring) ||
        !cJSON_IsString(name) || !name->valuestring ||
        !cJSON_IsString(accent) || !valid_color(accent->valuestring) ||
        !cJSON_IsString(text) || !valid_color(text->valuestring) ||
        !cJSON_IsString(panel) || !valid_color(panel->valuestring))
      continue;
    ThemeProfile profile{id->valuestring, name->valuestring, accent->valuestring,
                         text->valuestring, panel->valuestring, "comfortable"};
    if (cJSON_IsString(density) && density->valuestring &&
        (std::strcmp(density->valuestring, "compact") == 0 ||
         std::strcmp(density->valuestring, "spacious") == 0 ||
         std::strcmp(density->valuestring, "comfortable") == 0))
      profile.density = density->valuestring;
    catalog.profiles.push_back(std::move(profile));
  }

  const cJSON *selected =
      cJSON_GetObjectItemCaseSensitive(catalog.root.get(), "selected");
  if (cJSON_IsString(selected) && selected->valuestring) {
    for (const auto &profile : catalog.profiles) {
      if (profile.id == selected->valuestring) {
        catalog.selected = profile.id;
        break;
      }
    }
  }
  return catalog;
}

const ThemeProfile *find_profile(const ThemeCatalog &catalog,
                                 const std::string &id) {
  for (const auto &profile : catalog.profiles) {
    if (profile.id == id)
      return &profile;
  }
  return nullptr;
}

bool parse_rgb(const std::string &color, uint8_t *red, uint8_t *green,
               uint8_t *blue) {
  if (!red || !green || !blue || !valid_color(color.c_str()))
    return false;
  auto nibble = [](char c) -> unsigned {
    if (c >= '0' && c <= '9') return static_cast<unsigned>(c - '0');
    if (c >= 'a' && c <= 'f') return static_cast<unsigned>(c - 'a' + 10);
    return static_cast<unsigned>(c - 'A' + 10);
  };
  *red = static_cast<uint8_t>((nibble(color[1]) << 4) | nibble(color[2]));
  *green = static_cast<uint8_t>((nibble(color[3]) << 4) | nibble(color[4]));
  *blue = static_cast<uint8_t>((nibble(color[5]) << 4) | nibble(color[6]));
  return true;
}

bool write_all(int fd, const char *data, size_t size) {
  size_t offset = 0;
  while (offset < size) {
    const ssize_t count = ::write(fd, data + offset, size - offset);
    if (count < 0 && errno == EINTR)
      continue;
    if (count <= 0)
      return false;
    offset += static_cast<size_t>(count);
  }
  return true;
}

bool save_selected_profile(ThemeCatalog &catalog,
                           const ThemeProfile &profile) {
  if (!catalog.root || !catalog.writable)
    return false;
  cJSON_DeleteItemFromObjectCaseSensitive(catalog.root.get(), "selected");
  if (!cJSON_AddStringToObject(catalog.root.get(), "selected",
                               profile.id.c_str()))
    return false;
  if (profile.id.rfind("custom-", 0) == 0) {
    cJSON_DeleteItemFromObjectCaseSensitive(catalog.root.get(), "density");
    if (!cJSON_AddStringToObject(catalog.root.get(), "density",
                                 profile.density.c_str()))
      return false;
  }

  char *printed = cJSON_PrintUnformatted(catalog.root.get());
  if (!printed)
    return false;
  const std::string serialized(printed);
  cJSON_free(printed);

  (void)::mkdir("/data/MaxHEN", 0777);
  const int fd = ::open(kTempPath, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0)
    return false;
  bool ok = write_all(fd, serialized.data(), serialized.size());
  if (ok && ::fsync(fd) != 0)
    ok = false;
  if (::close(fd) != 0)
    ok = false;
  if (ok && ::rename(kTempPath, kStorePath) != 0)
    ok = false;
  if (!ok)
    (void)::unlink(kTempPath);
  return ok;
}

} // namespace

std::string current_profile_id() {
  return load_catalog().selected;
}

void generate_manager_xml(std::string &xml) {
  const ThemeCatalog catalog = load_catalog();
  ps5ui::Page page("id_theme_manager", "Beast HEN Theme Manager");
  page.label("id_theme_manager_scope",
             "Designprofile steuern die Beast-HEN-WebUI und das Performance-Overlay. Das originale PS5-Dashboard wird nicht umgestaltet.",
             ps5ui::Style::Center)
      .list("id_theme_profile", "Theme-Profil",
            [&catalog](ps5ui::ListBuilder &list) {
              for (const auto &profile : catalog.profiles) {
                const std::string item_id = "id_theme_choice_" + profile.id;
                list.item(item_id, profile.name, profile.id);
              }
            },
            "Wählt ein Profil und übernimmt dessen Farben für das HEN-Overlay",
            catalog.selected)
      .label("id_theme_manager_custom_hint",
             "Eigene Profile in der Beast-HEN-WebUI unter Themes & UI erstellen. Danach hier erneut öffnen.",
             ps5ui::Style::Center);
  xml = page.build();
}

OnPressResult apply_profile(OnPressContext &ctx) {
  if (ctx.id != "id_theme_profile")
    return OnPressResult::NotMine;
  ctx.dirty = false;
  ThemeCatalog catalog = load_catalog();
  const ThemeProfile *profile = find_profile(catalog, ctx.value);
  if (!profile)
    return OnPressResult::Consumed;
  uint8_t label_r = 0, label_g = 0, label_b = 0;
  uint8_t value_r = 0, value_g = 0, value_b = 0;
  uint8_t bg_r = 0, bg_g = 0, bg_b = 0;
  if (!parse_rgb(profile->accent, &label_r, &label_g, &label_b) ||
      !parse_rgb(profile->text, &value_r, &value_g, &value_b) ||
      !parse_rgb(profile->panel, &bg_r, &bg_g, &bg_b))
    return OnPressResult::Consumed;

  ctx.pending.overlay_label_r = label_r;
  ctx.pending.overlay_label_g = label_g;
  ctx.pending.overlay_label_b = label_b;
  ctx.pending.overlay_value_r = value_r;
  ctx.pending.overlay_value_g = value_g;
  ctx.pending.overlay_value_b = value_b;
  ctx.pending.overlay_bg_r = bg_r;
  ctx.pending.overlay_bg_g = bg_g;
  ctx.pending.overlay_bg_b = bg_b;
  ctx.pending.overlay_bg_a = 220;
  ctx.pending.overlay_background = true;
  ctx.rebuild_overlay = true;

  if (!settings_commit(ctx.baseline, ctx.pending)) {
    ctx.rebuild_overlay = false;
    notify("Beast HEN could not save the selected theme");
    return OnPressResult::Consumed;
  }
  if (!save_selected_profile(catalog, *profile))
    notify("Theme applied to the overlay; profile selection could not be synced");
  return OnPressResult::Consumed;
}

} // namespace max::shellui::themes

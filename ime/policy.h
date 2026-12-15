// Fail closed on missing, malformed or oversized configuration.
// Use exact Fcitx app IDs and byte lengths, never C-string prefixes.
#pragma once
#include <array>
#include <fstream>
#include <json-c/json.h>
#include <memory>
#include <string>
#include <string_view>
struct Policy {
  bool allowed = false, sound = false;
  static Policy read(const std::string &program) {
    const char *base = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    if ((!base || !*base) && !home)
      return {};
    const std::string dir =
        base && *base ? base : std::string(home) + "/.config";
    std::ifstream file(dir + "/omarchy/autopilot.json");
    std::array<char, 16385> data{};
    if (!file || file.read(data.data(), 16384) || !file.eof())
      return {};
    std::unique_ptr<json_tokener, decltype(&json_tokener_free)> tok(
        json_tokener_new(), json_tokener_free);
    if (!tok || std::string_view(data.data(), file.gcount()).find('\0') !=
                    std::string_view::npos)
      return {};
    json_tokener_set_flags(tok.get(),
                           JSON_TOKENER_STRICT | JSON_TOKENER_VALIDATE_UTF8);
    std::unique_ptr<json_object, decltype(&json_object_put)> doc(
        json_tokener_parse_ex(tok.get(), data.data(), file.gcount()),
        json_object_put);
    if (!doc || !json_object_is_type(doc.get(), json_type_object))
      return {};
    auto scope = json_object_object_get(doc.get(), "scope");
    if (!json_object_is_type(scope, json_type_string))
      return {};
    auto audio = json_object_object_get(doc.get(), "sound");
    const bool sound = json_object_is_type(audio, json_type_boolean) &&
                       json_object_get_boolean(audio);
    const std::string_view mode(json_object_get_string(scope),
                                json_object_get_string_len(scope));
    if (mode == "system")
      return {true, sound};
    auto list = json_object_object_get(doc.get(), "apps");
    if (mode != "apps" || program.empty() ||
        !json_object_is_type(list, json_type_array) ||
        json_object_array_length(list) > 64)
      return {};
    for (size_t i = 0; i < json_object_array_length(list); i++) {
      auto item = json_object_array_get_idx(list, i);
      if (json_object_is_type(item, json_type_string) &&
          program == std::string_view(json_object_get_string(item),
                                      json_object_get_string_len(item)))
        return {true, sound};
    }
    return {};
  }
};

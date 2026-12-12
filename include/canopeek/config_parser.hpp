#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <toml++/toml.hpp>

using namespace std;
namespace fs = filesystem;

/**
- @brief Manages loading, generating, and querying TOML configuration files.
 */
class ConfigParser {
private:
  string _app_name;
  fs::path _config_path;
  toml::table _data;

  /**
- @brief Creates parent directories and writes the default config.toml file.
   *
- @throws std::runtime_error If directory creation or file writing fails.
   */
  void create_default_config() const;

  /**
- @brief Resolves the target config file path using XDG_CONFIG_HOME, HOME, or
passwd.
   *
- @return Full filesystem path to the application's config.toml.
- @throws std::runtime_error If the user home directory cannot be resolved.
   */
  fs::path get_config_file_path() const;

  /**
- @brief Parses the TOML file at _config_path into _data.
   *
- @return True if parsing succeeds, false on TOML parse error.
   */
  bool load();

public:
  /**
- @brief Constructs a ConfigParser, generating a default config if none exists.
   *
- @param[in] app_name Application directory name under the config root.
   */
  explicit ConfigParser(const string &app_name);

  /**
- @brief Retrieves a typed configuration value by dot-separated key path.
   *
- @tparam T Expected return type.
- @param[in] key_path Dot-separated TOML key path (e.g., "general.editor").
- @param[in] fallback Default value returned if the key is missing or
mismatched.
- @return The parsed value or @p fallback.
   */
  template <typename T> T get(std::string_view key_path, T fallback) const {
    return _data.at_path(key_path).value_or(std::move(fallback));
  }
};

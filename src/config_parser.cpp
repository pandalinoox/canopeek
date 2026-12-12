#include "canopeek/config_parser.hpp"
#include "canopeek/constants.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <pwd.h>
#include <stdexcept>
#include <system_error>
#include <unistd.h>

namespace {
toml::value<int64_t> hex_color(uint32_t color) {
  return toml::value<int64_t>{static_cast<int64_t>(color),
                              toml::value_flags::format_as_hexadecimal};
}
} // namespace

fs::path ConfigParser::get_config_file_path() const {
  fs::path base_dir;
  const char *xdg_config = getenv("XDG_CONFIG_HOME");
  const char *home = getenv("HOME");
  struct passwd *pwid = getpwuid(getuid());
  if (xdg_config != nullptr && *xdg_config != '\0') {
    base_dir = xdg_config;
  } else if (home != nullptr && *home != '\0') {
    base_dir = fs::path(home) / ".config";
  } else if (pwid != nullptr && pwid->pw_dir != nullptr) {
    base_dir = fs::path(pwid->pw_dir) / ".config";
  } else {
    throw runtime_error("Unable to resolve Linux user home directory.");
  }

  return base_dir / _app_name / "config.toml";
}

void ConfigParser::create_default_config() const {
  error_code erc;
  fs::create_directories(_config_path.parent_path(), erc);
  if (erc) {
    throw runtime_error("Failed to create config directory: " + erc.message());
  }

  toml::table default_tbl{
      {
          "general",
          toml::table{
              {"editor", DefaultFileConfig::EDITOR},
              {"include_path", DefaultFileConfig::INCLUDE_PATH},
              {"src_path", DefaultFileConfig::SRC_PATH},
              {"tests_path", DefaultFileConfig::TESTS_PATH},
              {"tests_prefix", DefaultFileConfig::TESTS_PREFIX},
              {"tests_suffix", DefaultFileConfig::TESTS_SUFFIX},
          },
      },
      {
          "colors",
          toml::table{
              {"transparent", true},
              {"background", hex_color(DraculaColors::BACKGROUND)},
              {"current_line", hex_color(DraculaColors::CURRENT_LINE)},
              {"visual", hex_color(DraculaColors::VISUAL)},
              {"foreground", hex_color(DraculaColors::FOREGROUND)},
              {"comment", hex_color(DraculaColors::COMMENT)},
              {"ink", hex_color(DraculaColors::BACKGROUND)},
              {"cyan", hex_color(DraculaColors::CYAN)},
              {"green", hex_color(DraculaColors::GREEN)},
              {"orange", hex_color(DraculaColors::ORANGE)},
              {"pink", hex_color(DraculaColors::PINK)},
              {"purple", hex_color(DraculaColors::PURPLE)},
              {"red", hex_color(DraculaColors::RED)},
              {"yellow", hex_color(DraculaColors::YELLOW)},
          },
      },

  };
  ofstream out(_config_path);
  if (!out) {
    throw std::runtime_error("Failed to write default config to: " +
                             _config_path.string());
  }

  out << default_tbl << '\n';
  out.close();
}

bool ConfigParser::load() {
  try {
    _data = toml::parse_file(_config_path.string());
    return true;
  } catch (const toml::parse_error &err) {
    std::cerr << "TOML parse error in " << _config_path << ":\n"
              << err.description() << " (Line " << err.source().begin.line
              << ")\n";
    return false;
  }
}

ConfigParser::ConfigParser(const std::string &app_name)
    : _app_name(app_name), _config_path(get_config_file_path()) {
  if (!std::filesystem::exists(_config_path)) {
    create_default_config();
  }
  load();
}

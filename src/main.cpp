#include "canopeek/canopeek.hpp"
#include "canopeek/config_parser.hpp"
#include "canopeek/constants.hpp"
#include "canopeek/file_manager.hpp"

#include <cstdint>
#include <string>

using namespace std;

void get_file_config(const ConfigParser &cpr, file_manager_config_t &cfg) {
  cfg.editor = cpr.get<string>("general.editor", DefaultFileConfig::EDITOR);
  cfg.include_path = cpr.get<string>("general.include_path",
                                     string(DefaultFileConfig::INCLUDE_PATH));
  cfg.src_path =
      cpr.get<string>("general.src_path", DefaultFileConfig::SRC_PATH);
  cfg.tests_path =
      cpr.get<string>("general.tests_path", DefaultFileConfig::TESTS_PATH);
  cfg.tests_prefix =
      cpr.get<string>("general.tests_prefix", DefaultFileConfig::TESTS_PREFIX);
  cfg.tests_suffix =
      cpr.get<string>("general.tests_suffix", DefaultFileConfig::TESTS_SUFFIX);
}

theme_t get_theme_config(const ConfigParser &cpr) {
  const bool transparent = cpr.get<bool>("colors.transparent", true);
  theme_t theme = theme_t::dracula(transparent);

  if (!transparent) {
    theme.background = extract_color(
        cpr.get<uint32_t>("colors.background", DraculaColors::BACKGROUND));
  }

  theme.curline = extract_color(
      cpr.get<uint32_t>("colors.current_line", DraculaColors::CURRENT_LINE));
  theme.visual =
      extract_color(cpr.get<uint32_t>("colors.visual", DraculaColors::VISUAL));
  theme.foreground = extract_color(
      cpr.get<uint32_t>("colors.foreground", DraculaColors::FOREGROUND));
  theme.comment = extract_color(
      cpr.get<uint32_t>("colors.comment", DraculaColors::COMMENT));
  theme.ink =
      extract_color(cpr.get<uint32_t>("colors.ink", DraculaColors::BACKGROUND));
  theme.cyan =
      extract_color(cpr.get<uint32_t>("colors.cyan", DraculaColors::CYAN));
  theme.green =
      extract_color(cpr.get<uint32_t>("colors.green", DraculaColors::GREEN));
  theme.orange =
      extract_color(cpr.get<uint32_t>("colors.orange", DraculaColors::ORANGE));
  theme.pink =
      extract_color(cpr.get<uint32_t>("colors.pink", DraculaColors::PINK));
  theme.purple =
      extract_color(cpr.get<uint32_t>("colors.purple", DraculaColors::PURPLE));
  theme.red =
      extract_color(cpr.get<uint32_t>("colors.red", DraculaColors::RED));
  theme.yellow =
      extract_color(cpr.get<uint32_t>("colors.yellow", DraculaColors::YELLOW));

  return theme;
}

int main() {
  ConfigParser cpr(CanopeekConstants::app_name);

  file_manager_config_t cfg;
  get_file_config(cpr, cfg);

  theme_t theme = get_theme_config(cpr);

  FileManager fmg(cfg);
  Canopeek app(fmg, cfg, theme);
  app.run();
  return 0;
}

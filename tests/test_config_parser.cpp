#include "canopeek/config_parser.hpp"
#include <criterion/criterion.h>
#include <filesystem>

using namespace std;
namespace fs = filesystem;

static fs::path temp_dir;

static void setup(void) {
  temp_dir = fs::temp_directory_path() / "canopeek_test_cfg";
  fs::remove_all(temp_dir);
  setenv("XDG_CONFIG_HOME", temp_dir.c_str(), 1);
}

static void teardown(void) {
  unsetenv("XDG_CONFIG_HOME");
  fs::remove_all(temp_dir);
}

TestSuite(config_parser, .init = setup, .fini = teardown);

Test(config_parser, creates_default_and_reads_values) {
  ConfigParser cfg("canopeek");

  cr_assert(fs::exists(temp_dir / "canopeek" / "config.toml"));
  cr_assert_eq(cfg.get<bool>("colors.transparent", false), true);

  string missing = cfg.get<string>("missing.key", "fallback");
  cr_assert_str_eq(missing.c_str(), "fallback");
}

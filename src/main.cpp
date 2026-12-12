#include "canopeek/canopeek.hpp"
#include "canopeek/file_manager.hpp"

int main() {
  file_manager_config_t cfg;
  cfg.editor = "vim";
  cfg.tests_prefix = "test_";
  FileManager fmg(cfg);
  Canopeek app(fmg, cfg);
  app.run();
  return 0;
}

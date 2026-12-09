#include "canopeek/canopeek.hpp"
#include "canopeek/file_manager.hpp"

int main() {
  FileManager file_manager("~/code/myproj/src");
  Canopeek app(file_manager);
  app.run();
  return 0;
}

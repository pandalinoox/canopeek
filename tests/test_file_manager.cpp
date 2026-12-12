#include "canopeek/file_manager.hpp"
#include <criterion/criterion.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>
#include <vector>

namespace {

constexpr size_t k_zro = 0U;
constexpr size_t k_one = 1U;
constexpr size_t k_two = 2U;
constexpr int k_slt = 100000;

struct tmp_env {
  fs::path old;
  fs::path dir;

  tmp_env() {
    old = fs::current_path();
    static size_t seq = k_zro;
    auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    dir = fs::temp_directory_path() /
          ("cpk_" + std::to_string(::getpid()) + "_" + std::to_string(now) +
           "_" + std::to_string(++seq));
    fs::create_directories(dir);
    fs::current_path(dir);
  }

  ~tmp_env() {
    std::error_code erc;
    fs::current_path(old, erc);
    fs::remove_all(dir, erc);
  }
};

file_manager_config_t mk_cfg() {
  file_manager_config_t cfg;
  cfg.editor = "vim";
  cfg.include_path = "include";
  cfg.tests_path = "tests";
  cfg.src_path = "src";
  cfg.tests_prefix = "test_";
  cfg.tests_suffix = "_spec";
  return cfg;
}

void tch(const fs::path &pth) {
  fs::create_directories(pth.parent_path());
  std::ofstream ofs(pth);
  ofs << "int fnc(){return 0;}\n";
}

} // namespace

Test(fmg_suite, crt_and_lst) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  FileManager fmg(cfg);

  cr_assert(fmg.create_entry("sub/"));
  cr_assert(fmg.create_entry("alp.cpp"));
  cr_assert_eq(fmg.get_entries().size(), k_two);
  cr_assert_eq(fmg.get_entries()[k_zro].name, "sub");
  cr_assert(fmg.get_entries()[k_zro].is_dir);
  cr_assert_eq(fmg.get_entries()[k_one].name, "alp.cpp");
}

Test(fmg_suite, rnm_and_rem) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  FileManager fmg(cfg);

  cr_assert(fmg.create_entry("old.txt"));
  cr_assert(fmg.rename_entry(k_zro, "new.txt"));
  cr_assert_eq(fmg.get_entries()[k_zro].name, "new.txt");
  cr_assert(fmg.remove_entry(k_zro));
  cr_assert_eq(fmg.get_entries().size(), k_zro);
}

Test(fmg_suite, dir_nav) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  FileManager fmg(cfg);

  cr_assert(fmg.create_entry("fld/"));
  cr_assert(fmg.enter_directory(k_zro));
  cr_assert_eq(fmg.get_entries().size(), k_zro);
  cr_assert(fmg.go_parent());
  cr_assert_eq(fmg.get_entries().size(), k_one);
  cr_assert_eq(fmg.get_entries()[k_zro].name, "fld");
}

Test(fmg_suite, clp_pst) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  FileManager fmg(cfg);

  cr_assert(fmg.create_entry("src.txt"));
  cr_assert(fmg.create_entry("dst/"));
  cr_assert(fmg.copy_entries(k_one));
  cr_assert(fmg.enter_directory(k_zro));
  cr_assert(fmg.paste_entries());
  cr_assert_eq(fmg.get_entries().size(), k_one);
  cr_assert_eq(fmg.get_entries()[k_zro].name, "src.txt");
}

Test(fmg_suite, prm_chg) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  FileManager fmg(cfg);

  cr_assert(fmg.create_entry("prm.txt"));
  std::vector<size_t> idx = {k_zro};
  cr_assert(fmg.change_modification(idx, fs::perms::owner_read));
  cr_assert_eq(
      ChModHandler::mode_octal(static_cast<int>(fmg.get_entries()[k_zro].mode)),
      std::string("400"));
}

Test(fmg_suite, rel_fil) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  std::string pnm = env.dir.filename().string();
  tch(env.dir / "src" / "mod.cpp");
  tch(env.dir / "include" / pnm / "mod.hpp");

  FileManager fmg(cfg);
  cr_assert(fmg.enter_directory(k_one));
  related_t rel = fmg.get_related_files(k_zro);
  cr_assert_eq(rel.files.size(), k_one + k_two);
  cr_assert_eq(rel.missing.size(), k_one);

  size_t crt = fmg.create_related_files(k_zro);
  cr_assert_eq(crt, k_one);
  cr_assert(fs::exists(env.dir / "tests" / "test_mod_spec.cpp"));
}

Test(fmg_suite, bad_idx) {
  tmp_env env;
  file_manager_config_t cfg = mk_cfg();
  FileManager fmg(cfg);

  size_t bad = static_cast<size_t>(k_slt);
  cr_assert_not(fmg.rename_entry(bad, "x.txt"));
  cr_assert_not(fmg.remove_entry(bad));
  cr_assert_not(fmg.enter_directory(bad));
  cr_assert_not(fmg.last_error().empty());
}

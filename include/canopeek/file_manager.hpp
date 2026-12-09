#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

using namespace std;

struct file_manager_config_t {
  string editor = "nvim";

  string include_path = "include";
  string tests_path = "tests";
  string src_path = "src";

  string tests_prefix;
  string tests_suffix = "_test";
};

struct file_entry_t {
  string name;
  bool is_dir = false;
  int mode;
  std::uintmax_t size = 0;
  string owner = "user";
  string group = "staff";
  string mtime = "2026-12-08 18:07";
  std::size_t items = 0;
};

struct symbol_t {
  string kind;
  string name;
  std::size_t line;
  std::size_t depth;
};

struct related_file_t {
  string role;
  string name;
  bool exists;
  bool current;
};

struct related_t {
  vector<related_file_t> files;
  vector<string> missing;
};

string perm_string(int mode, bool is_dir);
string mode_octal(int mode);

class FileManager {
private:
  string _current_directory;
  vector<file_entry_t> _entries;
  file_manager_config_t _cfg;
  string _last_error;

  map<string, vector<file_entry_t>> _vfs;
  void seed();
  vector<file_entry_t>::iterator find_entry(const string &dir,
                                            const string &name);
  bool has_name(const string &dir, const string &name);
  void copy_subtree(const string &from, const string &dest);
  void erase_subtree(const string &from);

  bool valid(int idx) const;
  bool real(int idx) const;
  bool fail(const string &msg);

public:
  FileManager(string current_directory, file_manager_config_t cfg = {});

  void scan();

  bool enter_directory(int entries_idx);
  bool go_parent();

  bool create(string file_name);
  bool rename(int entries_idx, string new_name);
  bool copy(int entries_idx, string dest_path);
  bool move(int entries_idx, string dest_path);
  bool remove(int entries_idx);
  bool paste(const string &src_path, bool cut);

  bool chmod(int entries_idx, string spec);
  bool open_in_editor(int entries_idx, std::size_t line, const string &editor);

  string get_current_directory() const;
  string get_path(int entries_idx) const;
  const vector<file_entry_t> &entries() const;
  int index_of(const string &name) const;
  related_t get_related_files(int entries_idx);
  int create_related_files(int entries_idx);
  vector<symbol_t> get_symbols(int entries_idx);

  bool is_file(int idx);

  const string &last_error() const;
};

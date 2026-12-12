#include "canopeek/file_manager.hpp"
#include "canopeek/constants.hpp"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <format>
#include <fstream>
#include <grp.h>
#include <pwd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace CanopeekConstants;

namespace ChModHandler {
string mode_octal(int mode) {
  unsigned int val = static_cast<unsigned int>(mode) & k_oct_msk;
  unsigned int d_0 = (val >> (k_oct_shf * 2U)) & k_oct_dig;
  unsigned int d_1 = (val >> k_oct_shf) & k_oct_dig;
  unsigned int d_2 = val & k_oct_dig;
  string out;
  out.push_back(static_cast<char>('0' + d_0));
  out.push_back(static_cast<char>('0' + d_1));
  out.push_back(static_cast<char>('0' + d_2));
  return out;
}

string perm_string(int mode, bool is_dir) {
  unsigned int val = static_cast<unsigned int>(mode);
  string out;
  out.push_back(is_dir ? 'd' : '-');
  for (size_t idx = 0U; idx < k_prm_cnt; ++idx) {
    bool set = (val & k_bits[idx]) != 0U;
    out.push_back(set ? k_rwx[idx % k_rwx_len] : '-');
  }
  return out;
}
} // namespace ChModHandler

namespace StringHandler {
string trim_ws(string str) {
  auto is_ws = [](char chr) { return std::isspace(chr) != 0; };
  const auto first = std::find_if_not(str.begin(), str.end(), is_ws);
  if (first == str.end()) {
    return {};
  }
  const auto last = std::find_if_not(str.rbegin(), str.rend(), is_ws).base();
  return string(first, last);
}
bool is_valid_name(const string &name) {
  if (name.empty() || name == "." || name == "..") {
    return false;
  }
  const int valid_ascii_range = 0x20;
  bool not_valid = any_of(name.begin(), name.end(), [](char chr) {
    return chr == '/' || chr == '\\' || chr == '\0' || chr < valid_ascii_range;
  });
  return !not_valid;
}
string lower_str(string str) {
  for (char &chr : str) {
    chr = static_cast<char>(tolower(chr));
  }
  return str;
}
} // namespace StringHandler

bool FileManager::is_valid_idx(size_t entries_idx) {
  return entries_idx < _entries.size();
}

bool FileManager::on_operation_fail(const string &msg) {
  _last_error = msg;
  return false;
}

string FileManager::get_mtime(const fs::path &curr_path) {
  error_code erc;
  fs::file_time_type mtime = fs::last_write_time(curr_path, erc);
  if (erc) {
    return "";
  }
  auto sctp = chrono::clock_cast<chrono::system_clock>(mtime);
  return format("{:%Y-%m-%d %H:%M:%S}", sctp);
}

size_t
FileManager::get_directory_items_size(const fs::directory_entry &dir_entry) {
  error_code erc;
  const fs::directory_iterator dit = fs::directory_iterator(dir_entry, erc);
  if (erc) {
    return 0;
  }
  size_t res = 0;
  for (fs::directory_iterator itr = fs::begin(dit); itr != fs::end(dit);
       itr.increment(erc)) {
    if (erc) {
      continue;
    }
    res++;
  }
  return res;
}

file_entry_t FileManager::make_entry(const fs::directory_entry &dir_entry) {
  file_entry_t entry;
  error_code erc;

  const fs::path &curr_path = dir_entry.path();

  entry._path = curr_path;
  entry.name = curr_path.filename().string();

  entry.is_dir = dir_entry.is_directory(erc);

  fs::perms prms = dir_entry.status(erc).permissions();
  entry.mode = erc ? 0U : static_cast<unsigned int>(prms);

  struct stat info{};
  if (lstat(curr_path.c_str(), &info) == 0) {
    struct passwd *pwid = getpwuid(info.st_uid);
    struct group *grpid = getgrgid(info.st_gid);
    entry.owner = (pwid != nullptr && pwid->pw_name != nullptr)
                      ? pwid->pw_name
                      : to_string(info.st_uid);
    entry.group = (grpid != nullptr && grpid->gr_name != nullptr)
                      ? grpid->gr_name
                      : to_string(info.st_gid);
  } else {
    entry.owner = "?";
    entry.group = "?";
  }

  if (!erc && dir_entry.is_regular_file(erc)) {
    error_code szerc;
    size_t fsz = dir_entry.file_size(szerc);
    entry.size = szerc ? 0U : fsz;
  } else {
    entry.size = 0U;
  }

  entry.mtime = get_mtime(curr_path);
  entry.items =
      dir_entry.is_directory() ? get_directory_items_size(dir_entry) : 0U;

  return entry;
}

void FileManager::sort_entries() {
  sort(_entries.begin(), _entries.end(),
       [](file_entry_t const &entry_a, file_entry_t const &entry_b) {
         if (entry_a.is_dir != entry_b.is_dir) {
           return entry_a.is_dir;
         }
         return entry_a.name < entry_b.name;
       });
}

fs::path FileManager::get_destination(const fs::path &_path) const {
  return _current_directory / _path.filename();
}

bool FileManager::create_dir(string name) {
  error_code erc;
  name = StringHandler::trim_ws(name);
  if (name.empty()) {
    return on_operation_fail("Empty directory name!");
  }
  name.pop_back();
  if (!StringHandler::is_valid_name(name)) {
    return on_operation_fail("Invalid directory name!");
  }
  fs::path dir_path = _current_directory / name;
  if (fs::is_directory(dir_path, erc)) {
    if (erc) {
      return on_operation_fail(erc.message());
    }
    return on_operation_fail("Directory already exists!");
  }
  fs::create_directory(dir_path, erc);
  if (erc) {
    return on_operation_fail(erc.message());
  }
  scan();
  return true;
}

bool FileManager::copy_entry(const fs::path &src, fs::path &dest) {
  error_code erc;
  fs::copy(src, dest,
           fs::copy_options::overwrite_existing | fs::copy_options::recursive,
           erc);
  return erc ? on_operation_fail(erc.message()) : true;
}

bool FileManager::move_entry(const fs::path &src, fs::path &dest) {
  error_code erc;
  fs::rename(src, dest, erc);
  return erc ? on_operation_fail(erc.message()) : true;
}

bool FileManager::paste_entry(const fs::path &src, bool cut) {
  fs::path dest = get_destination(src);
  error_code erc;
  if (fs::exists(dest, erc)) {
    if (erc) {
      return on_operation_fail(erc.message());
    }
    if (fs::equivalent(src, dest, erc)) {
      return true;
    }
    if (erc) {
      return on_operation_fail(erc.message());
    }
  } else if (erc) {
    return on_operation_fail(erc.message());
  }

  return cut ? move_entry(src, dest) : copy_entry(src, dest);
}

FileManager::FileManager(file_manager_config_t &cfg) {
  _cfg = cfg;
  _current_directory = fs::current_path();
  scan();
};

void FileManager::scan() {
  _entries.clear();
  error_code erc;
  fs::directory_iterator dit = fs::directory_iterator(_current_directory, erc);
  if (erc) {
    return;
  }
  for (fs::directory_iterator entry_it = fs::begin(dit);
       entry_it != fs::end(dit); entry_it.increment(erc)) {
    if (erc) {
      continue;
    }
    _entries.push_back(make_entry(*entry_it));
  }
  sort_entries();
}

bool FileManager::enter_directory(size_t entries_idx) {
  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid entry.");
  }
  if (!_entries[entries_idx].is_dir) {
    return on_operation_fail("Not a directory.");
  }
  _current_directory = _entries[entries_idx]._path;
  scan();
  return true;
}

bool FileManager::go_parent() {
  if (!_current_directory.has_parent_path()) {
    return on_operation_fail("Already at root.");
  }
  _current_directory = _current_directory.parent_path();
  scan();
  return true;
}

bool FileManager::create_entry(string name) {
  error_code erc;
  name = StringHandler::trim_ws(name);
  if (name.empty()) {
    return on_operation_fail("Empty name");
  }
  bool is_dir = name.back() == '/';
  if (is_dir) {
    return create_dir(name);
  }
  if (!StringHandler::is_valid_name(name)) {
    return on_operation_fail("Invalid name!");
  }
  fs::path new_path = _current_directory / name;
  bool exists = fs::exists(new_path, erc);
  if (erc) {
    return on_operation_fail(erc.message());
  }
  if (exists) {
    return on_operation_fail("File with same name exists!");
  }
  if (!ofstream{new_path}) {
    return on_operation_fail("Couldn't create file");
  }
  scan();
  return true;
}

bool FileManager::rename_entry(size_t entries_idx, string new_name) {
  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid entry");
  }
  error_code erc;
  new_name = StringHandler::trim_ws(new_name);
  if (new_name.empty()) {
    return on_operation_fail("Empty new name");
  }
  if (!StringHandler::is_valid_name(new_name)) {
    return on_operation_fail("Invalid new name");
  }
  fs::path new_path = _current_directory / new_name;
  bool exists = fs::exists(new_path, erc);
  if (erc) {
    return on_operation_fail(erc.message());
  }
  if (exists) {
    return on_operation_fail("File with same name exists!");
  }
  fs::rename(_entries[entries_idx]._path, new_path, erc);
  if (erc) {
    return on_operation_fail(erc.message());
  }
  scan();
  return true;
}

bool FileManager::remove_entry(size_t entries_idx) {
  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid entry");
  }
  error_code erc;
  fs::path curr_path = _entries[entries_idx]._path;
  bool is_dir = _entries[entries_idx].is_dir;
  if (is_dir) {
    fs::remove_all(curr_path, erc);
  } else {
    fs::remove(_entries[entries_idx]._path, erc);
  }
  if (erc) {
    return on_operation_fail(erc.message());
  }
  scan();
  return true;
}

bool FileManager::copy_entries(size_t entries_idx) {
  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid entry");
  }
  fs::path key = _entries[entries_idx]._path;
  _clipboard[key] = false;
  return true;
}

bool FileManager::move_entries(size_t entries_idx) {
  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid entry");
  }
  fs::path key = _entries[entries_idx]._path;
  _clipboard[key] = true;
  return true;
}

bool FileManager::paste_entries() {
  if (_clipboard.empty()) {
    return true;
  }
  bool success = true;
  for (const auto &[_path, cut] : _clipboard) {
    if (!paste_entry(_path, cut)) {
      success = false;
    }
  }
  _clipboard.clear();
  scan();
  return success;
}

bool FileManager::change_modification(const vector<size_t> &indices,
                                      fs::perms permission) {
  error_code erc;
  vector<fs::path> paths;

  bool success = true;
  for (size_t index : indices) {
    if (!is_valid_idx(index)) {
      return on_operation_fail("Invalid entry");
    }
    paths.push_back(_entries[index]._path);
  }

  for (const fs::path &_path : paths) {
    erc.clear();
    fs::permissions(_path, permission, fs::perm_options::replace, erc);
    if (erc) {
      success = false;
      on_operation_fail(erc.message());
    }
  }

  scan();
  return success;
}

const vector<file_entry_t> &FileManager::get_entries() const {
  return _entries;
}

const fs::path &FileManager::current_directory() const {
  return _current_directory;
}

const string &FileManager::last_error() const { return _last_error; }

bool FileManager::open_in_editor(const open_editor_arg_t &args) {
  size_t entries_idx = args.entries_idx;
  size_t line = args.line;

  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid entry.");
  }
  if (_entries[entries_idx].is_dir) {
    return on_operation_fail("Cannot open directory in editor.");
  }

  string cmd = _cfg.editor.empty() ? string("vim") : _cfg.editor;
  string path_str = _entries[entries_idx]._path.string();
  string open_line = "+" + to_string(line > k_zero ? line : k_one);

  pid_t pid = fork();
  if (pid < static_cast<pid_t>(k_zero)) {
    return on_operation_fail("Failed to fork editor.");
  }

  if (pid == static_cast<pid_t>(k_zero)) {
    char *c_0 = cmd.data();
    char *c_1 = open_line.data();
    char *c_2 = path_str.data();
    char *ags[k_four] = {c_0, c_1, c_2, nullptr};
    execvp(c_0, ags);
    _exit(EXIT_FAILURE);
  }

  int status = k_ok_ext;
  if (waitpid(pid, &status, k_ok_ext) < static_cast<pid_t>(k_zero)) {
    return on_operation_fail("Failed while waiting for editor.");
  }
  if (!WIFEXITED(status) || WEXITSTATUS(status) != k_ok_ext) {
    return on_operation_fail("Editor exited with non-zero status.");
  }

  scan();
  return true;
}

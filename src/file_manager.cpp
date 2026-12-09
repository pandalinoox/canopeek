// NOLINTBEGIN
#include "canopeek/file_manager.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <spawn.h>
#include <sys/wait.h>

extern char **environ;

namespace {
using std::uintmax_t;

vector<string> split(const string &str, char div) {
  vector<string> out;
  string cur;
  for (char chr : str) {
    if (chr == div) {
      out.push_back(cur);
      cur.clear();
    } else {
      cur += chr;
    }
  }
  out.push_back(cur);
  return out;
}

string lower(string str) {
  for (auto &chr : str) {
    chr = (char)tolower((unsigned char)chr);
  }
  return str;
}

bool ends_with(const string &str, const string &suf) {
  return str.size() >= suf.size() &&
         str.compare(str.size() - suf.size(), suf.size(), suf) == 0;
}

bool starts_with(const string &str, const string &pre) {
  return str.size() >= pre.size() && str.compare(0, pre.size(), pre) == 0;
}

string join_path(const string &dir, const string &name) {
  return dir + "/" + name;
}

string resolve_path(const string &base, const string &pth) {
  string full;
  if (!pth.empty() && pth[0] == '~') {
    full = pth;
  } else if (!pth.empty() && pth[0] == '/') {
    full = "~" + pth;
  } else {
    full = base + "/" + pth;
  }

  vector<string> parts;
  for (const string &seg : split(full, '/')) {
    if (seg.empty() || seg == ".") {
      continue;
    }
    if (seg == "..") {
      if (parts.size() > 1) {
        parts.pop_back();
      }
      continue;
    }
    parts.push_back(seg);
  }
  string out;
  for (size_t i = 0; i < parts.size(); ++i) {
    if (i != 0U) {
      out += '/';
    }
    out += parts[i];
  }
  return out;
}

bool is_header_ext(const string &ext) {
  return ext == ".h" || ext == ".hpp" || ext == ".hh";
}
bool is_source_ext(const string &ext) {
  return ext == ".cpp" || ext == ".cc" || ext == ".cxx";
}

file_entry_t make_entry(const string &name, bool dir, int mode, uintmax_t size,
                        const string &mtime) {
  file_entry_t entry;
  entry.name = name;
  entry.is_dir = dir;
  entry.mode = mode;
  entry.size = size;
  entry.mtime = mtime;
  return entry;
}

} // namespace

string perm_string(int mode, bool is_dir) {
  string str(1, is_dir ? 'd' : '-');
  const char *rwx = "rwx";
  for (int i = 8; i >= 0; --i)
    str += (mode & (1 << i)) ? rwx[(8 - i) % 3] : '-';
  return str;
}

string mode_octal(int mode) {
  char b[8];
  snprintf(b, sizeof b, "%03o", mode & 0777);
  return b;
}

void FileManager::seed() {
  _vfs["~"] = {
      make_entry("code", true, 0755, 4096, "2026-12-08 08:10"),
      make_entry(".zshrc", false, 0644, 2310, "2026-12-08 21:44"),
  };
  _vfs["~/code"] = {
      make_entry("myproj", true, 0755, 4096, "2026-12-08 09:32"),
      make_entry("notes.txt", false, 0600, 812, "2026-12-08 17:05"),
  };
  _vfs["~/code/myproj"] = {
      make_entry("src", true, 0755, 4096, "2026-12-08 09:32"),
      make_entry("include", true, 0755, 4096, "2026-12-08 11:20"),
      make_entry("tests", true, 0750, 4096, "2026-12-08 15:48"),
      make_entry("CMakeLists.txt", false, 0644, 1204, "2026-12-08 10:02"),
      make_entry("README.md", false, 0644, 3380, "2026-12-08 19:30"),
      make_entry("build.sh", false, 0755, 240, "2026-12-08 13:12"),
  };
  _vfs["~/code/myproj/include"] = {};
  _vfs["~/code/myproj/tests"] = {};
  _vfs["~/code/myproj/src"] = {
      make_entry("lexer.cpp", false, 0644, 6420, "2026-12-08 09:30"),
      make_entry("parser.cpp", false, 0644, 14802, "2026-12-08 09:32"),
      make_entry("parser.h", false, 0644, 1930, "2026-12-08 09:12"),
      make_entry("parser_test.cpp", false, 0644, 4210, "2026-12-08 22:41"),
      make_entry("ast.h", false, 0644, 2750, "2026-12-08 16:00"),
      make_entry("main.cpp", false, 0644, 980, "2026-12-08 12:27"),
      make_entry("run.sh", false, 0755, 150, "2026-12-08 08:00"),
      make_entry("util", true, 0755, 4096, "2026-12-08 18:09"),
  };
  _vfs["~/code/myproj/src/util"] = {
      make_entry("log.h", false, 0644, 1100, "2026-12-08 14:00"),
      make_entry("strings.cpp", false, 0644, 3600, "2026-12-08 14:10"),
      make_entry("strings.h", false, 0644, 700, "2026-12-08 14:08"),
  };
}

vector<file_entry_t>::iterator FileManager::find_entry(const string &dir,
                                                       const string &name) {
  auto &v = _vfs[dir];
  return find_if(v.begin(), v.end(),
                 [&](const file_entry_t &e) { return e.name == name; });
}

bool FileManager::has_name(const string &dir, const string &name) {
  auto &v = _vfs[dir];
  return find_entry(dir, name) != v.end();
}

void FileManager::copy_subtree(const string &from, const string &dest) {
  vector<pair<string, vector<file_entry_t>>> add;
  for (auto &kv : _vfs)
    if (kv.first == from || starts_with(kv.first, from + "/"))
      add.push_back({dest + kv.first.substr(from.size()), kv.second});
  for (auto &kv : add)
    _vfs[kv.first] = kv.second;
  _vfs.try_emplace(dest);
}

void FileManager::erase_subtree(const string &from) {
  for (auto it = _vfs.begin(); it != _vfs.end();) {
    if (it->first == from || starts_with(it->first, from + "/"))
      it = _vfs.erase(it);
    else
      ++it;
  }
}

FileManager::FileManager(string current_directory, file_manager_config_t cfg)
    : _current_directory(current_directory), _cfg(cfg) {
  seed();
  if (!_vfs.count(_current_directory))
    _current_directory = "~";
  scan();
}

bool FileManager::valid(int idx) const {
  return idx >= 0 && idx < (int)_entries.size();
}

bool FileManager::real(int idx) const {
  return valid(idx) && _entries[idx].name != "..";
}

bool FileManager::fail(const string &msg) {
  _last_error = msg;
  return false;
}

const string &FileManager::last_error() const { return _last_error; }

void FileManager::scan() {
  _entries.clear();
  if (_current_directory != "~") {
    file_entry_t up = make_entry("..", true, 0755, 4096, "2026-12-08 00:00");
    _entries.push_back(up);
  }
  vector<file_entry_t> sorted = _vfs[_current_directory];
  sort(sorted.begin(), sorted.end(),
       [](const file_entry_t &a, const file_entry_t &b) {
         return lower(a.name) < lower(b.name);
       });
  for (auto &e : sorted) {
    if (e.is_dir) {
      auto it = _vfs.find(join_path(_current_directory, e.name));
      e.items = it == _vfs.end() ? 0U : it->second.size();
    }
    _entries.push_back(e);
  }
}

bool FileManager::enter_directory(int idx) {
  if (!valid(idx))
    return fail("bad index");
  if (_entries[idx].name == "..")
    return go_parent();
  if (!_entries[idx].is_dir)
    return fail("not a directory");
  string next = join_path(_current_directory, _entries[idx].name);
  if (!_vfs.count(next))
    return fail("cannot open " + next);
  _current_directory = next;
  scan();
  return true;
}

bool FileManager::go_parent() {
  if (_current_directory == "~")
    return fail("already at root");
  _current_directory = resolve_path(_current_directory, "..");
  scan();
  return true;
}

bool FileManager::create(string file_name) {
  // trim
  while (!file_name.empty() && isspace((unsigned char)file_name.back()))
    file_name.pop_back();
  size_t b = 0;
  while (b < file_name.size() && isspace((unsigned char)file_name[b]))
    ++b;
  file_name = file_name.substr(b);

  bool dir = !file_name.empty() && file_name.back() == '/';
  if (dir)
    file_name.pop_back();
  if (file_name.empty())
    return fail("empty name");
  if (file_name.find('/') != string::npos)
    return fail("name can't contain '/'");
  if (has_name(_current_directory, file_name))
    return fail(file_name + " already exists");

  if (dir) {
    _vfs[_current_directory].push_back(
        make_entry(file_name, true, 0755, 4096, "2026-12-08 10:00"));
    _vfs[join_path(_current_directory, file_name)] = {};
  } else {
    _vfs[_current_directory].push_back(
        make_entry(file_name, false, 0644, 0, "2026-12-08 10:00"));
  }
  scan();
  return true;
}

bool FileManager::rename(int idx, string new_name) {
  if (!real(idx))
    return fail("nothing to rename");
  if (new_name.empty() || new_name.find('/') != string::npos)
    return fail("bad name");
  const string old_name = _entries[idx].name;
  if (new_name == old_name)
    return true;
  if (has_name(_current_directory, new_name))
    return fail(new_name + " already exists");

  auto it = find_entry(_current_directory, old_name);
  if (it->is_dir) {
    copy_subtree(join_path(_current_directory, old_name),
                 join_path(_current_directory, new_name));
    erase_subtree(join_path(_current_directory, old_name));
  }
  it = find_entry(_current_directory, old_name);
  it->name = new_name;
  scan();
  return true;
}

bool FileManager::copy(int idx, string dest_path) {
  if (!real(idx))
    return fail("nothing to copy");
  string dest = resolve_path(_current_directory, dest_path);
  if (!_vfs.count(dest))
    return fail("no such directory: " + dest);

  file_entry_t e = _entries[idx];
  string src = join_path(_current_directory, e.name);
  if (has_name(dest, e.name))
    return fail(e.name + " already exists in " + dest);
  if (e.is_dir && (dest == src || starts_with(dest, src + "/")))
    return fail("can't copy a folder into itself");

  _vfs[dest].push_back(e);
  if (e.is_dir)
    copy_subtree(src, join_path(dest, e.name));
  scan();
  return true;
}

bool FileManager::move(int idx, string dest_path) {
  if (!real(idx))
    return fail("nothing to move");
  string dest = resolve_path(_current_directory, dest_path);
  if (!_vfs.count(dest))
    return fail("no such directory: " + dest);

  file_entry_t e = _entries[idx];
  string src = join_path(_current_directory, e.name);
  if (has_name(dest, e.name))
    return fail(e.name + " already exists in " + dest);
  if (e.is_dir && (dest == src || starts_with(dest, src + "/")))
    return fail("can't move a folder into itself");

  _vfs[dest].push_back(e);
  if (e.is_dir) {
    copy_subtree(src, join_path(dest, e.name));
    erase_subtree(src);
  }
  auto &v = _vfs[_current_directory];
  v.erase(find_entry(_current_directory, e.name));
  scan();
  return true;
}

bool FileManager::remove(int idx) {
  if (!real(idx))
    return fail("nothing to remove");
  file_entry_t e = _entries[idx];

  if (e.is_dir)
    erase_subtree(join_path(_current_directory, e.name));
  auto &v = _vfs[_current_directory];
  v.erase(find_entry(_current_directory, e.name));
  scan();
  return true;
}

bool FileManager::chmod(int idx, string spec) {
  if (!real(idx))
    return fail("nothing to chmod");
  if (spec.empty())
    return fail("empty mode");

  auto it = find_entry(_current_directory, _entries[idx].name);
  int mode = it->mode;

  bool octal = (spec.size() == 3 || spec.size() == 4) &&
               all_of(spec.begin(), spec.end(),
                      [](char c) { return c >= '0' && c <= '7'; });
  if (octal) {
    mode = stoi(spec, nullptr, 8) & 07777;
  } else {
    for (const string &clause : split(spec, ',')) {
      size_t i = 0;
      int who = 0;
      for (;
           i < clause.size() && string("ugoa").find(clause[i]) != string::npos;
           ++i) {
        char c = clause[i];
        who |= c == 'u' ? 1 : c == 'g' ? 2 : c == 'o' ? 4 : 7;
      }
      if (who == 0)
        who = 7;
      if (i >= clause.size() || string("+-=").find(clause[i]) == string::npos)
        return fail("bad mode: " + spec);
      char op = clause[i++];
      int bits = 0;
      for (; i < clause.size(); ++i) {
        if (clause[i] == 'r')
          bits |= 4;
        else if (clause[i] == 'w')
          bits |= 2;
        else if (clause[i] == 'x')
          bits |= 1;
        else
          return fail("bad mode: " + spec);
      }
      int m = 0, mask = 0;
      if (who & 1) {
        m |= bits << 6;
        mask |= 7 << 6;
      }
      if (who & 2) {
        m |= bits << 3;
        mask |= 7 << 3;
      }
      if (who & 4) {
        m |= bits;
        mask |= 7;
      }
      if (op == '+')
        mode |= m;
      else if (op == '-')
        mode &= ~m;
      else
        mode = (mode & ~mask) | m;
    }
  }

  it->mode = mode;
  scan();
  return true;
}

bool FileManager::paste(const string &src_path, bool cut) {
  size_t slash = src_path.rfind('/');
  const string from = src_path.substr(0, slash);
  string name = src_path.substr(slash + 1);
  if (!_vfs.count(from) || !has_name(from, name))
    return fail(name + " no longer exists");

  file_entry_t e = *find_entry(from, name);
  if (e.is_dir && (_current_directory == src_path ||
                   starts_with(_current_directory, src_path + "/")))
    return fail("can't paste a folder into itself");
  if (cut && has_name(_current_directory, name))
    return fail(name + " already exists here");

  size_t dot = e.name.rfind('.');
  if (e.is_dir || dot == string::npos || dot == 0)
    dot = e.name.size();
  for (int n = 1; has_name(_current_directory, name); ++n)
    name =
        e.name.substr(0, dot) + "(" + to_string(n) + ")" + e.name.substr(dot);

  const string old_name = e.name;
  e.name = name;
  _vfs[_current_directory].push_back(e);
  if (e.is_dir)
    copy_subtree(src_path, join_path(_current_directory, name));
  if (cut) {
    if (e.is_dir)
      erase_subtree(src_path);
    _vfs[from].erase(find_entry(from, old_name));
  }
  scan();
  return true;
}

string FileManager::get_current_directory() const { return _current_directory; }

string FileManager::get_path(int idx) const {
  if (!valid(idx))
    return _current_directory;
  if (_entries[idx].name == "..")
    return resolve_path(_current_directory, "..");
  return join_path(_current_directory, _entries[idx].name);
}

const vector<file_entry_t> &FileManager::entries() const { return _entries; }

int FileManager::index_of(const string &name) const {
  for (size_t i = 0; i < _entries.size(); ++i)
    if (_entries[i].name == name)
      return (int)i;
  return -1;
}

bool FileManager::is_file(int idx) {
  return valid(idx) && !_entries[idx].is_dir;
}

related_t FileManager::get_related_files(int idx) {
  related_t r;
  if (!is_file(idx))
    return r;
  const string &n = _entries[idx].name;
  size_t dot = n.rfind('.');
  if (dot == string::npos)
    return r;

  string stem = n.substr(0, dot);
  string ext = n.substr(dot);
  if (!is_header_ext(ext) && !is_source_ext(ext))
    return r;

  const string &pre = _cfg.tests_prefix;
  const string &suf = _cfg.tests_suffix;

  string role;
  if (is_header_ext(ext)) {
    role = "header";
  } else if (stem.size() > pre.size() + suf.size() && starts_with(stem, pre) &&
             ends_with(stem, suf)) {
    role = "test";
    stem = stem.substr(pre.size(), stem.size() - pre.size() - suf.size());
  } else {
    role = "source";
  }

  string header = role == "header" ? n : stem + ".h";
  string source = role == "source" ? n : stem + ".cpp";
  string test = role == "test" ? n : pre + stem + suf + ".cpp";

  auto add = [&](const string &rl, const string &name) {
    bool ex = has_name(_current_directory, name);
    r.files.push_back({rl, name, ex, name == n});
    if (!ex)
      r.missing.push_back(name);
  };
  add("header", header);
  add("source", source);
  add("test", test);
  return r;
}

int FileManager::create_related_files(int idx) {
  related_t r = get_related_files(idx);
  if (r.files.empty()) {
    _last_error = "no related files for this entry";
    return 0;
  }
  int n = 0;
  for (const string &name : r.missing) {
    _vfs[_current_directory].push_back(
        make_entry(name, false, 0644, 0, "2026-12-08 10:00"));
    ++n;
  }
  if (n)
    scan();
  else
    _last_error = "nothing missing";
  return n;
}

vector<symbol_t> FileManager::get_symbols(int idx) {
  if (!is_file(idx))
    return {};
  const string &n = _entries[idx].name;

  if (n == "parser.cpp")
    return {{"class", "Parser", 12, 0},
            {"method", "parse", 34, 1},
            {"method", "next_token", 58, 1},
            {"func", "helper", 90, 0},
            {"func", "main", 104, 0}};
  if (n == "parser.h")
    return {{"struct", "Token", 8, 0},
            {"class", "Parser", 18, 0},
            {"method", "parse", 22, 1},
            {"method", "next_token", 23, 1}};
  if (n == "parser_test.cpp")
    return {{"test", "parse_empty", 9, 0},
            {"test", "parse_expr", 24, 0},
            {"test", "parse_error", 41, 0},
            {"func", "main", 60, 0}};
  if (n == "lexer.cpp")
    return {{"class", "Lexer", 8, 0},
            {"method", "tokenize", 21, 1},
            {"method", "peek", 47, 1},
            {"func", "is_ident", 70, 0}};
  if (n == "main.cpp")
    return {{"func", "main", 7, 0}};

  size_t dot = n.rfind('.');
  if (dot != string::npos) {
    string ext = n.substr(dot);
    if (is_header_ext(ext) || is_source_ext(ext))
      return {{"class", n.substr(0, dot), 5, 0}, {"method", "run", 12, 1}};
  }
  return {};
}

namespace {

constexpr std::size_t kTildeLength = 1;
constexpr int kNoWaitOptions = 0;

string expand_home(const string &path) {
  const char *home = std::getenv("HOME");
  if (home == nullptr || path.empty() || path.front() != '~') {
    return path;
  }
  return home + path.substr(kTildeLength);
}

} // namespace

bool FileManager::open_in_editor(int entries_idx, std::size_t line,
                                 const string &editor) {
  if (!is_file(entries_idx)) {
    return fail("not a file");
  }

  string program = editor;
  string line_argument = "+" + to_string(line);
  string file_path = expand_home(get_path(entries_idx));
  vector<char *> arguments{program.data(), line_argument.data(),
                           file_path.data(), nullptr};

  pid_t child{};
  const int spawn_error = posix_spawnp(&child, program.c_str(), nullptr,
                                       nullptr, arguments.data(), environ);
  if (spawn_error != EXIT_SUCCESS) {
    return fail("cannot start " + editor + ": " + std::strerror(spawn_error));
  }

  int status{};
  while (waitpid(child, &status, kNoWaitOptions) != child) {
    if (errno != EINTR) {
      return fail("lost track of " + editor);
    }
  }

  if (!WIFEXITED(status) || WEXITSTATUS(status) != EXIT_SUCCESS) {
    return fail(editor + " did not exit cleanly");
  }
  return true;
}

// NOLINTEND

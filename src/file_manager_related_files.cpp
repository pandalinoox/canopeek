#include "canopeek/constants.hpp"
#include "canopeek/file_manager.hpp"

#include <algorithm>
#include <array>
#include <fstream>

using namespace CanopeekConstants;

namespace RelatedFileHandler {
constexpr array<const char *, k_four> c_ext = {".c", ".h", ".cc", ".hh"};
constexpr array<const char *, k_four> cpp_ext = {
    ".cpp",
    ".hpp",
    ".cxx",
    ".hxx",
};

bool is_c_ext(const string &ext) {
  return any_of(c_ext.begin(), c_ext.end(),
                [&ext](const char *str) { return str == ext; });
}

bool is_cpp_ext(const string &ext) {
  return any_of(cpp_ext.begin(), cpp_ext.end(),
                [&ext](const char *str) { return str == ext; });
}

bool is_cpp_fam(const string &ext) {
  return ext == ".cpp" || ext == ".hpp" || ext == ".cxx" || ext == ".hxx" ||
         ext == ".cc" || ext == ".hh";
}

bool is_header_ext(const string &ext) {
  return ext == ".h" || ext == ".hpp" || ext == ".hh" || ext == ".hxx";
}

fs::path find_related_root(const fs::path &curr,
                           const file_manager_config_t &cfg) {
  fs::path _path = curr;
  string include_path = cfg.include_path.empty() ? "include" : cfg.include_path;
  string src_path = cfg.src_path.empty() ? "src" : cfg.src_path;
  string tests_path = cfg.tests_path.empty() ? "tests" : cfg.tests_path;
  for (size_t i = 0; i < k_six; i++) {
    bool has_include = fs::exists(_path / include_path);
    bool has_src = fs::exists(_path / src_path);
    bool has_tests = fs::exists(_path / tests_path);
    if (has_include || has_src || has_tests) {
      return _path;
    }
    if (!_path.has_parent_path() || _path == _path.parent_path()) {
      break;
    }
    _path = _path.parent_path();
  }
  return curr;
}

struct basename_args_t {
  const string &file_name;
  const string &file_prefix;
  const string &file_suffix;
};

string get_basename(const basename_args_t &args) {
  fs::path _path(args.file_name);
  string _stem = _path.stem().string();
  string prefix = args.file_prefix;
  string suffix = args.file_suffix;
  if (!prefix.empty() && _stem.size() > prefix.size() &&
      _stem.rfind(prefix, k_zero) == k_zero) {
    _stem = _stem.substr(prefix.size());
  }
  if (!suffix.empty() && _stem.size() > suffix.size() &&
      _stem.compare(_stem.size() - suffix.size(), suffix.size(), suffix) ==
          k_zero) {
    _stem.erase(_stem.size() - suffix.size());
  }
  return _stem;
}

struct related_sub_dir_args_t {
  const fs::path &file_path;
  const fs::path &project_root;
  const string &include_dir;
  const string &src_dir;
  const string &tests_dir;
  const string &project_name;
};

fs::path related_sub_dir(const related_sub_dir_args_t args) {
  error_code erc;
  fs::path rel =
      fs::relative(args.file_path.parent_path(), args.project_root, erc);
  if (erc || rel.empty() || rel == ".") {
    return {};
  }

  array<fs::path, k_three> bases = {
      args.project_name.empty()
          ? fs::path(args.include_dir)
          : fs::path(args.include_dir) / args.project_name,
      fs::path(args.src_dir),
      fs::path(args.tests_dir),
  };

  for (const fs::path &base_path : bases) {
    if (base_path.empty()) {
      continue;
    }
    if (rel == base_path) {
      continue;
    }
    string base_str = base_path.generic_string() + "/";
    string rel_str = rel.generic_string();
    if (rel_str.rfind(base_str, k_zero) == k_zero) {
      return fs::path(rel_str.substr(base_str.size()));
    }
  }
  return {};
}

array<fs::path, k_three>
get_relative_related_file_paths(const file_entry_t &entry, const fs::path &root,
                                const file_manager_config_t &cfg) {
  string ext = StringHandler::lower_str(entry._path.extension().string());
  bool cpp = is_cpp_fam(ext);
  string header_ext = cpp ? ".hpp" : ".h";
  string src_ext = cpp ? ".cpp" : ".c";
  string test_ext = cpp ? ".cpp" : ".c";
  string prefix = cfg.tests_prefix.empty() ? "tests_" : cfg.tests_prefix;
  string suffix = cfg.tests_suffix;
  basename_args_t b_arg = {entry.name, prefix, suffix};
  string basename = get_basename(b_arg);
  string project_name = root.filename().string();
  string include_dir = cfg.include_path.empty() ? "include" : cfg.include_path;
  string src_dir = cfg.src_path.empty() ? "src" : cfg.src_path;
  string tests_dir = cfg.tests_path.empty() ? "tests" : cfg.tests_path;
  related_sub_dir_args_t r_args = {
      entry._path, root, include_dir, src_dir, tests_dir, project_name,
  };
  fs::path sub_dir = related_sub_dir(r_args);
  fs::path include_base = project_name.empty()
                              ? (root / include_dir)
                              : (root / include_dir / project_name);
  fs::path header_path =
      sub_dir.empty() ? (include_base / (basename + header_ext))
                      : (include_base / sub_dir / (basename + header_ext));
  fs::path src_path = sub_dir.empty()
                          ? (root / src_dir / (basename + src_ext))
                          : (root / src_dir / sub_dir / (basename + src_ext));
  fs::path tests_path =
      sub_dir.empty()
          ? (root / tests_dir / (prefix + basename + suffix + test_ext))
          : (root / tests_dir / sub_dir /
             (prefix + basename + suffix + test_ext));
  return {header_path, src_path, tests_path};
}
} // namespace RelatedFileHandler

fs::path FileManager::get_project_root() const {
  return RelatedFileHandler::find_related_root(_current_directory, _cfg);
}

related_t FileManager::get_related_files(size_t entries_idx) {
  if (!is_valid_idx(entries_idx)) {
    on_operation_fail("Invalid entry.");
    return {};
  }

  const file_entry_t entry = _entries[entries_idx];
  if (entry.is_dir) {
    on_operation_fail("Related files apply to C/C++ files.");
    return {};
  }

  string ext = StringHandler::lower_str(entry._path.extension().string());
  if (!RelatedFileHandler::is_c_ext(ext) &&
      !RelatedFileHandler::is_cpp_ext(ext)) {
    on_operation_fail("Not a C or C++ file.");
    return {};
  }

  string prefix = _cfg.tests_prefix.empty() ? "test_" : _cfg.tests_prefix;
  string suffix = _cfg.tests_suffix;
  RelatedFileHandler::basename_args_t b_args = {entry.name, prefix, suffix};
  string basename = get_basename(b_args);
  if (basename.empty()) {
    on_operation_fail("Cannot determine base name.");
    return {};
  }

  fs::path root = get_project_root();
  array<fs::path, k_three> related_paths =
      RelatedFileHandler::get_relative_related_file_paths(entry, root, _cfg);

  struct candidate_t {
    string role;
    fs::path _path;
  };
  array<candidate_t, k_three> candidates = {
      {
          {"header", related_paths[k_zero]},
          {"source", related_paths[k_one]},
          {"test", related_paths[k_two]},
      },
  };

  related_t output_paths;
  error_code erc;
  for (const candidate_t &candidate : candidates) {
    bool exist_file = fs::exists(candidate._path, erc);
    bool cursor_file = fs::equivalent(candidate._path, entry._path, erc);

    string dir_sub_path =
        candidate._path.lexically_relative(_current_directory).string();
    if (dir_sub_path.empty() || dir_sub_path == "." || dir_sub_path == "/" ||
        dir_sub_path.rfind("..", k_zero) == k_zero) {
      dir_sub_path = candidate._path.string();
    }

    related_file_t related_file{
        candidate.role,
        dir_sub_path,
        exist_file,
        cursor_file,
    };
    output_paths.files.push_back(related_file);

    if (!exist_file) {
      output_paths.missing.push_back(dir_sub_path);
    }
  }

  return output_paths;
}

bool FileManager::cycle_related_file(size_t entries_idx, size_t &next_idx) {
  if (!is_valid_idx(entries_idx)) {
    return on_operation_fail("Invalid index.");
  }

  related_t rel = get_related_files(entries_idx);
  size_t count = rel.files.size();
  if (count < k_two) {
    return false;
  }

  size_t pos = k_zero;
  while (pos < count && !rel.files[pos].current) {
    pos++;
  }
  if (pos == count) {
    return false;
  }

  fs::path old_dir = _current_directory;
  for (size_t i = k_one; i < count; i++) {
    const related_file_t &file = rel.files[(pos + i) % count];
    if (!file.exists) {
      return false;
    }

    fs::path target = file.path.lexically_normal();
    fs::path dir = target.parent_path();
    error_code erc;
    if (!fs::is_directory(dir, erc) || erc) {
      continue;
    }

    _current_directory = dir;
    scan();

    for (size_t idx = k_zero; idx < _entries.size(); ++idx) {
      if (_entries[idx]._path.lexically_normal() == target) {
        next_idx = idx;
        return true;
      }
    }

    _current_directory = old_dir;
    scan();
  }

  return false;
}

size_t FileManager::create_related_files(size_t entries_idx) {
  related_t rel = get_related_files(entries_idx);
  if (rel.files.empty()) {
    return k_zero;
  }

  string prefix = _cfg.tests_prefix.empty() ? "tests_" : _cfg.tests_prefix;
  string suffix = _cfg.tests_suffix;
  RelatedFileHandler::basename_args_t b_arg = {
      _entries[entries_idx].name,
      prefix,
      suffix,
  };
  string basename = get_basename(b_arg);
  if (basename.empty()) {
    return k_zero;
  }

  fs::path root = get_project_root();
  array<fs::path, k_three> relative_paths =
      RelatedFileHandler::get_relative_related_file_paths(_entries[entries_idx],
                                                          root, _cfg);

  size_t created = k_zero;
  error_code erc;
  for (const fs::path &file : relative_paths) {
    if (fs::exists(file, erc)) {
      continue;
    }

    fs::path parent = file.parent_path();
    if (!parent.empty()) {
      fs::create_directories(parent, erc);
      if (erc) {
        on_operation_fail(erc.message());
        return created;
      }
    }

    ofstream ofs(file);
    if (!ofs) {
      on_operation_fail("Failed to create " + file.string());
      return created;
    }

    created++;
    ofs.close();
  }

  if (created > k_zero) {
    scan();
  }

  return created;
}

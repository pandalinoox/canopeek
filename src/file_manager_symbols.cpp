#include "canopeek/constants.hpp"
#include "canopeek/file_manager.hpp"

#include <array>
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

using namespace CanopeekConstants;

namespace SymbolHandler {
struct ext_func_args_t {
  const string &line;
  const string &key;
};

struct map_kind_args_t {
  const string &kind;
  const string &scope_kind;
};

size_t find_str_end(const string &line, size_t open) {
  for (size_t idx = open + k_one; idx < line.size(); ++idx) {
    if (line[idx] == '\\') {
      ++idx;
    } else if (line[idx] == '"') {
      return idx;
    }
  }
  return string::npos;
}

bool is_sep(char chn) {
  return isspace(static_cast<unsigned char>(chn)) != 0 || chn == ',' ||
         chn == ':';
}

size_t skip_seps(const string &line, size_t pos) {
  while (pos < line.size() && is_sep(line[pos])) {
    ++pos;
  }
  return pos;
}

size_t skip_val(const string &line, size_t pos) {
  if (pos < line.size() && line[pos] == '"') {
    size_t str_end = find_str_end(line, pos);
    return str_end == string::npos ? string::npos : str_end + k_one;
  }
  while (pos < line.size() && line[pos] != ',' && line[pos] != '}') {
    ++pos;
  }
  return pos;
}

size_t find_value(const ext_func_args_t &args) {
  const string &line = args.line;
  size_t pos = line.find('{');
  if (pos == string::npos) {
    return string::npos;
  }

  for (pos = skip_seps(line, pos + k_one); pos < line.size();
       pos = skip_seps(line, pos)) {
    if (line[pos] != '"') {
      return string::npos;
    }
    size_t key_end = find_str_end(line, pos);
    if (key_end == string::npos) {
      return string::npos;
    }

    string cur = line.substr(pos + k_one, key_end - pos - k_one);
    pos = skip_seps(line, key_end + k_one);
    if (cur == args.key) {
      return pos;
    }

    pos = skip_val(line, pos);
    if (pos == string::npos) {
      return string::npos;
    }
  }
  return string::npos;
}

sym_kind_t map_kind(const map_kind_args_t &args) {
  string kind = StringHandler::lower_str(args.kind);
  string scp_kind = StringHandler::lower_str(args.scope_kind);
  bool in_type =
      scp_kind == "class" || scp_kind == "struct" || scp_kind == "union";

  if (kind == "c" || kind == "class") {
    return sym_kind_t::class_type;
  }
  if (kind == "s" || kind == "struct") {
    return sym_kind_t::struct_type;
  }
  if (kind == "e" || kind == "enum") {
    return sym_kind_t::enum_type;
  }
  if (kind == "n" || kind == "namespace") {
    return sym_kind_t::ns;
  }
  if (kind == "f" || kind == "function" || kind == "func" ||
      kind == "prototype" || kind == "m" || kind == "method") {
    return in_type ? sym_kind_t::method : sym_kind_t::func;
  }
  if (kind == "member") {
    return sym_kind_t::field;
  }
  if (kind == "v" || kind == "variable" || kind == "externvar" ||
      kind == "constexpr") {
    return sym_kind_t::variable;
  }
  if (kind.find("test") != string::npos) {
    return sym_kind_t::test;
  }
  return sym_kind_t::other;
}

string ext_str(const ext_func_args_t &args) {
  const string &line = args.line;
  size_t pos = find_value(args);
  if (pos == string::npos || pos >= line.size() || line[pos] != '"') {
    return {};
  }
  string out;
  for (size_t idx = pos + k_one; idx < line.size(); ++idx) {
    char chn = line[idx];
    if (chn == '\\' && idx + k_one < line.size()) {
      ++idx;
      char esc = line[idx];
      if (esc == 'n') {
        out.push_back('\n');
      } else if (esc == 't') {
        out.push_back('\t');
      } else {
        out.push_back(esc);
      }
      continue;
    }
    if (chn == '"') {
      return out;
    }
    out.push_back(chn);
  }
  return {};
}

size_t ext_num(const ext_func_args_t &args) {
  const string &line = args.line;
  size_t pos = find_value(args);
  size_t val = k_zero;
  while (pos != string::npos && pos < line.size() &&
         isdigit(static_cast<unsigned char>(line[pos])) != 0) {
    val = (val * k_ten) + static_cast<size_t>(line[pos] - '0');
    ++pos;
  }
  return val;
}

size_t compute_depth(const string &scp) {
  if (scp.empty()) {
    return k_zero;
  }
  size_t dpt = k_one;
  for (size_t idx = k_zero; idx < scp.size(); ++idx) {
    if (scp[idx] == ':' && idx + k_one < scp.size() &&
        scp[idx + k_one] == ':') {
      ++dpt;
      ++idx;
    } else if (scp[idx] == '.' || scp[idx] == '/') {
      ++dpt;
    }
  }
  return dpt;
}

bool parse_json_tag(const string &lin, symbol_t &out_sym) {
  if (ext_str({lin, "_type"}) != "tag") {
    return false;
  }
  string name = ext_str({lin, "name"});
  if (name.empty()) {
    return false;
  }
  size_t line = ext_num({lin, "line"});
  out_sym.name = name;
  out_sym.kind =
      map_kind({ext_str({lin, "kind"}), ext_str({lin, "scopeKind"})});
  out_sym.line = line == k_zero ? k_one : line;
  out_sym.depth = compute_depth(ext_str({lin, "scope"}));
  return true;
}

} // namespace SymbolHandler

vector<symbol_t> FileManager::get_symbols(size_t entries_idx) {
  if (!is_valid_idx(entries_idx)) {
    on_operation_fail("Invalid entry.");
    return {};
  }

  if (_entries[entries_idx].is_dir) {
    on_operation_fail("Directory has no symbols.");
    return {};
  }

  int pipe_fds[k_pip_cnt];
  if (pipe(pipe_fds) != k_ok_ext) {
    on_operation_fail("Failed to create pipe for ctags.");
    return {};
  }

  pid_t pid = fork();
  if (pid < static_cast<pid_t>(k_zero)) {
    close(pipe_fds[k_rd_end]);
    close(pipe_fds[k_wr_end]);
    on_operation_fail("Failed to fork ctags.");
    return {};
  }

  string p_s = _entries[entries_idx]._path.string();
  if (pid == static_cast<pid_t>(k_zero)) {
    close(pipe_fds[k_rd_end]);
    if (dup2(pipe_fds[k_wr_end], STDOUT_FILENO) == k_err_fd) {
      _exit(EXIT_FAILURE);
    }
    close(pipe_fds[k_wr_end]);

    char a_0[] = "ctags";
    char a_1[] = "--output-format=json";
    char a_2[] = "--fields=+nKS";
    char a_3[] = "--sort=no";
    char a_4[] = "-o";
    char a_5[] = "-";
    char *a_6 = p_s.data();
    char *ags[] = {a_0, a_1, a_2, a_3, a_4, a_5, a_6, nullptr};

    execvp(a_0, ags);
    _exit(EXIT_FAILURE);
  }

  close(pipe_fds[k_wr_end]);

  string raw;
  array<char, k_rdb_sz> raw_data_buffer{};
  ssize_t n_row = k_zero;
  while ((n_row = read(pipe_fds[k_rd_end], raw_data_buffer.data(),
                       raw_data_buffer.size())) >
         static_cast<ssize_t>(k_zero)) {
    raw.append(raw_data_buffer.data(), static_cast<size_t>(n_row));
  }
  close(pipe_fds[k_rd_end]);

  int status = k_ok_ext;
  waitpid(pid, &status, k_ok_ext);
  if (!WIFEXITED(status) || WEXITSTATUS(status) != k_ok_ext) {
    on_operation_fail(
        "Failed to run ctags (ensure universal-ctags is installed).");
    return {};
  }

  vector<symbol_t> out;
  istringstream sstream(raw);
  string line;
  while (getline(sstream, line)) {
    string trm = StringHandler::trim_ws(line);
    if (trm.empty() || trm[k_zero] != '{') {
      continue;
    }

    symbol_t symbol{};
    if (SymbolHandler::parse_json_tag(trm, symbol)) {
      out.push_back(std::move(symbol));
    }
  }

  return out;
}

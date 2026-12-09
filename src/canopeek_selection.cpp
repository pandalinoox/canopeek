#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

using namespace canopeek_detail;

vector<int> Canopeek::selection() const {
  const auto &entries = _file_manager.entries();
  vector<int> result;
  for (int index = k_zero; static_cast<size_t>(index) < entries.size();
       ++index) {
    if (in_selection(index)) {
      result.push_back(index);
    }
  }
  if (result.empty() && static_cast<size_t>(_cursor) < entries.size() &&
      entries[static_cast<size_t>(_cursor)].name != "..") {
    result.push_back(_cursor);
  }
  return result;
}

bool Canopeek::in_selection(int entry_index) const {
  if (_mode == Mode::Prompt || _mode == Mode::Perm) {
    return std::find(_pending.begin(), _pending.end(), entry_index) !=
           _pending.end();
  }
  const string &entry_name =
      _file_manager.entries()[static_cast<size_t>(entry_index)].name;
  if (entry_name == "..") {
    return false;
  }
  if (_marks.contains(entry_name)) {
    return true;
  }
  return _mode == Mode::Visual && entry_index >= std::min(_anchor, _cursor) &&
         entry_index <= std::max(_anchor, _cursor);
}

void Canopeek::yank(bool cut) {
  const vector<int> selected_indices = selection();
  if (selected_indices.empty()) {
    set_message("nothing selected", true);
    return;
  }
  _clipboard.clear();
  for (int index : selected_indices) {
    _clipboard.push_back(_file_manager.get_path(index));
  }
  _clipboard_move = cut;
  _marks.clear();
  _mode = Mode::Normal;
  set_message(string(cut ? "cut " : "copied ") +
              to_string(selected_indices.size()) + ", browse and press p");
}

void Canopeek::paste() {
  if (_clipboard.empty()) {
    set_message("clipboard is empty", true);
    return;
  }
  _mode = Mode::Normal;
  vector<string> failed_paths;
  string error_text;
  for (const string &source_path : _clipboard) {
    if (!_file_manager.paste(source_path, _clipboard_move)) {
      failed_paths.push_back(source_path);
      error_text = _file_manager.last_error();
    }
  }
  const size_t status_text = _clipboard.size() - failed_paths.size();
  if (_clipboard_move) {
    _clipboard = std::move(failed_paths);
  }
  _marks.clear();
  clamp_cursor();
  set_message(error_text.empty() ? "pasted " + to_string(status_text)
                                 : error_text,
              !error_text.empty());
}

void Canopeek::cycle_related() {
  const related_t result = _file_manager.get_related_files(_cursor);
  const size_t count = result.files.size();
  size_t is_current = k_zero;
  while (is_current < count && !result.files[is_current].current) {
    ++is_current;
  }
  for (size_t step_index = k_one; is_current < count && step_index < count;
       ++step_index) {
    const related_file_t &related_file =
        result.files[(is_current + step_index) % count];
    const int entry_index = _file_manager.index_of(related_file.name);
    if (related_file.exists && entry_index >= k_zero) {
      _cursor = entry_index;
      _sym_cursor = k_zero;
      _mode = Mode::Normal;
      return;
    }
  }
  set_message("no other related file (T creates missing ones)");
}

void Canopeek::begin_perm() {
  _pending = selection();
  if (_pending.empty()) {
    set_message("nothing selected", true);
    return;
  }
  _perm_bits =
      k_permission_mask &
      _file_manager.entries()[static_cast<size_t>(_pending.front())].mode;
  _perm_row = _perm_col = k_zero;
  _mode = Mode::Perm;
}

bool Canopeek::on_perm_event(Event &entry) {
  if (entry == Event::Escape || entry == Event::Character('q')) {
    cancel_prompt();
  } else if (entry == Event::Character('j') || entry == Event::ArrowDown) {
    _perm_row = std::min(_perm_row + k_one, k_two);
  } else if (entry == Event::Character('k') || entry == Event::ArrowUp) {
    _perm_row = std::max(_perm_row - k_one, k_zero);
  } else if (entry == Event::Character('l') || entry == Event::ArrowRight) {
    _perm_col = std::min(_perm_col + k_one, k_two);
  } else if (entry == Event::Character('h') || entry == Event::ArrowLeft) {
    _perm_col = std::max(_perm_col - k_one, k_zero);
  } else if (entry == Event::Character(' ')) {
    _perm_bits ^= k_one << (k_eight - ((_perm_row * k_three) + _perm_col));
  } else if (entry == Event::Character(':')) {
    _prompt_kind = Prompt::Chmod;
    _prompt_buf.clear();
    _mode = Mode::Prompt;
  } else if (entry == Event::Return) {
    _prompt_kind = Prompt::Chmod;
    _prompt_buf = mode_octal(_perm_bits);
    submit_prompt();
  } else if (entry.is_character()) {
    char digit = entry.character()[k_zero];
    if (digit >= '0' && digit <= '7') {
      _perm_bits =
          ((_perm_bits << k_three) | (digit - '0')) & k_permission_mask;
    }
  }
  return true;
}

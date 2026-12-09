#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

using namespace canopeek_detail;

bool Canopeek::on_event(Event entry) {
  if (_show_help) {
    return on_help_event(entry);
  }
  if (_mode == Mode::Prompt) {
    return on_prompt_event(entry);
  }
  if (_mode == Mode::Perm) {
    return on_perm_event(entry);
  }
  if (_mode == Mode::Info) {
    return on_info_event(entry);
  }

  _message.clear();
  _message_is_error = false;

  if (on_navigation_event(entry)) {
    return true;
  }

  if (_pane != Pane::Files) {
    return false;
  }

  return on_file_event(entry);
}

bool Canopeek::on_info_event(Event &entry) {
  if (entry == Event::Escape || entry == Event::Character('i') ||
      entry == Event::Character('q')) {
    _mode = Mode::Normal;
  } else if (entry == Event::Character('j') || entry == Event::ArrowDown) {
    move_cursor(k_one);
  } else if (entry == Event::Character('k') || entry == Event::ArrowUp) {
    move_cursor(-k_one);
  }

  return true;
}

bool Canopeek::on_help_event(Event &entry) {
  if (entry == Event::Escape || entry == Event::Character('?') ||
      entry == Event::Character('q')) {
    _show_help = false;
  }

  return true;
}

bool Canopeek::on_cursor_event(Event &entry) {
  if (entry == Event::Character('j') || entry == Event::ArrowDown) {
    move_cursor(k_one);
  } else if (entry == Event::Character('k') || entry == Event::ArrowUp) {
    move_cursor(-k_one);
  } else if (entry == Event::Character('g')) {
    goto_index(k_zero);
  } else if (entry == Event::Character('G')) {
    goto_index(-k_one);
  } else {
    return false;
  }

  return true;
}

void Canopeek::on_escape() {
  if (_mode == Mode::Visual) {
    _mode = Mode::Normal;
  } else if (_pane == Pane::Files) {
    if (_marks.empty()) {
      _clipboard.clear();
    }
    _marks.clear();
  } else {
    _pane = Pane::Files;
  }
}

bool Canopeek::on_navigation_event(Event &entry) {
  if (on_cursor_event(entry)) {
    return true;
  }

  if (entry == Event::Character('q')) {
    _screen.ExitLoopClosure()();
  } else if (entry == Event::Character('?')) {
    _show_help = true;
  } else if (entry == Event::Tab || entry == Event::Character(']')) {
    toggle_pane();
  } else if (entry == Event::Escape) {
    on_escape();
  } else if (entry == Event::Character('l') || entry == Event::Return ||
             entry == Event::ArrowRight) {
    activate();
  } else if (entry == Event::Character('h') || entry == Event::Backspace ||
             entry == Event::ArrowLeft) {
    if (_pane == Pane::Files) {
      go_up();
    } else {
      _pane = Pane::Files;
    }
  } else if (entry == Event::Character('t')) {
    cycle_related();
  } else {
    return false;
  }

  return true;
}

bool Canopeek::on_file_event(Event &entry) {
  if (entry == Event::Character('i')) {
    if (!_file_manager.entries().empty()) {
      _mode = Mode::Info;
    }
    return true;
  }

  if (entry == Event::Character(' ')) {
    if (_mode == Mode::Visual) {
      for (int index : selection()) {
        _marks.insert(_file_manager.entries()[static_cast<size_t>(index)].name);
      }
      _mode = Mode::Normal;
      return true;
    }

    if (_file_manager.entries().empty()) {
      return true;
    }

    const string &name =
        _file_manager.entries()[static_cast<size_t>(_cursor)].name;

    if (name != ".." && (_marks.erase(name) == static_cast<size_t>(k_zero))) {
      _marks.insert(name);
    }

    move_cursor(k_one);
    return true;
  }

  if (entry == Event::Character('v')) {
    toggle_visual();
    return true;
  }
  if (entry == Event::Character('y')) {
    yank(false);
    return true;
  }
  if (entry == Event::Character('m')) {
    yank(true);
    return true;
  }
  if (entry == Event::Character('d')) {
    begin_prompt(Prompt::Delete);
    return true;
  }
  if (entry == Event::Character('n')) {
    begin_prompt(Prompt::Create);
    return true;
  }
  if (entry == Event::Character('r')) {
    begin_prompt(Prompt::Rename);
    return true;
  }
  if (entry == Event::Character('P')) {
    begin_perm();
    return true;
  }
  if (entry == Event::Character('p')) {
    paste();
    return true;
  }
  if (entry != Event::Character('T')) {
    return false;
  }

  const int count = _file_manager.create_related_files(_cursor);
  set_message(count > k_zero
                  ? "created " + to_string(count) + " related file(s)"
                  : _file_manager.last_error(),
              count <= k_zero);
  return true;
}

void Canopeek::begin_prompt(Prompt prompt_kind) {
  vector<int> selected_indices;

  if (prompt_kind != Prompt::Create) {
    selected_indices = selection();

    if (selected_indices.empty()) {
      set_message("nothing selected", true);
      return;
    }

    if (prompt_kind == Prompt::Rename && selected_indices.size() != k_one) {
      set_message("rename works on one file at a time", true);
      return;
    }
  }

  _pending = selected_indices;
  _prompt_buf.clear();

  if (prompt_kind == Prompt::Rename) {
    _prompt_buf =
        _file_manager.entries()[static_cast<size_t>(selected_indices.front())]
            .name;
  }

  if (prompt_kind == Prompt::Chmod && selected_indices.size() == k_one) {
    _prompt_buf = mode_octal(
        _file_manager.entries()[static_cast<size_t>(selected_indices.front())]
            .mode);
  }

  _prompt_kind = prompt_kind;
  _mode = Mode::Prompt;
}

void Canopeek::cancel_prompt() {
  _mode = Mode::Normal;
  _prompt_kind = Prompt::None;
  _prompt_buf.clear();
  _pending.clear();
}

string Canopeek::prompt_label() const {
  string target_name =
      _pending.size() == k_one && !_file_manager.entries().empty() &&
              static_cast<size_t>(_pending.front()) <
                  _file_manager.entries().size()
          ? _file_manager.entries()[static_cast<size_t>(_pending.front())].name
          : to_string(_pending.size()) + " items";

  switch (_prompt_kind) {
  case Prompt::Create:
    return "new (end with / for folder): ";
  case Prompt::Rename:
    return "rename to: ";
  case Prompt::Chmod:
    return "chmod " + target_name + " (644 | u+x,g-w): ";
  case Prompt::Delete:
    return "delete " + target_name + "? (y/n) ";
  default:
    return "";
  }
}

bool Canopeek::on_prompt_event(Event &entry) {
  if (entry == Event::Escape) {
    cancel_prompt();
    return true;
  }

  if (_prompt_kind == Prompt::Delete) {
    if (entry == Event::Character('y') || entry == Event::Character('Y')) {
      submit_prompt();
    } else if (entry.is_character() || entry == Event::Return) {
      cancel_prompt();
    }
    return true;
  }

  if (entry == Event::Return) {
    submit_prompt();
    return true;
  }

  if (entry == Event::Backspace) {
    if (!_prompt_buf.empty()) {
      _prompt_buf.pop_back();
    }
    return true;
  }

  if (entry.is_character()) {
    _prompt_buf += entry.character();
    return true;
  }

  return true;
}

void Canopeek::submit_prompt() {
  const Prompt kind = _prompt_kind;
  const string input = _prompt_buf;
  vector<int> indices = _pending;

  cancel_prompt();

  bool success = true;
  string status;

  switch (kind) {
  case Prompt::Create:
    success = submit_create(input, status);
    break;
  case Prompt::Rename:
    success = submit_rename(indices.front(), input, status);
    break;
  case Prompt::Chmod:
    success = submit_chmod(indices, input, status);
    break;
  case Prompt::Delete:
    success = submit_delete(indices, status);
    break;
  default:
    return;
  }

  if (success && kind != Prompt::Chmod && kind != Prompt::Create) {
    _marks.clear();
  }

  clamp_cursor();
  _sym_cursor = k_zero;
  set_message(success ? status : _file_manager.last_error(), !success);
}

bool Canopeek::submit_create(const string &input, string &status) {
  if (!_file_manager.create(input)) {
    return false;
  }

  string name = input;

  while (!name.empty() && (name.back() == '/' || name.back() == ' ')) {
    name.pop_back();
  }

  const int index = _file_manager.index_of(name);
  if (index >= k_zero) {
    _cursor = index;
  }

  status = "created " + input;
  return true;
}

bool Canopeek::submit_rename(int index, const string &input, string &status) {
  if (!_file_manager.rename(index, input)) {
    return false;
  }

  const int new_index = _file_manager.index_of(input);
  if (new_index >= k_zero) {
    _cursor = new_index;
  }

  status = "renamed -> " + input;
  return true;
}

bool Canopeek::submit_chmod(const vector<int> &indices, const string &input,
                            string &status) {
  for (int index : indices) {
    if (!_file_manager.chmod(index, input)) {
      return false;
    }
  }

  status = "chmod " + input + " on " + to_string(indices.size());
  return true;
}

bool Canopeek::submit_delete(vector<int> indices, string &status) {
  std::sort(indices.rbegin(), indices.rend());

  for (int index : indices) {
    if (!_file_manager.remove(index)) {
      return false;
    }
  }

  status = "deleted " + to_string(indices.size());
  return true;
}

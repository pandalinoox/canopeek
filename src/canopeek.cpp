#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

#include <ftxui/component/component.hpp>

using namespace canopeek_detail;

Color extract_color(uint32_t hex) {
  using namespace ColorConstants;

  uint8_t red = (hex >> RED_SHIFT) & CHANNEL_MASK;
  uint8_t green = (hex >> GREEN_SHIFT) & CHANNEL_MASK;
  uint8_t blue = (hex >> BLUE_SHIFT) & CHANNEL_MASK;

  return Color::RGB(red, green, blue);
}

theme_t theme_t::dracula(bool use_transparent) {
  theme_t theme_value;

  theme_value.ink = extract_color(DraculaColors::BACKGROUND);
  theme_value.background =
      use_transparent ? Color(Color::Default) : theme_value.ink;
  theme_value.curline = extract_color(DraculaColors::CURRENT_LINE);
  theme_value.visual = extract_color(DraculaColors::VISUAL);
  theme_value.foreground = extract_color(DraculaColors::FOREGROUND);
  theme_value.comment = extract_color(DraculaColors::COMMENT);

  theme_value.cyan = extract_color(DraculaColors::CYAN);
  theme_value.green = extract_color(DraculaColors::GREEN);
  theme_value.orange = extract_color(DraculaColors::ORANGE);
  theme_value.pink = extract_color(DraculaColors::PINK);
  theme_value.purple = extract_color(DraculaColors::PURPLE);
  theme_value.red = extract_color(DraculaColors::RED);
  theme_value.yellow = extract_color(DraculaColors::YELLOW);

  return theme_value;
}

Canopeek::Canopeek(FileManager &fmg, file_manager_config_t cfg, theme_t theme)
    : _file_manager(fmg), _cfg(std::move(cfg)), _theme(theme) {}

void Canopeek::run() {
  auto renderer = Renderer([&] { return render(); });
  auto app = CatchEvent(
      renderer, [&](Event entry) { return on_event(std::move(entry)); });
  _screen.Loop(app);
}

void Canopeek::set_message(const string &msg, bool error_text) {
  _message = msg;
  _message_is_error = error_text;
}

void Canopeek::clamp_cursor() {
  int count = static_cast<int>(_file_manager.entries().size());
  _cursor =
      count == k_zero ? k_zero : std::clamp(_cursor, k_zero, count - k_one);
}

void Canopeek::move_cursor(int delta) {
  if (_pane == Pane::Files) {
    int count = static_cast<int>(_file_manager.entries().size());
    if (count == k_zero) {
      return;
    }
    _cursor = std::clamp(_cursor + delta, k_zero, count - k_one);
    _sym_cursor = k_zero;
  } else {
    int count = static_cast<int>(_file_manager.get_symbols(_cursor).size());
    if (count == k_zero) {
      return;
    }
    _sym_cursor = std::clamp(_sym_cursor + delta, k_zero, count - k_one);
  }
}

void Canopeek::goto_index(int entry_index) {
  if (_pane == Pane::Files) {
    int count = static_cast<int>(_file_manager.entries().size());
    if (count == k_zero) {
      return;
    }
    _cursor = std::clamp(entry_index < k_zero ? count - k_one : entry_index,
                         k_zero, count - k_one);
    _sym_cursor = k_zero;
  } else {
    int count = static_cast<int>(_file_manager.get_symbols(_cursor).size());
    if (count == k_zero) {
      return;
    }
    _sym_cursor = std::clamp(entry_index < k_zero ? count - k_one : entry_index,
                             k_zero, count - k_one);
  }
}

void Canopeek::toggle_pane() {
  if (_pane == Pane::Files) {
    if (_file_manager.is_file(_cursor) &&
        !_file_manager.get_symbols(_cursor).empty()) {
      _pane = Pane::Symbols;
      _mode = Mode::Normal;
    } else {
      set_message("no symbols here");
    }
  } else {
    _pane = Pane::Files;
  }
}

void Canopeek::toggle_visual() {
  if (_pane != Pane::Files) {
    return;
  }
  if (_mode == Mode::Visual) {
    _mode = Mode::Normal;
  } else {
    _mode = Mode::Visual;
    _anchor = _cursor;
  }
}

void Canopeek::go_up() {
  string is_current = _file_manager.get_current_directory();
  string directory_name = is_current.substr(is_current.rfind('/') + k_one);
  if (_file_manager.go_parent()) {
    _cursor = std::max(k_zero, _file_manager.index_of(directory_name));
    _sym_cursor = k_zero;
    _marks.clear();
    _mode = Mode::Normal;
    _pane = Pane::Files;
  } else {
    set_message(_file_manager.last_error(), true);
  }
}

void Canopeek::activate() {
  const auto &entries = _file_manager.entries();
  if (entries.empty()) {
    return;
  }

  if (_pane == Pane::Symbols) {
    open_symbol();
    return;
  }

  const file_entry_t &entry = entries[static_cast<size_t>(_cursor)];
  if (entry.name == "..") {
    go_up();
  } else if (entry.is_dir) {
    if (_file_manager.enter_directory(_cursor)) {
      _marks.clear();
      _cursor = k_zero;
      _sym_cursor = k_zero;
      _mode = Mode::Normal;
    } else {
      set_message(_file_manager.last_error(), true);
    }
  } else {

    set_message(_cfg.editor + " " + _file_manager.get_path(_cursor));
  }
}

void Canopeek::open_symbol() {
  const auto symbols = _file_manager.get_symbols(_cursor);
  if (static_cast<size_t>(_sym_cursor) >= symbols.size()) {
    return;
  }

  const size_t line = symbols[static_cast<size_t>(_sym_cursor)].line;
  bool opened = false;
  _screen.WithRestoredIO([&] {
    opened = _file_manager.open_in_editor(_cursor, line, _cfg.editor);
  })();

  const string location =
      _file_manager.entries()[static_cast<size_t>(_cursor)].name + ":" +
      to_string(line);
  set_message(opened ? "opened " + location : _file_manager.last_error(),
              !opened);
}

Element Canopeek::pane(Element window_title, Element modal_body, bool focused) {
  return window(std::move(window_title),
                std::move(modal_body) | color(_theme.foreground)) |
         color(focused ? _theme.pink : _theme.comment);
}

Color Canopeek::kind_color(const string &prompt_kind) const {
  if (prompt_kind == "class") {
    return _theme.pink;
  }
  if (prompt_kind == "struct") {
    return _theme.orange;
  }
  if (prompt_kind == "method") {
    return _theme.cyan;
  }
  if (prompt_kind == "func") {
    return _theme.green;
  }
  if (prompt_kind == "test") {
    return _theme.yellow;
  }
  return _theme.foreground;
}

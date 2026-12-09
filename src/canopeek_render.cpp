#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

using namespace canopeek_detail;

namespace {

string pad_right(string value, size_t width) {
  if (value.size() < width) {
    value.append(width - value.size(), ' ');
  }
  return value;
}

template <size_t Count>
Element render_help_column(const HelpRow (&help_rows)[Count],
                           const theme_t &theme_value) {
  Elements lines;
  for (const HelpRow &help_row : help_rows) {
    if (help_row.action == nullptr) {
      lines.push_back(text(string(" ") + help_row.keys) | bold |
                      color(theme_value.purple));
      continue;
    }
    lines.push_back(hbox({
        text(string(" ") + help_row.keys) | color(theme_value.pink) |
            size(WIDTH, EQUAL, k_help_key_width),
        text(help_row.action) | color(theme_value.foreground),
    }));
  }
  return vbox(lines) | size(WIDTH, EQUAL, k_help_column_width);
}

Element render_hint(const theme_t &theme_value, const string &key_name,
                    const string &key_label) {
  return hbox({
      text(" " + key_name + " ") | color(theme_value.pink) |
          bgcolor(theme_value.curline),
      text(" " + key_label + "  ") | color(theme_value.comment),
  });
}

string format_size(const file_entry_t &entry) {
  if (entry.is_dir) {
    return "     -";
  }
  static constexpr char units[] = {'B', 'K', 'M', 'G'};
  double scaled_size = static_cast<double>(entry.size);
  int unit_index = k_zero;
  while (scaled_size >= k_bytes_per_unit && unit_index < k_three) {
    scaled_size /= k_bytes_per_unit;
    ++unit_index;
  }
  char buffer[k_buffer_capacity];
  if (unit_index == k_zero) {
    snprintf(buffer, sizeof buffer, "%5llu%c",
             static_cast<unsigned long long>(entry.size), units[k_zero]);
  } else {
    snprintf(buffer, sizeof buffer, "%5.1f%c", scaled_size, units[unit_index]);
  }
  return buffer;
}

Color file_name_color(const file_entry_t &entry, const theme_t &theme_value) {
  if (entry.is_dir) {
    return theme_value.cyan;
  }
  if ((entry.mode & k_executable_permission_mask) != k_zero) {
    return theme_value.green;
  }
  if (!entry.name.empty() && entry.name[k_zero] == '.') {
    return theme_value.comment;
  }
  return theme_value.foreground;
}

Elements render_file_columns(const file_entry_t &entry, bool is_current,
                             bool is_selected, const theme_t &theme_value) {
  const bool is_parent = entry.name == "..";
  const string entry_name =
      entry.name + ((entry.is_dir && !is_parent) ? "/" : "");

  Elements columns{
      text(string(is_current ? "▌" : " ") + (is_selected ? "● " : "  ")) |
          color(is_selected ? theme_value.orange : theme_value.pink),
      text(entry_name) | color(file_name_color(entry, theme_value)) | flex,
  };

  if (!is_parent) {
    columns.push_back(text(perm_string(entry.mode, entry.is_dir)) |
                      color(theme_value.comment));
    columns.push_back(text(" " + format_size(entry) + " ") |
                      color(theme_value.yellow));
    columns.push_back(text(entry.mtime.substr(k_five, k_five)) |
                      color(theme_value.comment));
    columns.push_back(text(" "));
  }
  return columns;
}

Element style_file_row(Element row_element, bool is_selected, bool is_current,
                       bool is_clipboard_dim, const theme_t &theme_value) {
  if (is_clipboard_dim) {
    row_element = row_element | dim;
  }
  if (is_selected) {
    row_element = row_element | bgcolor(theme_value.visual);
  } else if (is_current) {
    row_element = row_element | bgcolor(theme_value.curline);
  }
  if (is_current) {
    row_element = row_element | bold | focus;
  }
  return row_element;
}

Element render_file_row(const file_entry_t &entry, int index, int cursor,
                        bool is_selected, bool is_clipboard_dim,
                        const theme_t &theme_value) {
  const bool is_current = index == cursor;
  Element row_element =
      hbox(render_file_columns(entry, is_current, is_selected, theme_value));
  return style_file_row(row_element, is_selected, is_current, is_clipboard_dim,
                        theme_value);
}

} // namespace

Element Canopeek::render_files() {
  const auto &entries = _file_manager.entries();
  Elements rows;

  for (int index = k_zero; static_cast<size_t>(index) < entries.size();
       ++index) {
    const file_entry_t &entry = entries[static_cast<size_t>(index)];
    const bool is_selected = in_selection(index);
    const bool is_parent = entry.name == "..";
    const bool is_clipboard_dim =
        _clipboard_move && !is_parent &&
        std::find(_clipboard.begin(), _clipboard.end(),
                  _file_manager.get_path(index)) != _clipboard.end();

    rows.push_back(render_file_row(entry, index, _cursor, is_selected,
                                   is_clipboard_dim, _theme));
  }

  Element modal_body = vbox(rows) | vscroll_indicator | yframe | flex;
  Element window_title = hbox({
      text(" Files ") | bold | color(_theme.purple),
      text(to_string(entries.size()) + " ") | color(_theme.comment),
  });
  return pane(window_title, modal_body, _pane == Pane::Files) | flex;
}

Element Canopeek::render_meta(const file_entry_t &entry) {
  auto key_value = [&](const string &field_name, const string &field_value,
                       Color character) {
    return hbox({
        text(" " + pad_right(field_name, k_ten)) | color(_theme.comment),
        text(field_value) | color(character),
    });
  };
  string source_path = _file_manager.get_path(_cursor);
  Elements rows;
  rows.push_back(key_value("name",
                           entry.name == ".."
                               ? ".. (parent)"
                               : entry.name + (entry.is_dir ? "/" : ""),
                           _theme.cyan));
  rows.push_back(key_value("type", entry.is_dir ? "directory" : "file",
                           _theme.foreground));
  rows.push_back(key_value("path", source_path, _theme.foreground));
  rows.push_back(text(""));
  rows.push_back(
      key_value("perms", perm_string(entry.mode, entry.is_dir), _theme.green));
  rows.push_back(key_value("octal", mode_octal(entry.mode), _theme.green));
  rows.push_back(
      key_value("owner", entry.owner + ":" + entry.group, _theme.orange));
  rows.push_back(text(""));
  rows.push_back(key_value("items",
                           entry.name == ".." ? "-" : to_string(entry.items),
                           _theme.yellow));
  rows.push_back(
      key_value("size", entry.is_dir ? "-" : to_string(entry.size) + " bytes",
                _theme.yellow));
  rows.push_back(key_value("modified", entry.mtime, _theme.purple));
  return vbox(rows) | flex;
}

Element Canopeek::render_symbols() {
  auto symbols = _file_manager.get_symbols(_cursor);
  if (symbols.empty()) {
    return vbox({text(""), text("  no symbols") | color(_theme.comment)}) |
           flex;
  }

  Elements rows;
  for (int index = k_zero; static_cast<size_t>(index) < symbols.size();
       ++index) {
    const symbol_t &symbol_entry = symbols[static_cast<size_t>(index)];
    Element row_element = hbox({
        text(" " + string(symbol_entry.depth * k_two, ' ')),
        text(pad_right(symbol_entry.kind, k_seven)) |
            color(kind_color(symbol_entry.kind)),
        text(symbol_entry.name) | flex,
        text(to_string(symbol_entry.line) + " ") | color(_theme.comment),
    });
    if (_pane == Pane::Symbols && index == _sym_cursor) {
      row_element = row_element | bgcolor(_theme.curline) | bold | focus;
    }
    rows.push_back(row_element);
  }
  return vbox(rows) | vscroll_indicator | yframe | flex;
}

Element Canopeek::render_right() {
  const auto &entries = _file_manager.entries();
  if (entries.empty()) {
    return pane(text(" EMPTY "), filler(), false) | flex;
  }

  const file_entry_t &entry = entries[static_cast<size_t>(_cursor)];
  if (entry.is_dir) {
    Element window_title = hbox({
        text(" Details ") | bold | color(_theme.purple),
        text("  " + entry.name + (entry.name == ".." ? " " : "/ ")) |
            color(_theme.cyan),
    });
    return pane(window_title, render_meta(entry), false) | flex;
  }
  Element window_title = hbox({
      text(" Symbols ") | bold | color(_theme.purple),
      text("  " + entry.name + " ") | color(_theme.cyan),
  });
  return pane(window_title, render_symbols(), _pane == Pane::Symbols) | flex;
}

Element Canopeek::render_related() {
  related_t result = _file_manager.get_related_files(_cursor);
  Elements related_items;
  related_items.push_back(text(" RELATED") | bold | color(_theme.purple));
  related_items.push_back(text("   "));

  if (result.files.empty()) {
    related_items.push_back(text("-") | color(_theme.comment));
    return hbox(related_items);
  }
  for (const auto &related_file : result.files) {
    if (!related_file.exists) {
      continue;
    }
    if (related_file.current) {
      related_items.push_back(text("[" + related_file.name + "]") | bold |
                              color(_theme.green));
    } else {
      related_items.push_back(text(related_file.name) |
                              color(_theme.foreground));
    }
    related_items.push_back(text("   "));
  }
  if (result.missing.empty()) {
    related_items.push_back(text("(missing: none)") | color(_theme.comment));
  } else {
    string missing_names;
    for (size_t index = k_zero; index < result.missing.size(); ++index) {
      missing_names += (index > static_cast<size_t>(k_zero) ? " " : "") +
                       result.missing[index];
    }
    related_items.push_back(text("(missing: " + missing_names + ")") |
                            color(_theme.red));
  }
  return hbox(related_items);
}

Element Canopeek::render_status() {
  string mode_badge = "NORMAL";
  Color badge_color = _theme.purple;
  Elements key_hints;
  auto key_name = [&](const string &field_name, const string &label_text) {
    key_hints.push_back(render_hint(_theme, field_name, label_text));
  };
  if (_mode == Mode::Visual) {
    mode_badge = "VISUAL";
    badge_color = _theme.orange;
    key_name("?", "help");
    key_name("j/k", "extend"), key_name("space", "keep"), key_name("y", "copy");
    key_name("m", "cut"), key_name("d", "delete"), key_name("P", "perms"),
        key_name("esc", "cancel");
  } else if (_mode == Mode::Prompt) {
    mode_badge = "PROMPT";
    badge_color = _theme.green;
  } else if (_mode == Mode::Perm) {
    mode_badge = "PERM";
    badge_color = _theme.pink;
  } else if (_mode == Mode::Info) {
    mode_badge = "INFO";
    badge_color = _theme.cyan;
  } else if (_pane == Pane::Symbols) {
    key_name("?", "help"), key_name("j/k", "move"), key_name("enter", "edit"),
        key_name("]/tab", "files");
  } else {
    key_name("?", "help"), key_name("]", "symbols");
    key_name("space", "mark"), key_name("v", "visual"), key_name("y", "copy");
    key_name("m", "cut"), key_name("p", "paste"), key_name("t", "related"),
        key_name("P", "perms"), key_name("i", "info"), key_name("q", "quit");
  }

  const auto &entries = _file_manager.entries();
  int marked_count = k_zero;
  for (int index = k_zero; static_cast<size_t>(index) < entries.size();
       ++index) {
    marked_count += static_cast<int>(in_selection(index));
  }

  Elements status_bar{
      text(" " + mode_badge + " ") | bold | color(_theme.ink) |
          bgcolor(badge_color),
  };
  if (!entries.empty()) {
    status_bar.push_back(text("  " + to_string(_cursor + k_one) + "/" +
                              to_string(entries.size())) |
                         color(_theme.comment));
  }
  if (marked_count != k_zero) {
    status_bar.push_back(text("  " + to_string(marked_count) + " selected") |
                         color(_theme.orange));
  }
  status_bar.push_back(filler());
  status_bar.push_back(text(_message + " ") |
                       color(_message_is_error ? _theme.red : _theme.yellow));
  return vbox({hbox(status_bar), hflow(key_hints)});
}

Element Canopeek::render_clipboard() {
  Elements related_items;
  for (const string &source_path : _clipboard) {
    related_items.push_back(
        text(" " + source_path.substr(source_path.rfind('/') + k_one) + " "));
  }
  const string &first_entry = _clipboard.front();
  related_items.push_back(filler());
  related_items.push_back(
      text("from " + first_entry.substr(k_zero, first_entry.rfind('/')) + " ") |
      color(_theme.comment));
  return window(text(_clipboard_move ? " Cut " : " Copied ") | bold |
                    color(_theme.orange),
                hbox(related_items) | color(_theme.foreground)) |
         color(_theme.comment);
}

Element Canopeek::render_info_modal() {
  return vbox({
      render_meta(_file_manager.entries()[static_cast<size_t>(_cursor)]),
      separator(),
      hbox({
          render_hint(_theme, "j/k", "browse"),
          render_hint(_theme, "esc", "close"),
      }),
  });
}

Element Canopeek::render_permission_modal() {
  const auto &first_entry =
      _file_manager.entries()[static_cast<size_t>(_pending.front())];
  Elements modal_body;
  modal_body.push_back(
      text(_pending.size() == k_one
               ? first_entry.name
               : to_string(_pending.size()) + " items (all get this mode)") |
      color(_theme.cyan));
  modal_body.push_back(text("         read   write  exec") |
                       color(_theme.comment));
  const char *permission_groups[] = {"owner", "group", "others"};
  for (int row_index = k_zero; row_index < k_three; ++row_index) {
    Elements row_element{
        text(pad_right(permission_groups[row_index], k_eight)) |
            color(_theme.orange),
    };
    for (int column_index = k_zero; column_index < k_three; ++column_index) {
      const bool is_enabled =
          (_perm_bits &
           (k_one << (k_eight - ((row_index * k_three) + column_index)))) !=
          k_zero;
      Element permission_cell =
          text(is_enabled ? "  ●  " : "  ○  ") |
          color(is_enabled ? _theme.green : _theme.comment);
      if (row_index == _perm_row && column_index == _perm_col) {
        permission_cell = permission_cell | bgcolor(_theme.curline) | bold;
      }
      row_element.push_back(permission_cell);
      row_element.push_back(text("  "));
    }
    modal_body.push_back(hbox(row_element));
  }
  modal_body.push_back(text(mode_octal(_perm_bits) + "  " +
                            perm_string(_perm_bits, first_entry.is_dir)) |
                       bold | color(_theme.yellow));
  modal_body.push_back(separator());
  modal_body.push_back(hbox({
      render_hint(_theme, "hjkl", "move"),
      render_hint(_theme, "space", "toggle"),
      render_hint(_theme, "0-7", "octal"),
  }));
  modal_body.push_back(hbox({
      render_hint(_theme, ":", "symbolic"),
      render_hint(_theme, "enter", "apply"),
      render_hint(_theme, "esc", "cancel"),
  }));
  return vbox(modal_body);
}

Element Canopeek::render_prompt_modal() {
  string window_title = "Confirm";
  if (_prompt_kind == Prompt::Create) {
    window_title = "New";
  } else if (_prompt_kind == Prompt::Rename) {
    window_title = "Rename";
  } else if (_prompt_kind == Prompt::Chmod) {
    window_title = "Permissions";
  }
  Elements modal_body;
  modal_body.push_back(text(prompt_label()) | color(_theme.foreground));
  if (_prompt_kind != Prompt::Delete) {
    modal_body.push_back(
        hbox({text("❯ ") | color(_theme.pink), text(_prompt_buf), text("█")}));
  }
  modal_body.push_back(separator());
  modal_body.push_back(hbox({
      render_hint(_theme, _prompt_kind == Prompt::Delete ? "y" : "enter",
                  "confirm"),
      render_hint(_theme, "esc", "cancel"),
  }));
  return window(text(" " + window_title + " ") | bold | color(_theme.pink),
                vbox(modal_body) | color(_theme.foreground)) |
         color(_theme.purple) |
         size(WIDTH, GREATER_THAN, k_minimum_modal_width) |
         bgcolor(_theme.background) | clear_under | center;
}

Element Canopeek::render_help_modal() {
  Element columns = hbox({
      render_help_column(kNavigationHelp, _theme),
      separator(),
      render_help_column(kFileHelp, _theme),
  });
  return window(text(" Help (? or esc closes) ") | bold | color(_theme.pink),
                std::move(columns)) |
         color(_theme.purple) | bgcolor(_theme.background) | clear_under |
         center;
}

Element Canopeek::render_modal() {
  if (_mode == Mode::Info) {
    return window(text(" File info ") | bold | color(_theme.pink),
                  render_info_modal() | color(_theme.foreground)) |
           color(_theme.purple) |
           ftxui::size(WIDTH, GREATER_THAN, k_minimum_modal_width) |
           bgcolor(_theme.background) | clear_under | center;
  }
  if (_mode == Mode::Perm) {
    return window(text(" Permissions ") | bold | color(_theme.pink),
                  render_permission_modal() | color(_theme.foreground)) |
           color(_theme.purple) |
           ftxui::size(WIDTH, GREATER_THAN, k_minimum_modal_width) |
           bgcolor(_theme.background) | clear_under | center;
  }
  return render_prompt_modal();
}

Element Canopeek::render() {
  clamp_cursor();
  Element header = hbox({
      text(" canopeek ") | bold | color(_theme.ink) | bgcolor(_theme.purple),
      text("  " + _file_manager.get_current_directory()) | color(_theme.cyan),
  });
  Element base = vbox({
      header,
      hbox({render_files(), render_right()}) | flex,
      render_related(),
      _clipboard.empty() ? emptyElement() : render_clipboard(),
      render_status(),
  });
  if (_mode == Mode::Prompt || _mode == Mode::Perm || _mode == Mode::Info) {
    base = dbox({base, render_modal()});
  }
  if (_show_help) {
    base = dbox({base, render_help_modal()});
  }

  return base | color(_theme.foreground) | bgcolor(_theme.background);
}

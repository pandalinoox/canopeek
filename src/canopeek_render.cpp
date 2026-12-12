#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

#include <algorithm>
#include <cstdio>

using namespace CanopeekConstants;

namespace {

string pad_rgt(string val, size_t wdt) {
  if (val.size() < wdt) {
    val.append(wdt - val.size(), ' ');
  }
  return val;
}

template <size_t Cnt>
Element r_h_c(const HelpRow (&h_r)[Cnt], const theme_t &thm) {
  Elements lns;
  for (const HelpRow &row : h_r) {
    if (row.action == nullptr) {
      lns.push_back(text(string(" ") + row.keys) | bold | color(thm.purple));
      continue;
    }
    lns.push_back(hbox({
        text(string(" ") + row.keys) | color(thm.pink) |
            size(WIDTH, EQUAL, static_cast<int>(k_hlp_key)),
        text(row.action) | color(thm.foreground),
    }));
  }
  return vbox(lns) | size(WIDTH, EQUAL, static_cast<int>(k_hlp_col));
}

Element r_hnt(const theme_t &thm, const string &key, const string &lbl) {
  return hbox({
      text(" " + key + " ") | color(thm.pink) | bgcolor(thm.curline),
      text(" " + lbl + "  ") | color(thm.comment),
  });
}

string fmt_siz(const file_entry_t &ent) {
  if (ent.is_dir) {
    return "     -";
  }
  static constexpr char unt[] = {'B', 'K', 'M', 'G'};
  double scl = static_cast<double>(ent.size);
  size_t uid = k_zero;
  while (scl >= static_cast<double>(k_unit_div) && uid < k_three) {
    scl /= static_cast<double>(k_unit_div);
    ++uid;
  }
  char buf[k_buf_cap];
  if (uid == k_zero) {
    std::snprintf(buf, sizeof buf, "%5llu%c",
                  static_cast<unsigned long long>(ent.size), unt[k_zero]);
  } else {
    std::snprintf(buf, sizeof buf, "%5.1f%c", scl, unt[uid]);
  }
  return buf;
}

Color f_clr(const file_entry_t &ent, const theme_t &thm) {
  if (ent.is_dir) {
    return thm.cyan;
  }
  if ((ent.mode & k_exe_msk) != k_zero) {
    return thm.green;
  }
  if (!ent.name.empty() && ent.name[k_zero] == '.') {
    return thm.comment;
  }
  return thm.foreground;
}

Elements r_f_c(const file_entry_t &ent, bool cur, bool sel,
               const theme_t &thm) {
  bool par = ent.name == "..";
  string nam = ent.name + ((ent.is_dir && !par) ? "/" : "");

  Elements cls{
      text(string(cur ? "▌" : " ") + (sel ? "● " : "  ")) |
          color(sel ? thm.orange : thm.pink),
      text(nam) | color(f_clr(ent, thm)) | flex,
  };

  if (!par) {
    string sub = ent.mtime.size() >= k_five + k_five
                     ? ent.mtime.substr(k_five, k_five)
                     : ent.mtime;
    cls.push_back(text(ChModHandler::perm_string(static_cast<int>(ent.mode),
                                                 ent.is_dir)) |
                  color(thm.comment));
    cls.push_back(text(" " + fmt_siz(ent) + " ") | color(thm.yellow));
    cls.push_back(text(sub) | color(thm.comment));
    cls.push_back(text(" "));
  }
  return cls;
}

Element sty_row(Element elm, bool sel, bool cur, bool dim, const theme_t &thm) {
  if (dim) {
    elm = elm | ftxui::dim;
  }
  if (sel) {
    elm = elm | bgcolor(thm.visual);
  } else if (cur) {
    elm = elm | bgcolor(thm.curline);
  }
  if (cur) {
    elm = elm | bold | focus;
  }
  return elm;
}

Element r_f_r(const file_entry_t &ent, size_t idx, size_t cur, bool sel,
              bool dim, const theme_t &thm) {
  bool isc = idx == cur;
  Element elm = hbox(r_f_c(ent, isc, sel, thm));
  return sty_row(elm, sel, isc, dim, thm);
}

string fmt_rel_pth(const fs::path &pth, const fs::path &rot) {
  std::error_code erc;
  fs::path rel = fs::relative(pth, rot, erc);
  if (erc || rel.empty() || rel == ".") {
    return pth.lexically_normal().string();
  }
  string str = rel.generic_string();
  if (str.rfind("..", k_zero) == k_zero) {
    return pth.lexically_normal().string();
  }
  return "/" + str;
}
string k_str(sym_kind_t knd) {
  switch (knd) {
  case sym_kind_t::class_type:
    return "class";
  case sym_kind_t::struct_type:
    return "struct";
  case sym_kind_t::ns:
    return "ns";
  case sym_kind_t::method:
    return "method";
  case sym_kind_t::func:
    return "func";
  case sym_kind_t::field:
    return "field";
  case sym_kind_t::variable:
    return "var";
  case sym_kind_t::test:
    return "test";
  case sym_kind_t::enum_type:
    return "enum";
  case sym_kind_t::other:
    return "sym";
  }
  return "sym";
}
} // namespace

Element Canopeek::r_fil() {
  const auto &lst = _fmg.get_entries();
  Elements rws;

  for (size_t idx = k_zero; idx < lst.size(); ++idx) {
    const file_entry_t &ent = lst[idx];
    bool sel = i_sel(idx);
    bool par = ent.name == "..";
    bool dim =
        _cut && !par &&
        std::find(_clp.begin(), _clp.end(), ent._path.string()) != _clp.end();
    rws.push_back(r_f_r(ent, idx, _cur, sel, dim, _thm));
  }

  Element bdy = vbox(rws) | vscroll_indicator | yframe | flex;
  Element ttl = hbox({
      text(" Files ") | bold | color(_thm.purple),
      text(to_string(lst.size()) + " ") | color(_thm.comment),
  });
  return pne(ttl, bdy, _pne == Pane::Files) | flex;
}

Element Canopeek::r_met(const file_entry_t &ent) {
  auto k_v = [&](const string &fld, const string &val, Color clr) {
    return hbox({
        text(" " + pad_rgt(fld, k_ten)) | color(_thm.comment),
        text(val) | color(clr),
    });
  };
  string pth = ent._path.string();
  Elements rws;
  rws.push_back(
      k_v("name",
          ent.name == ".." ? ".. (parent)" : ent.name + (ent.is_dir ? "/" : ""),
          _thm.cyan));
  rws.push_back(
      k_v("type", ent.is_dir ? "directory" : "file", _thm.foreground));
  rws.push_back(k_v("path", pth, _thm.foreground));
  rws.push_back(text(""));
  rws.push_back(
      k_v("perms",
          ChModHandler::perm_string(static_cast<int>(ent.mode), ent.is_dir),
          _thm.green));
  rws.push_back(k_v("octal",
                    ChModHandler::mode_octal(static_cast<int>(ent.mode)),
                    _thm.green));
  rws.push_back(k_v("owner", ent.owner + ":" + ent.group, _thm.orange));
  rws.push_back(text(""));
  rws.push_back(
      k_v("items", ent.name == ".." ? "-" : to_string(ent.items), _thm.yellow));
  rws.push_back(k_v("size", ent.is_dir ? "-" : to_string(ent.size) + " bytes",
                    _thm.yellow));
  rws.push_back(k_v("modified", ent.mtime, _thm.purple));
  return vbox(rws) | flex;
}

Element Canopeek::r_sym() {
  auto syms = _fmg.get_symbols(_cur);
  if (syms.empty()) {
    string empty_msg = "No symbols available";
    if (_fmg.last_error().find("ctags") != string::npos) {
      empty_msg = _fmg.last_error();
    }
    return vbox({text(empty_msg) | color(_thm.comment)}) | flex;
  }

  constexpr size_t k_min_gap = 1U;
  constexpr size_t k_knd_pad = 8U;
  Elements rws;
  for (size_t idx = k_zero; idx < syms.size(); ++idx) {
    const symbol_t &sym = syms[idx];
    string k_lbl = k_str(sym.kind);
    size_t wdt = std::max(k_knd_pad, k_lbl.size() + k_min_gap);
    Element elm = hbox({
        text(" " + string(sym.depth * k_two, ' ')),
        text(pad_rgt(k_lbl, wdt)) | color(k_clr(sym.kind)),
        text(sym.name) | flex,
        text(to_string(sym.line) + " ") | color(_thm.comment),
    });
    if (_pne == Pane::Symbols && idx == _sym) {
      elm = elm | bgcolor(_thm.curline) | bold | focus;
    }
    rws.push_back(elm);
  }
  return vbox(rws) | vscroll_indicator | yframe | flex;
}

Element Canopeek::r_rgt() {
  const auto &lst = _fmg.get_entries();
  if (lst.empty() || _cur >= lst.size()) {
    return pne(text(" EMPTY "), filler(), false) | flex;
  }

  const file_entry_t &ent = lst[_cur];
  if (ent.is_dir) {
    Element ttl = hbox({
        text(" Details ") | bold | color(_thm.purple),
        text("  " + ent.name + (ent.name == ".." ? " " : "/ ")) |
            color(_thm.cyan),
    });
    return pne(ttl, r_met(ent), false) | flex;
  }
  Element ttl = hbox({
      text(" Symbols ") | bold | color(_thm.purple),
      text("  " + ent.name + " ") | color(_thm.cyan),
  });
  return pne(ttl, r_sym(), _pne == Pane::Symbols) | flex;
}

Element Canopeek::r_rel() {
  related_t rel = _fmg.get_related_files(_cur);
  Elements itm;
  itm.push_back(text(" RELATED") | bold | color(_thm.purple));
  itm.push_back(text("   "));

  if (rel.files.empty()) {
    itm.push_back(text("-") | color(_thm.comment));
    return hbox(itm);
  }

  fs::path rot = _fmg.get_project_root();
  string msn;

  for (const auto &fil : rel.files) {
    string nam = fmt_rel_pth(fil.path, rot);
    if (fil.exists) {
      Element eln = fil.current
                        ? (text("[" + nam + "]") | bold | color(_thm.green))
                        : (text(nam) | color(_thm.foreground));
      itm.push_back(std::move(eln));
      itm.push_back(text("   "));
    } else {
      msn += (msn.empty() ? "" : " ") + nam;
    }
  }

  if (msn.empty()) {
    itm.push_back(text("(missing: none)") | color(_thm.comment));
  } else {
    itm.push_back(text("(missing: " + msn + ")") | color(_thm.red));
  }
  return hbox(itm);
}

Element Canopeek::r_sts() {
  string bdg = "NORMAL";
  Color clr = _thm.purple;
  Elements hnt;
  auto add = [&](const string &fld, const string &lbl) {
    hnt.push_back(r_hnt(_thm, fld, lbl));
  };
  if (_mod == Mode::Visual) {
    bdg = "VISUAL";
    clr = _thm.orange;
    add("?", "help");
    add("j/k", "extend"), add("space", "keep"), add("y", "copy");
    add("m", "cut"), add("d", "delete"), add("P", "perms"),
        add("esc", "cancel");
  } else if (_mod == Mode::Prompt) {
    bdg = "PROMPT";
    clr = _thm.green;
  } else if (_mod == Mode::Perm) {
    bdg = "PERM";
    clr = _thm.pink;
  } else if (_mod == Mode::Info) {
    bdg = "INFO";
    clr = _thm.cyan;
  } else if (_pne == Pane::Symbols) {
    add("?", "help"), add("j/k", "move"), add("enter", "edit"),
        add("]/tab", "files");
  } else {
    add("?", "help"), add("]", "symbols");
    add("space", "mark"), add("v", "visual"), add("y", "copy");
    add("m", "cut"), add("p", "paste"), add("t", "related"), add("P", "perms"),
        add("i", "info"), add("q", "quit");
  }

  const auto &lst = _fmg.get_entries();
  size_t mrk = k_zero;
  for (size_t idx = k_zero; idx < lst.size(); ++idx) {
    mrk += i_sel(idx) ? k_one : k_zero;
  }

  Elements bar{
      text(" " + bdg + " ") | bold | color(_thm.ink) | bgcolor(clr),
  };
  if (!lst.empty()) {
    bar.push_back(
        text("  " + to_string(_cur + k_one) + "/" + to_string(lst.size())) |
        color(_thm.comment));
  }
  if (mrk != k_zero) {
    bar.push_back(text("  " + to_string(mrk) + " selected") |
                  color(_thm.orange));
  }
  bar.push_back(filler());
  bar.push_back(text(_msg + " ") | color(_err ? _thm.red : _thm.yellow));
  return vbox({hbox(bar), hflow(hnt)});
}

Element Canopeek::r_clp() {
  Elements itm;
  for (const string &pth : _clp) {
    fs::path fsp(pth);
    itm.push_back(text(" " + fsp.filename().string() + " "));
  }
  const string &fst = _clp.front();
  fs::path prt(fst);
  itm.push_back(filler());
  itm.push_back(text("from " + prt.parent_path().string() + " ") |
                color(_thm.comment));
  return window(text(_cut ? " Cut " : " Copied ") | bold | color(_thm.orange),
                hbox(itm) | color(_thm.foreground)) |
         color(_thm.comment);
}

Element Canopeek::r_inf() {
  const auto &lst = _fmg.get_entries();
  return vbox({
      r_met(lst[_cur]),
      separator(),
      hbox({
          r_hnt(_thm, "j/k", "browse"),
          r_hnt(_thm, "esc", "close"),
      }),
  });
}

Element Canopeek::r_p_m() {
  const auto &lst = _fmg.get_entries();
  const file_entry_t &fst = lst[_pnd.front()];
  Elements bdy;
  bdy.push_back(text(_pnd.size() == k_one ? fst.name
                                          : to_string(_pnd.size()) +
                                                " items (all get this mode)") |
                color(_thm.cyan));
  bdy.push_back(text("         read   write  exec") | color(_thm.comment));
  const char *grp[] = {"owner", "group", "others"};
  for (size_t r_i = k_zero; r_i <= k_max_row; ++r_i) {
    Elements row{
        text(pad_rgt(grp[r_i], k_eight)) | color(_thm.orange),
    };
    for (size_t c_i = k_zero; c_i <= k_max_col; ++c_i) {
      size_t sft = k_max_bit - ((r_i * k_three) + c_i);
      bool ena = (_bit & (k_one << sft)) != k_zero;
      Element cel = text(ena ? "  ●  " : "  ○  ") |
                    color(ena ? _thm.green : _thm.comment);
      if (r_i == _row && c_i == _col) {
        cel = cel | bgcolor(_thm.curline) | bold;
      }
      row.push_back(cel);
      row.push_back(text("  "));
    }
    bdy.push_back(hbox(row));
  }
  bdy.push_back(
      text(ChModHandler::mode_octal(static_cast<int>(_bit)) + "  " +
           ChModHandler::perm_string(static_cast<int>(_bit), fst.is_dir)) |
      bold | color(_thm.yellow));
  bdy.push_back(separator());
  bdy.push_back(hbox({
      r_hnt(_thm, "hjkl", "move"),
      r_hnt(_thm, "space", "toggle"),
      r_hnt(_thm, "0-7", "octal"),
  }));
  bdy.push_back(hbox({
      r_hnt(_thm, ":", "symbolic"),
      r_hnt(_thm, "enter", "apply"),
      r_hnt(_thm, "esc", "cancel"),
  }));
  return vbox(bdy);
}

Element Canopeek::r_prm() {
  string ttl = "Confirm";
  if (_knd == Prompt::Create) {
    ttl = "New";
  } else if (_knd == Prompt::Rename) {
    ttl = "Rename";
  } else if (_knd == Prompt::Chmod) {
    ttl = "Permissions";
  }
  Elements bdy;
  bdy.push_back(text(p_lbl()) | color(_thm.foreground));
  if (_knd != Prompt::Delete) {
    bdy.push_back(hbox({text("❯ ") | color(_thm.pink), text(_buf), text("█")}));
  }
  bdy.push_back(separator());
  bdy.push_back(hbox({
      r_hnt(_thm, _knd == Prompt::Delete ? "y" : "enter", "confirm"),
      r_hnt(_thm, "esc", "cancel"),
  }));
  return window(text(" " + ttl + " ") | bold | color(_thm.pink),
                vbox(bdy) | color(_thm.foreground)) |
         color(_thm.purple) | size(WIDTH, GREATER_THAN, k_min_wdt) |
         bgcolor(_thm.background) | clear_under | center;
}

Element Canopeek::r_hlp() {
  Element cls = hbox({
      r_h_c(kNavigationHelp, _thm),
      separator(),
      r_h_c(kFileHelp, _thm),
  });
  return window(text(" Help (? or esc closes) ") | bold | color(_thm.pink),
                std::move(cls)) |
         color(_thm.purple) | bgcolor(_thm.background) | clear_under | center;
}

Element Canopeek::r_mdl() {
  if (_mod == Mode::Info) {
    return window(text(" File info ") | bold | color(_thm.pink),
                  r_inf() | color(_thm.foreground)) |
           color(_thm.purple) | ftxui::size(WIDTH, GREATER_THAN, k_min_wdt) |
           bgcolor(_thm.background) | clear_under | center;
  }
  if (_mod == Mode::Perm) {
    return window(text(" Permissions ") | bold | color(_thm.pink),
                  r_p_m() | color(_thm.foreground)) |
           color(_thm.purple) | ftxui::size(WIDTH, GREATER_THAN, k_min_wdt) |
           bgcolor(_thm.background) | clear_under | center;
  }
  return r_prm();
}

Element Canopeek::r_all() {
  c_cur();
  Element hdr = hbox({
      text(" canopeek ") | bold | color(_thm.ink) | bgcolor(_thm.purple),
      text("  " + _fmg.current_directory().string()) | color(_thm.cyan),
  });
  Element bas = vbox({
      hdr,
      hbox({r_fil(), r_rgt()}) | flex,
      r_rel(),
      _clp.empty() ? emptyElement() : r_clp(),
      r_sts(),
  });
  if (_mod == Mode::Prompt || _mod == Mode::Perm || _mod == Mode::Info) {
    bas = dbox({bas, r_mdl()});
  }
  if (_hlp) {
    bas = dbox({bas, r_hlp()});
  }
  return bas | color(_thm.foreground) | bgcolor(_thm.background);
}

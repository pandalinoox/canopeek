#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

#include <algorithm>
#include <ftxui/component/component.hpp>

using namespace CanopeekConstants;

namespace {

size_t apl_stp(size_t val, int dlt, size_t max) {
  if (dlt < static_cast<int>(k_zero)) {
    size_t stp = static_cast<size_t>(-dlt);
    return val > stp ? val - stp : k_zero;
  }
  size_t stp = static_cast<size_t>(dlt);
  return std::min(val + stp, max);
}

} // namespace

Color extract_color(uint32_t hex) {
  using namespace ColorConstants;

  uint8_t red = static_cast<uint8_t>((hex >> RED_SHIFT) & CHANNEL_MASK);
  uint8_t grn = static_cast<uint8_t>((hex >> GREEN_SHIFT) & CHANNEL_MASK);
  uint8_t blu = static_cast<uint8_t>((hex >> BLUE_SHIFT) & CHANNEL_MASK);

  return Color::RGB(red, grn, blu);
}

theme_t theme_t::dracula(bool trn) {
  theme_t val;

  val.ink = extract_color(DraculaColors::BACKGROUND);
  val.background = trn ? Color(Color::Default) : val.ink;
  val.curline = extract_color(DraculaColors::CURRENT_LINE);
  val.visual = extract_color(DraculaColors::VISUAL);
  val.foreground = extract_color(DraculaColors::FOREGROUND);
  val.comment = extract_color(DraculaColors::COMMENT);

  val.cyan = extract_color(DraculaColors::CYAN);
  val.green = extract_color(DraculaColors::GREEN);
  val.orange = extract_color(DraculaColors::ORANGE);
  val.pink = extract_color(DraculaColors::PINK);
  val.purple = extract_color(DraculaColors::PURPLE);
  val.red = extract_color(DraculaColors::RED);
  val.yellow = extract_color(DraculaColors::YELLOW);

  return val;
}

Canopeek::Canopeek(FileManager &fmg, file_manager_config_t cfg, theme_t thm)
    : _fmg(fmg), _cfg(std::move(cfg)), _thm(thm) {}

void Canopeek::run() {
  auto rnd = Renderer([&] { return r_all(); });
  auto app = CatchEvent(rnd, [&](Event evt) { return on_evt(std::move(evt)); });
  _scr.Loop(app);
}

void Canopeek::s_msg(const string &msg, bool err) {
  _msg = msg;
  _err = err;
}

size_t Canopeek::fnd_idx(const string &nam) const {
  const auto &lst = _fmg.get_entries();
  for (size_t idx = k_zero; idx < lst.size(); ++idx) {
    if (lst[idx].name == nam) {
      return idx;
    }
  }
  return lst.size();
}

void Canopeek::c_cur() {
  size_t cnt = _fmg.get_entries().size();
  if (cnt == k_zero) {
    _cur = k_zero;
    return;
  }
  if (_cur >= cnt) {
    _cur = cnt - k_one;
  }
}

void Canopeek::m_cur(int dlt) {
  if (_pne == Pane::Files) {
    size_t cnt = _fmg.get_entries().size();
    if (cnt == k_zero) {
      return;
    }
    _cur = apl_stp(_cur, dlt, cnt - k_one);
    _sym = k_zero;
    return;
  }
  size_t cnt = _fmg.get_symbols(_cur).size();
  if (cnt == k_zero) {
    return;
  }
  _sym = apl_stp(_sym, dlt, cnt - k_one);
}

void Canopeek::g_idx(int idx) {
  if (_pne == Pane::Files) {
    size_t cnt = _fmg.get_entries().size();
    if (cnt == k_zero) {
      return;
    }
    size_t tgt =
        idx < static_cast<int>(k_zero) ? cnt - k_one : static_cast<size_t>(idx);
    _cur = std::min(tgt, cnt - k_one);
    _sym = k_zero;
    return;
  }
  size_t cnt = _fmg.get_symbols(_cur).size();
  if (cnt == k_zero) {
    return;
  }
  size_t tgt =
      idx < static_cast<int>(k_zero) ? cnt - k_one : static_cast<size_t>(idx);
  _sym = std::min(tgt, cnt - k_one);
}

void Canopeek::t_pne() {
  if (_pne == Pane::Files) {
    const auto &lst = _fmg.get_entries();
    if (_cur < lst.size() && !lst[_cur].is_dir &&
        !_fmg.get_symbols(_cur).empty()) {
      _pne = Pane::Symbols;
      _mod = Mode::Normal;
    } else {
      s_msg("no symbols here");
    }
  } else {
    _pne = Pane::Files;
  }
}

void Canopeek::t_vis() {
  if (_pne != Pane::Files) {
    return;
  }
  if (_mod == Mode::Visual) {
    _mod = Mode::Normal;
  } else {
    _mod = Mode::Visual;
    _anc = _cur;
  }
}

void Canopeek::go_up() {
  fs::path pth = fs::current_path();
  string dnm = pth.filename().string();
  if (_fmg.go_parent()) {
    size_t pos = fnd_idx(dnm);
    const auto &lst = _fmg.get_entries();
    _cur = pos < lst.size() ? pos : k_zero;
    _sym = k_zero;
    _mrk.clear();
    _mod = Mode::Normal;
    _pne = Pane::Files;
  } else {
    s_msg(_fmg.last_error(), true);
  }
}

void Canopeek::act() {
  const auto &lst = _fmg.get_entries();
  if (lst.empty() || _cur >= lst.size()) {
    return;
  }
  if (_pne == Pane::Symbols) {
    o_sym();
    return;
  }
  const file_entry_t &ent = lst[_cur];
  if (ent.is_dir) {
    if (_fmg.enter_directory(_cur)) {
      _mrk.clear();
      _cur = k_zero;
      _sym = k_zero;
      _mod = Mode::Normal;
    } else {
      s_msg(_fmg.last_error(), true);
    }
  } else {
    bool res = false;
    open_editor_arg_t oe_args = {_cur, k_zero};
    _scr.WithRestoredIO([&] { res = _fmg.open_in_editor(oe_args); })();
    string loc = ent.name + ":0";
    s_msg(res ? "opened " + loc : _fmg.last_error(), !res);
  }
}

void Canopeek::o_sym() {
  auto syms = _fmg.get_symbols(_cur);
  if (_sym >= syms.size()) {
    return;
  }
  size_t lin = syms[_sym].line;
  bool res = false;
  open_editor_arg_t oe_args = {_cur, lin};
  _scr.WithRestoredIO([&] { res = _fmg.open_in_editor(oe_args); })();
  const auto &lst = _fmg.get_entries();
  string nam = _cur < lst.size() ? lst[_cur].name : string();
  string loc = nam + ":" + to_string(lin);
  s_msg(res ? "opened " + loc : _fmg.last_error(), !res);
}

Element Canopeek::pne(Element ttl, Element bdy, bool fcs) {
  return window(std::move(ttl), std::move(bdy) | color(_thm.foreground)) |
         color(fcs ? _thm.pink : _thm.comment);
}

Color Canopeek::k_clr(sym_kind_t knd) const {
  switch (knd) {
  case sym_kind_t::class_type:
    return _thm.cyan;
  case sym_kind_t::struct_type:
    return _thm.purple;
  case sym_kind_t::ns:
    return _thm.pink;
  case sym_kind_t::method:
    return _thm.green;
  case sym_kind_t::func:
    return _thm.cyan;
  case sym_kind_t::field:
    return _thm.orange;
  case sym_kind_t::variable:
    return _thm.yellow;
  case sym_kind_t::test:
    return _thm.pink;
  case sym_kind_t::enum_type:
    return _thm.purple;
  case sym_kind_t::other:
    return _thm.foreground;
  }
  return _thm.foreground;
}

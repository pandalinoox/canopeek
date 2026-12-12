#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

#include <algorithm>

using namespace CanopeekConstants;

bool Canopeek::on_evt(Event evt) {
  if (_hlp) {
    return e_hlp(evt);
  }
  if (_mod == Mode::Prompt) {
    return e_p_m(evt);
  }
  if (_mod == Mode::Perm) {
    return e_prm(evt);
  }
  if (_mod == Mode::Info) {
    return e_inf(evt);
  }

  _msg.clear();
  _err = false;

  if (e_nav(evt)) {
    return true;
  }
  if (_pne != Pane::Files) {
    return false;
  }
  return e_fil(evt);
}

bool Canopeek::e_inf(Event &evt) {
  if (evt == Event::Escape || evt == Event::Character('i') ||
      evt == Event::Character('q')) {
    _mod = Mode::Normal;
  } else if (evt == Event::Character('j') || evt == Event::ArrowDown) {
    m_cur(static_cast<int>(k_one));
  } else if (evt == Event::Character('k') || evt == Event::ArrowUp) {
    m_cur(-static_cast<int>(k_one));
  }
  return true;
}

bool Canopeek::e_hlp(Event &evt) {
  if (evt == Event::Escape || evt == Event::Character('?') ||
      evt == Event::Character('q')) {
    _hlp = false;
  }
  return true;
}

bool Canopeek::e_cur(Event &evt) {
  if (evt == Event::Character('j') || evt == Event::ArrowDown) {
    m_cur(static_cast<int>(k_one));
  } else if (evt == Event::Character('k') || evt == Event::ArrowUp) {
    m_cur(-static_cast<int>(k_one));
  } else if (evt == Event::Character('g')) {
    g_idx(static_cast<int>(k_zero));
  } else if (evt == Event::Character('G')) {
    g_idx(-static_cast<int>(k_one));
  } else {
    return false;
  }
  return true;
}

void Canopeek::on_esc() {
  if (_mod == Mode::Visual) {
    _mod = Mode::Normal;
  } else if (_pne == Pane::Files) {
    if (_mrk.empty()) {
      _clp.clear();
    }
    _mrk.clear();
  } else {
    _pne = Pane::Files;
  }
}

bool Canopeek::e_nav(Event &evt) {
  if (e_cur(evt)) {
    return true;
  }
  if (evt == Event::Character('q')) {
    _scr.ExitLoopClosure()();
  } else if (evt == Event::Character('?')) {
    _hlp = true;
  } else if (evt == Event::Tab || evt == Event::Character(']')) {
    t_pne();
  } else if (evt == Event::Escape) {
    on_esc();
  } else if (evt == Event::Character('l') || evt == Event::Return ||
             evt == Event::ArrowRight) {
    act();
  } else if (evt == Event::Character('h') || evt == Event::Backspace ||
             evt == Event::ArrowLeft) {
    if (_pne == Pane::Files) {
      go_up();
    } else {
      _pne = Pane::Files;
    }
  } else if (evt == Event::Character('t')) {
    cyc();
  } else {
    return false;
  }
  return true;
}

bool Canopeek::e_fil(Event &evt) {
  const auto &lst = _fmg.get_entries();
  if (evt == Event::Character('i')) {
    if (!lst.empty()) {
      _mod = Mode::Info;
    }
    return true;
  }
  if (evt == Event::Character(' ')) {
    if (_mod == Mode::Visual) {
      for (size_t idx : sel()) {
        _mrk.insert(lst[idx].name);
      }
      _mod = Mode::Normal;
      return true;
    }
    if (lst.empty() || _cur >= lst.size()) {
      return true;
    }
    const string &nam = lst[_cur].name;
    if (nam != ".." && _mrk.erase(nam) == k_zero) {
      _mrk.insert(nam);
    }
    m_cur(static_cast<int>(k_one));
    return true;
  }
  if (evt == Event::Character('v')) {
    t_vis();
    return true;
  }
  if (evt == Event::Character('y')) {
    ynk(false);
    return true;
  }
  if (evt == Event::Character('m')) {
    ynk(true);
    return true;
  }
  if (evt == Event::Character('d')) {
    b_prm(Prompt::Delete);
    return true;
  }
  if (evt == Event::Character('a')) {
    b_prm(Prompt::Create);
    return true;
  }
  if (evt == Event::Character('r')) {
    b_prm(Prompt::Rename);
    return true;
  }
  if (evt == Event::Character('P')) {
    b_prm();
    return true;
  }
  if (evt == Event::Character('p')) {
    pst();
    return true;
  }
  if (evt != Event::Character('T')) {
    return false;
  }
  size_t cnt = _fmg.create_related_files(_cur);
  string sts = cnt > k_zero ? "created " + to_string(cnt) + " related file(s)"
                            : _fmg.last_error();
  s_msg(sts, cnt <= k_zero);
  return true;
}

void Canopeek::b_prm(Prompt p_k) {
  vector<size_t> idc;
  if (p_k != Prompt::Create) {
    idc = sel();
    if (idc.empty()) {
      s_msg("nothing selected", true);
      return;
    }
    if (p_k == Prompt::Rename && idc.size() != k_one) {
      s_msg("rename works on one file at a time", true);
      return;
    }
  }
  _pnd = std::move(idc);
  _buf.clear();
  const auto &lst = _fmg.get_entries();
  if (p_k == Prompt::Rename && _pnd.front() < lst.size()) {
    _buf = lst[_pnd.front()].name;
  }
  if (p_k == Prompt::Chmod && _pnd.size() == k_one &&
      _pnd.front() < lst.size()) {
    _buf = ChModHandler::mode_octal(static_cast<int>(lst[_pnd.front()].mode));
  }
  _knd = p_k;
  _mod = Mode::Prompt;
}

void Canopeek::c_prm() {
  _mod = Mode::Normal;
  _knd = Prompt::None;
  _buf.clear();
  _pnd.clear();
}

string Canopeek::p_lbl() const {
  const auto &lst = _fmg.get_entries();
  string tgt = _pnd.size() == k_one && !lst.empty() && _pnd.front() < lst.size()
                   ? lst[_pnd.front()].name
                   : to_string(_pnd.size()) + " items";

  switch (_knd) {
  case Prompt::Create:
    return "new (end with / for folder): ";
  case Prompt::Rename:
    return "rename to: ";
  case Prompt::Chmod:
    return "chmod " + tgt + " (644 | u+x,g-w): ";
  case Prompt::Delete:
    return "delete " + tgt + "? (y/n) ";
  default:
    return "";
  }
}

bool Canopeek::e_p_m(Event &evt) {
  if (evt == Event::Escape) {
    c_prm();
    return true;
  }
  if (_knd == Prompt::Delete) {
    if (evt == Event::Character('y') || evt == Event::Character('Y')) {
      s_prm();
    } else if (evt.is_character() || evt == Event::Return) {
      c_prm();
    }
    return true;
  }
  if (evt == Event::Return) {
    s_prm();
    return true;
  }
  if (evt == Event::Backspace) {
    if (!_buf.empty()) {
      _buf.pop_back();
    }
    return true;
  }
  if (evt.is_character()) {
    _buf += evt.character();
    return true;
  }
  return true;
}

void Canopeek::s_prm() {
  Prompt p_k = _knd;
  string inp = _buf;
  vector<size_t> idc = _pnd;
  c_prm();

  bool okc = true;
  string sts;

  switch (p_k) {
  case Prompt::Create:
    okc = s_crt(inp, sts);
    break;
  case Prompt::Rename:
    okc = s_rnm(idc.front(), inp, sts);
    break;
  case Prompt::Chmod:
    okc = s_chm(idc, inp, sts);
    break;
  case Prompt::Delete:
    okc = s_del(idc, sts);
    break;
  default:
    return;
  }

  if (okc && p_k != Prompt::Chmod && p_k != Prompt::Create) {
    _mrk.clear();
  }
  c_cur();
  _sym = k_zero;
  s_msg(okc ? sts : _fmg.last_error(), !okc);
}

bool Canopeek::s_crt(const string &inp, string &sts) {
  if (!_fmg.create_entry(inp)) {
    return false;
  }
  string nam = inp;
  while (!nam.empty() && (nam.back() == '/' || nam.back() == ' ')) {
    nam.pop_back();
  }
  size_t pos = fnd_idx(nam);
  if (pos < _fmg.get_entries().size()) {
    _cur = pos;
  }
  sts = "created " + inp;
  return true;
}

bool Canopeek::s_rnm(size_t idx, const string &inp, string &sts) {
  if (!_fmg.rename_entry(idx, inp)) {
    return false;
  }
  size_t pos = fnd_idx(inp);
  if (pos < _fmg.get_entries().size()) {
    _cur = pos;
  }
  sts = "renamed -> " + inp;
  return true;
}

bool Canopeek::s_chm(const vector<size_t> &idc, const string &inp,
                     string &sts) {
  unsigned int raw = k_zero;
  for (char chr : inp) {
    if (chr < k_oct_min || chr > k_oct_max) {
      raw = static_cast<unsigned int>(
          fs::perms::owner_read | fs::perms::owner_write |
          fs::perms::group_read | fs::perms::others_read);
      break;
    }
    raw = (raw * static_cast<unsigned int>(k_oct_bas)) +
          static_cast<unsigned int>(chr - k_oct_min);
  }
  fs::perms prm = static_cast<fs::perms>(raw & k_prm_msk);
  if (!_fmg.change_modification(idc, prm)) {
    return false;
  }
  sts = "chmod " + inp + " on " + to_string(idc.size());
  return true;
}

bool Canopeek::s_del(vector<size_t> idc, string &sts) {
  std::sort(idc.rbegin(), idc.rend());
  for (size_t idx : idc) {
    if (!_fmg.remove_entry(idx)) {
      return false;
    }
  }
  sts = "deleted " + to_string(idc.size());
  return true;
}

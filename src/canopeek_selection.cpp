#include "canopeek/canopeek.hpp"
#include "canopeek/constants.hpp"

#include <algorithm>

using namespace CanopeekConstants;

vector<size_t> Canopeek::sel() const {
  const auto &lst = _fmg.get_entries();
  vector<size_t> out;
  for (size_t idx = k_zero; idx < lst.size(); ++idx) {
    if (i_sel(idx)) {
      out.push_back(idx);
    }
  }
  if (out.empty() && _cur < lst.size() && lst[_cur].name != "..") {
    out.push_back(_cur);
  }
  return out;
}

bool Canopeek::i_sel(size_t idx) const {
  if (_mod == Mode::Prompt || _mod == Mode::Perm) {
    return std::find(_pnd.begin(), _pnd.end(), idx) != _pnd.end();
  }
  const auto &lst = _fmg.get_entries();
  if (idx >= lst.size()) {
    return false;
  }
  const string &nam = lst[idx].name;
  if (nam == "..") {
    return false;
  }
  if (_mrk.contains(nam)) {
    return true;
  }
  size_t lo_i = std::min(_anc, _cur);
  size_t hi_i = std::max(_anc, _cur);
  return _mod == Mode::Visual && idx >= lo_i && idx <= hi_i;
}

void Canopeek::ynk(bool cut) {
  const vector<size_t> idc = sel();
  if (idc.empty()) {
    s_msg("nothing selected", true);
    return;
  }
  _clp.clear();
  const auto &lst = _fmg.get_entries();
  for (size_t idx : idc) {
    if (idx >= lst.size()) {
      continue;
    }
    bool okc = cut ? _fmg.move_entries(idx) : _fmg.copy_entries(idx);
    if (!okc) {
      s_msg(_fmg.last_error(), true);
      return;
    }
    _clp.push_back(lst[idx]._path.string());
  }
  _cut = cut;
  _mrk.clear();
  _mod = Mode::Normal;
  s_msg(string(cut ? "cut " : "copied ") + to_string(idc.size()) +
            ", browse and press p",
        false);
}

void Canopeek::pst() {
  if (_clp.empty()) {
    s_msg("clipboard is empty", true);
    return;
  }
  _mod = Mode::Normal;
  bool okc = _fmg.paste_entries();
  size_t cnt = _clp.size();
  if (okc) {
    _clp.clear();
    _cut = false;
  }
  _mrk.clear();
  c_cur();
  s_msg(okc ? "pasted " + to_string(cnt) : _fmg.last_error(), !okc);
}

void Canopeek::cyc() {
  size_t next_idx = k_zero;

  if (_fmg.cycle_related_file(_cur, next_idx)) {
    _cur = next_idx;
    _sym = k_zero;
    _mod = Mode::Normal;
    return;
  }

  s_msg("no other related file");
}

void Canopeek::b_prm() {
  _pnd = sel();
  if (_pnd.empty()) {
    s_msg("nothing selected", true);
    return;
  }
  const auto &lst = _fmg.get_entries();
  _bit = static_cast<size_t>(k_prm_msk) &
         static_cast<size_t>(lst[_pnd.front()].mode);
  _row = k_zero;
  _col = k_zero;
  _mod = Mode::Perm;
}

bool Canopeek::e_prm(Event &evt) {
  if (evt == Event::Escape || evt == Event::Character('q')) {
    c_prm();
  } else if (evt == Event::Character('j') || evt == Event::ArrowDown) {
    _row = std::min(_row + k_one, k_max_row);
  } else if (evt == Event::Character('k') || evt == Event::ArrowUp) {
    _row = _row > k_zero ? _row - k_one : k_zero;
  } else if (evt == Event::Character('l') || evt == Event::ArrowRight) {
    _col = std::min(_col + k_one, k_max_col);
  } else if (evt == Event::Character('h') || evt == Event::ArrowLeft) {
    _col = _col > k_zero ? _col - k_one : k_zero;
  } else if (evt == Event::Character(' ')) {
    size_t sft = k_max_bit - ((_row * k_three) + _col);
    _bit ^= (k_one << sft);
  } else if (evt == Event::Character(':')) {
    _knd = Prompt::Chmod;
    _buf.clear();
    _mod = Mode::Prompt;
  } else if (evt == Event::Return) {
    _knd = Prompt::Chmod;
    _buf = ChModHandler::mode_octal(static_cast<int>(_bit));
    s_prm();
  } else if (evt.is_character()) {
    char chr = evt.character()[k_zero];
    if (chr >= k_oct_min && chr <= k_oct_max) {
      size_t dgt = static_cast<size_t>(chr - k_oct_min);
      _bit = ((_bit << k_oct_shf) | dgt) & static_cast<size_t>(k_prm_msk);
    }
  }
  return true;
}

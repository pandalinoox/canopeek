#pragma once

#include "canopeek/file_manager.hpp"

#include <cstddef>
#include <cstdint>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>
#include <ftxui/screen/color.hpp>

#include <set>
#include <string>
#include <vector>

using namespace std;
using namespace ftxui;

/**
 * @brief Color palette used to render Canopeek panes, highlights, and status
 * text.
 */
struct theme_t {
  Color background, curline, visual, foreground, comment, ink;
  Color cyan, green, orange, pink, purple, red, yellow;

  /**
   * @brief Constructs a Dracula-inspired color theme.
   *
   * @param[in] trn When true, uses terminal default background instead of an
   *            opaque fill.
   * @return Initialized theme instance.
   */
  static theme_t dracula(bool trn = true);
};

/**
 * @brief Interactive terminal UI layered over FileManager.
 *
 * Renders the file listing, detail or symbol view, related-file summary,
 * clipboard bar, status line, and modal dialogs while delegating file
 * operations, symbol extraction, related-file resolution/creation, and editor
 * launch to FileManager.
 */
class Canopeek {
public:
  /**
   * @brief Constructs the UI controller with a mutable FileManager reference.
   *
   * @param[in] fmg FileManager instance providing entries and file operations.
   * @param[in] cfg File manager configuration values.
   * @param[in] thm Color theme applied during rendering.
   */
  Canopeek(FileManager &fmg,
           file_manager_config_t cfg = file_manager_config_t(),
           theme_t thm = theme_t::dracula());

  /**
   * @brief Starts the full-screen FTXUI event loop until quit.
   */
  void run();

private:
  enum class Pane : uint8_t { Files, Symbols };
  enum class Mode : uint8_t { Normal, Visual, Prompt, Perm, Info };
  enum class Prompt : uint8_t { None, Create, Rename, Chmod, Delete };

  FileManager &_fmg;
  file_manager_config_t _cfg;
  theme_t _thm;
  ScreenInteractive _scr = ScreenInteractive::Fullscreen();

  Pane _pne = Pane::Files;
  Mode _mod = Mode::Normal;
  Prompt _knd = Prompt::None;

  size_t _cur{};
  size_t _sym{};
  size_t _anc{};

  vector<size_t> _pnd;
  vector<string> _clp;
  bool _cut = false;
  string _buf;
  string _msg;
  bool _err = false;

  set<string> _mrk;
  size_t _bit{}, _row{}, _col{};
  bool _hlp = false;

  /**
  - @brief Finds the index of the entry matching @p nam in the current listing.
     *
  - @param[in] nam Entry name to locate.
  - @return Matching entry index, or entries size if not found.
     */
  size_t fnd_idx(const string &nam) const;

  /**
   * @brief Copies or cuts selected entries into the clipboard.
   *
   * @param[in] cut True to mark entries for moving on paste, false to copy.
   */
  void ynk(bool cut);

  /**
   * @brief Pastes clipboard entries through FileManager and updates status.
   */
  void pst();

  /**
   * @brief Cycles to the next related file or reports if none is available.
   */
  void cyc();

  /**
   * @brief Renders the active clipboard bar when entries are queued.
   *
   * @return Clipboard summary element.
   */
  Element r_clp();

  /**
   * @brief Opens the permission editor modal for the current selection.
   */
  void b_prm();

  /**
   * @brief Handles key events while the permission modal is active.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool e_prm(Event &evt);

  /**
   * @brief Renders the active modal dialog for the current mode.
   *
   * @return Active modal element.
   */
  Element r_mdl();

  /**
   * @brief Renders metadata details for the active file entry.
   *
   * @return Info modal element.
   */
  Element r_inf();

  /**
   * @brief Renders the 3x3 permission bit grid modal.
   *
   * @return Permission modal element.
   */
  Element r_p_m();

  /**
   * @brief Renders the text or confirmation prompt modal.
   *
   * @return Prompt modal element.
   */
  Element r_prm();

  /**
   * @brief Renders the keybind help modal overlay.
   *
   * @return Help modal element.
   */
  Element r_hlp();

  /**
   * @brief Dispatches top-level UI events across modals, navigation, and files.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool on_evt(Event evt);

  /**
   * @brief Handles key events while the info modal is displayed.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool e_inf(Event &evt);

  /**
   * @brief Handles key events while the help modal is displayed.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool e_hlp(Event &evt);

  /**
   * @brief Handles shared navigation and mode keys across panes.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool e_nav(Event &evt);

  /**
   * @brief Handles cursor movement keys in the active pane.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when a cursor key was handled.
   */
  bool e_cur(Event &evt);

  /**
   * @brief Clears visual mode, marks/clipboard, or returns from Symbols pane.
   */
  void on_esc();

  /**
   * @brief Handles file-pane actions including create, rename, delete, and
   * paste.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool e_fil(Event &evt);

  /**
   * @brief Handles key events while a prompt modal is open.
   *
   * @param[in] evt Input event from FTXUI.
   * @return True when consumed.
   */
  bool e_p_m(Event &evt);

  /**
   * @brief Moves the active pane cursor by a signed step count.
   *
   * @param[in] dlt Signed offset applied to the current cursor.
   */
  void m_cur(int dlt);

  /**
   * @brief Moves the active pane cursor to a target index or end when negative.
   *
   * @param[in] idx Target index or negative sentinel for the last item.
   */
  void g_idx(int idx);

  /**
   * @brief Enters a directory or opens the active file in the configured
   * editor.
   */
  void act();

  /**
   * @brief Opens the selected symbol's file and line in the configured editor.
   */
  void o_sym();

  /**
   * @brief Navigates to the parent directory via FileManager::go_parent.
   */
  void go_up();

  /**
   * @brief Toggles focus between Files and Symbols panes when symbols exist.
   */
  void t_pne();

  /**
   * @brief Toggles Visual selection mode in the Files pane.
   */
  void t_vis();

  /**
   * @brief Collects selected entry indices or falls back to the current cursor.
   *
   * @return Vector of selected entry indices in _fmg.get_entries().
   */
  vector<size_t> sel() const;

  /**
   * @brief Checks whether entry index @p idx is selected or pending.
   *
   * @param[in] idx Entry index in _fmg.get_entries().
   * @return True if selected.
   */
  bool i_sel(size_t idx) const;

  /**
   * @brief Prepares and opens a prompt modal for the specified action.
   *
   * @param[in] p_k Prompt action kind.
   */
  void b_prm(Prompt p_k);

  /**
   * @brief Submits the active prompt action to FileManager and updates status.
   */
  void s_prm();

  /**
   * @brief Creates a file or directory from user input.
   *
   * @param[in] inp Requested entry name.
   * @param[out] sts Status message on success.
   * @return True on success.
   */
  bool s_crt(const string &inp, string &sts);

  /**
   * @brief Renames the entry at @p idx to @p inp.
   *
   * @param[in] idx Target entry index.
   * @param[in] inp New entry name.
   * @param[out] sts Status message on success.
   * @return True on success.
   */
  bool s_rnm(size_t idx, const string &inp, string &sts);

  /**
   * @brief Applies parsed permission bits to all entries in @p idc.
   *
   * @param[in] idc Target entry indices.
   * @param[in] inp Octal or symbolic mode string.
   * @param[out] sts Status message on success.
   * @return True on success.
   */
  bool s_chm(const vector<size_t> &idc, const string &inp, string &sts);

  /**
   * @brief Removes entries in @p idc from highest index to lowest.
   *
   * @param[in] idc Target entry indices.
   * @param[out] sts Status message on success.
   * @return True on success.
   */
  bool s_del(vector<size_t> idc, string &sts);

  /**
   * @brief Resets modal state back to Normal mode.
   */
  void c_prm();

  /**
   * @brief Builds the prompt label for the active prompt kind.
   *
   * @return Prompt label string.
   */
  string p_lbl() const;

  /**
   * @brief Sets the status line message and error styling flag.
   *
   * @param[in] msg Message text.
   * @param[in] err True to color as an error.
   */
  void s_msg(const string &msg, bool err = false);

  /**
   * @brief Clamps _cur within the bounds of _fmg.get_entries().
   */
  void c_cur();

  /**
   * @brief Renders the full screen layout.
   *
   * @return Root FTXUI element.
   */
  Element r_all();

  /**
   * @brief Renders the Files pane list.
   *
   * @return Files pane element.
   */
  Element r_fil();

  /**
   * @brief Renders the right pane (directory details or file symbols).
   *
   * @return Right pane element.
   */
  Element r_rgt();

  /**
   * @brief Renders the Symbols pane view.
   *
   * @return Symbols pane element.
   */
  Element r_sym();

  /**
   * @brief Renders metadata rows for @p ent.
   *
   * @param[in] ent File entry to inspect.
   * @return Metadata element.
   */
  Element r_met(const file_entry_t &ent);

  /**
   * @brief Renders related-file status for the active entry.
   *
   * @return Related files bar element.
   */
  Element r_rel();

  /**
   * @brief Renders the bottom mode, counter, message, and key hint bar.
   *
   * @return Status bar element.
   */
  Element r_sts();

  /**
   * @brief Wraps @p bdy in a bordered window with focus color.
   *
   * @param[in] ttl Title element.
   * @param[in] bdy Body element.
   * @param[in] fcs True when focused.
   * @return Bordered pane element.
   */
  Element pne(Element ttl, Element bdy, bool fcs);

  /**
  - @brief Returns the theme color for a symbol kind.
     *
  - @param[in] knd Symbol kind enum value.
  - @return Mapped theme color.
     */
  Color k_clr(sym_kind_t knd) const;
};

/**
 * @brief Converts a 24-bit RGB hex integer into an FTXUI RGB Color.
 *
 * @param[in] hex Packed RGB value (0xRRGGBB).
 * @return FTXUI Color instance.
 */
Color extract_color(uint32_t hex);

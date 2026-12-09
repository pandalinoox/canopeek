#pragma once

#include "canopeek/file_manager.hpp"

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
 * @brief Color palette used by every Canopeek widget.
 *
 * Holds the base UI colors (background, current line, visual selection,
 * foreground, comment) and the accent colors used for focus, symbol kinds and
 * status messages.
 */
struct theme_t {
  Color background, curline, visual, foreground, comment, ink;
  Color cyan, green, orange, pink, purple, red, yellow;

  /**
   * @brief Builds the Dracula palette.
   *
   * @p ink is always the solid Dracula background color, so it can be used as
   * text color on top of colored fills. @p background follows the
   * @p transparent flag.
   *
   * @param[in] transparent If true, @p background is the terminal's default
   *            color so the terminal's own background shows through. If
   *            false, it is the solid Dracula background.
   * @return The fully populated theme.
   */
  static theme_t dracula(bool transparent = true);
};

/**
 * @brief Full-screen terminal file manager with a symbol browser.
 *
 * Shows a two-pane interface: a file listing for the current directory
 * (Files pane) and the symbols of the file under the cursor (Symbols pane).
 * Supports vim-style navigation, marking and visual selection, copy / cut /
 * paste, create, rename, delete, permission editing, related-file (source,
 * header, test) cycling and creation, and opening a symbol in an external
 * editor. All filesystem work is delegated to the FileManager.
 */
class Canopeek {
public:
  /**
   * @brief Creates the application.
   *
   * @param[in] fmg File manager that provides the entries and performs all
   *            file operations. Stored by reference, so it must outlive this
   *            object.
   * @param[in] cfg Configuration, mainly the editor command used to open
   *            files.
   * @param[in] theme Color palette used for rendering.
   */
  Canopeek(FileManager &fmg,
           file_manager_config_t cfg = file_manager_config_t(),
           theme_t theme = theme_t::dracula());

  /**
   * @brief Runs the interactive UI.
   *
   * Takes over the terminal in full-screen mode and blocks until the user
   * quits (q).
   */
  void run();

private:
  enum class Pane : uint8_t { Files, Symbols };
  enum class Mode : uint8_t { Normal, Visual, Prompt, Perm, Info };
  enum class Prompt : uint8_t { None, Create, Rename, Chmod, Delete };

  FileManager &_file_manager;
  file_manager_config_t _cfg;
  theme_t _theme;
  ScreenInteractive _screen = ScreenInteractive::Fullscreen();

  Pane _pane = Pane::Files;
  Mode _mode = Mode::Normal;
  Prompt _prompt_kind = Prompt::None;

  int _cursor{};
  int _sym_cursor{};
  int _anchor{};

  vector<int> _pending;
  vector<string> _clipboard;
  bool _clipboard_move = false;
  string _prompt_buf;
  string _message;
  bool _message_is_error = false;

  set<string> _marks;
  int _perm_bits{}, _perm_row{}, _perm_col{};
  bool _show_help = false;

  /**
   * @brief Copies or cuts the current selection to the clipboard.
   *
   * Stores the full path of every selected entry, clears marks and returns to
   * Normal mode. Reports an error message if nothing is selected.
   *
   * @param[in] cut If true the entries are moved on paste, otherwise copied.
   */
  void yank(bool cut);

  /**
   * @brief Pastes the clipboard into the current directory.
   *
   * Each clipboard path is pasted independently. After a cut-paste only the
   * paths that failed stay in the clipboard, so they can be retried. Clears
   * marks and sets a status message with the number pasted, or the last
   * error if any paste failed.
   */
  void paste();

  /**
   * @brief Jumps the cursor to the next existing related file.
   *
   * Starting after the current file in the related-file order (for example
   * header, source, test), wraps around and selects the first related file
   * that exists and is listed in the current directory. Sets a hint message
   * if there is no other related file.
   */
  void cycle_related();

  /**
   * @brief Renders the clipboard summary.
   *
   * @return Element describing what is currently on the clipboard.
   */
  Element render_clipboard();

  /**
   * @brief Opens the permissions dialog for the current selection.
   *
   * Captures the selection, loads the permission bits (masked to 0777) of the
   * first selected entry as the starting value, resets the grid cursor and
   * switches to Perm mode. Reports an error message if nothing is selected.
   */
  void begin_perm();

  /**
   * @brief Handles a key press while the permissions dialog is open.
   *
   * hjkl / arrows move over the 3x3 permission grid, space toggles the bit
   * under the cursor, digits 0-7 shift in an octal mode, ':' switches to a
   * symbolic chmod prompt, enter applies the mode and esc / q cancels.
   *
   * @param[in] entry The event to handle.
   * @return Always true, because the dialog consumes every event.
   */
  bool on_perm_event(Event &entry);

  /**
   * @brief Renders the modal that matches the current mode.
   *
   * @return Element holding the active dialog (info, permissions, prompt or
   *         help) to be layered over the main view.
   */
  Element render_modal();

  /**
   * @brief Renders the file information dialog for the entry under the
   *        cursor.
   *
   * @return The info dialog element.
   */
  Element render_info_modal();

  /**
   * @brief Renders the permissions dialog.
   *
   * Shows the user / group / other read, write and execute bits as a grid,
   * with the grid cursor and the current octal mode.
   *
   * @return The permissions dialog element.
   */
  Element render_permission_modal();

  /**
   * @brief Renders the single-line input dialog for the active prompt.
   *
   * Displays the prompt label and the text typed so far.
   *
   * @return The prompt dialog element.
   */
  Element render_prompt_modal();

  /**
   * @brief Renders the key binding help dialog.
   *
   * @return The help dialog element.
   */
  Element render_help_modal();

  /**
   * @brief Top-level event handler.
   *
   * Routes the event to the help overlay or to the handler of the active
   * modal mode when one is open. Otherwise clears the status message, tries
   * the navigation keys, and then the file-pane commands when the Files pane
   * is focused.
   *
   * @param[in] entry The event to handle.
   * @return True if the event was consumed.
   */
  bool on_event(Event entry);

  /**
   * @brief Handles a key press while the info dialog is open.
   *
   * j / k browse to the next or previous entry, and i / esc / q close the
   * dialog.
   *
   * @param[in] entry The event to handle.
   * @return Always true, because the dialog consumes every event.
   */
  bool on_info_event(Event &entry);

  /**
   * @brief Handles a key press while the help overlay is open.
   *
   * ? / esc / q close the overlay. Every other key is ignored.
   *
   * @param[in] entry The event to handle.
   * @return Always true, because the overlay consumes every event.
   */
  bool on_help_event(Event &entry);

  /**
   * @brief Handles keys that work in both panes.
   *
   * Covers cursor movement, quit, help, pane switching, escape, opening the
   * entry under the cursor, going to the parent directory and cycling related
   * files.
   *
   * @param[in] entry The event to handle.
   * @return True if the event was consumed.
   */
  bool on_navigation_event(Event &entry);

  /**
   * @brief Handles cursor movement keys.
   *
   * j / k and the down / up arrows move by one, g jumps to the first item
   * and G to the last.
   *
   * @param[in] entry The event to handle.
   * @return True if the event was a cursor movement key.
   */
  bool on_cursor_event(Event &entry);

  /**
   * @brief Handles the escape key.
   *
   * Leaves Visual mode if active. In the Files pane it clears the marks, and
   * also clears the clipboard when no marks were set. In the Symbols pane it
   * returns focus to the Files pane.
   */
  void on_escape();

  /**
   * @brief Handles commands that only apply to the Files pane.
   *
   * Covers info, mark (space), visual mode, copy, cut, paste, delete, create,
   * rename, permissions and related-file creation.
   *
   * @param[in] entry The event to handle.
   * @return True if the event was consumed.
   */
  bool on_file_event(Event &entry);

  /**
   * @brief Handles a key press while a prompt is open.
   *
   * esc cancels. The delete prompt confirms on y / Y and cancels on any other
   * key. Other prompts edit a text buffer (characters append, backspace
   * erases) and submit on enter.
   *
   * @param[in] entry The event to handle.
   * @return Always true, because the prompt consumes every event.
   */
  bool on_prompt_event(Event &entry);

  /**
   * @brief Moves the cursor of the focused pane by a relative amount.
   *
   * The result is clamped to the valid range. Moving in the Files pane also
   * resets the symbol cursor.
   *
   * @param[in] delta Number of rows to move, negative to move up.
   */
  void move_cursor(int delta);

  /**
   * @brief Moves the cursor of the focused pane to an absolute position.
   *
   * @param[in] entry_index Target index, clamped to the valid range. A
   *            negative value selects the last item.
   */
  void goto_index(int entry_index);

  /**
   * @brief Opens the item under the cursor.
   *
   * In the Symbols pane, opens the symbol in the editor. In the Files pane,
   * ".." goes to the parent, a directory is entered, and for a regular file
   * the editor command is shown as a status message.
   */
  void activate();

  /**
   * @brief Opens the selected symbol in the editor.
   *
   * Temporarily restores the terminal, launches the configured editor at the
   * symbol's line, and reports success or the file manager's error as a
   * status message.
   */
  void open_symbol();

  /**
   * @brief Goes to the parent directory.
   *
   * On success, places the cursor on the directory just left, clears marks,
   * returns to Normal mode and focuses the Files pane. On failure shows the
   * file manager's error.
   */
  void go_up();

  /**
   * @brief Switches focus between the Files and Symbols panes.
   *
   * Moving to the Symbols pane only works when the entry under the cursor is
   * a file that has symbols, otherwise a hint message is shown.
   */
  void toggle_pane();

  /**
   * @brief Starts or ends Visual mode.
   *
   * Starting records the current cursor as the anchor of the range. Has no
   * effect outside the Files pane.
   */
  void toggle_visual();

  /**
   * @brief Computes the entries that commands should act on.
   *
   * Returns every entry that is marked or inside the visual range, in
   * ascending order. If there are none, falls back to the entry under the
   * cursor, unless it is "..".
   *
   * @return Indices into the entry list of the current directory.
   */
  vector<int> selection() const;

  /**
   * @brief Checks whether an entry is part of the selection.
   *
   * While a prompt or the permissions dialog is open, membership is decided
   * by the pending targets. Otherwise an entry is selected if it is marked or
   * within the visual range. ".." is never selected.
   *
   * @param[in] entry_index Index into the entry list of the current
   *            directory.
   * @return True if the entry is selected.
   */
  bool in_selection(int entry_index) const;

  /**
   * @brief Opens a prompt for the given action.
   *
   * Create needs no selection. Every other kind needs a non-empty selection,
   * and Rename needs exactly one entry. Rename pre-fills the current name and
   * a single-target Chmod pre-fills the current octal mode. Otherwise shows an
   * error message and does nothing.
   *
   * @param[in] kind The action the prompt is for.
   */
  void begin_prompt(Prompt kind);

  /**
   * @brief Runs the action of the active prompt and closes it.
   *
   * Dispatches to the matching submit method and clears marks after a
   * successful action, except for create and chmod. Then clamps the cursor
   * and shows the status text on success or the file manager's error on
   * failure.
   */
  void submit_prompt();

  /**
   * @brief Creates a file, or a directory if the name ends with '/'.
   *
   * On success the cursor moves to the new entry.
   *
   * @param[in] input Name typed by the user.
   * @param[out] status Message describing the result on success.
   * @return True on success.
   */
  bool submit_create(const string &input, string &status);

  /**
   * @brief Renames an entry.
   *
   * On success the cursor follows the renamed entry.
   *
   * @param[in] index Index of the entry to rename.
   * @param[in] input New name.
   * @param[out] status Message describing the result on success.
   * @return True on success.
   */
  bool submit_rename(int index, const string &input, string &status);

  /**
   * @brief Changes permissions on one or more entries.
   *
   * Stops at the first entry that fails.
   *
   * @param[in] indices Indices of the entries to change.
   * @param[in] input Mode, either octal (644) or symbolic (u+x,g-w).
   * @param[out] status Message describing the result on success.
   * @return True if every entry was changed.
   */
  bool submit_chmod(const vector<int> &indices, const string &input,
                    string &status);

  /**
   * @brief Deletes one or more entries.
   *
   * Entries are removed from the highest index to the lowest so the remaining
   * indices stay valid. Stops at the first entry that fails.
   *
   * @param[in] indices Indices of the entries to delete.
   * @param[out] status Message describing the result on success.
   * @return True if every entry was deleted.
   */
  bool submit_delete(vector<int> indices, string &status);

  /**
   * @brief Closes the active prompt or dialog without applying it.
   *
   * Returns to Normal mode and clears the prompt kind, the input buffer and
   * the pending targets. Also used to dismiss the permissions dialog.
   */
  void cancel_prompt();

  /**
   * @brief Builds the label shown in front of the prompt input.
   *
   * The label names the target (the entry name for one item, otherwise the
   * item count) where relevant.
   *
   * @return The label text, or an empty string if no prompt is active.
   */
  string prompt_label() const;

  /**
   * @brief Sets the status bar message.
   *
   * @param[in] msg Text to show.
   * @param[in] error If true the message is styled as an error.
   */
  void set_message(const string &msg, bool error = false);

  /**
   * @brief Keeps the Files pane cursor within the entry list.
   *
   * Call after the entries change. Resets the cursor to zero if the list is
   * empty.
   */
  void clamp_cursor();

  /**
   * @brief Renders the whole screen.
   *
   * Combines the Files pane, the right-hand pane and the status bar, and
   * layers the active modal on top when there is one.
   *
   * @return The root element.
   */
  Element render();

  /**
   * @brief Renders the Files pane.
   *
   * Lists the entries of the current directory, highlighting the cursor, the
   * marks and the visual range.
   *
   * @return The Files pane element.
   */
  Element render_files();

  /**
   * @brief Renders the right-hand pane.
   *
   * Shows the symbols of the file under the cursor, or file details and
   * related files otherwise.
   *
   * @return The right-hand pane element.
   */
  Element render_right();

  /**
   * @brief Renders the Symbols pane.
   *
   * Lists the symbols of the file under the cursor, colored by kind and
   * indented by nesting depth.
   *
   * @return The Symbols pane element.
   */
  Element render_symbols();

  /**
   * @brief Renders the metadata block of a file entry.
   *
   * @param[in] entry Entry to describe.
   * @return Element with details such as permissions, owner, size and
   *         modification time.
   */
  Element render_meta(const file_entry_t &entry);

  /**
   * @brief Renders the related files of the entry under the cursor.
   *
   * @return Element listing each related file and whether it exists.
   */
  Element render_related();

  /**
   * @brief Renders the status bar.
   *
   * Shows the current mode and the latest status or error message.
   *
   * @return The status bar element.
   */
  Element render_status();

  /**
   * @brief Wraps content in a titled, bordered pane.
   *
   * The border uses the accent color when focused and the comment color
   * otherwise.
   *
   * @param[in] title Title shown in the border.
   * @param[in] body Pane content.
   * @param[in] focused Whether this pane has focus.
   * @return The framed pane element.
   */
  Element pane(Element title, Element body, bool focused);

  /**
   * @brief Maps a symbol kind to its display color.
   *
   * class is pink, struct orange, method cyan, func green and test yellow.
   * Any other kind uses the foreground color.
   *
   * @param[in] kind Symbol kind as stored in symbol_t::kind.
   * @return The color for that kind.
   */
  Color kind_color(const string &kind) const;
};

/**
 * @brief Converts a packed 24-bit RGB value into an FTXUI color.
 *
 * @param[in] hex Color in 0xRRGGBB form.
 * @return The corresponding true-color value.
 */
Color extract_color(uint32_t hex);

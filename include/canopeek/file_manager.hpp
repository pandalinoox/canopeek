#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

/**
 * @brief Configuration options for FileManager paths, editor, and test naming.
 */
struct file_manager_config_t {
  string editor;
  string include_path;
  string tests_path;
  string src_path;
  string tests_prefix;
  string tests_suffix;
};

/**
 * @brief Metadata and filesystem attributes for a directory entry.
 */
struct file_entry_t {
  fs::path _path;
  string name;
  bool is_dir;
  unsigned int mode;
  uintmax_t size;
  string owner;
  string group;
  string mtime;
  size_t items;
};

/**
- @brief Categorized symbol kinds extracted from source files.
 */
enum class sym_kind_t : uint8_t {
  func,
  method,
  field,
  variable,
  class_type,
  struct_type,
  enum_type,
  ns,
  test,
  other,
};

/**
- @brief Parsed symbol entry extracted for a file.
 */
struct symbol_t {
  sym_kind_t kind;
  string name;
  size_t line;
  size_t depth;
};

/**
 * @brief Information about a single related header, source, or test file.
 */
struct related_file_t {
  string role;
  fs::path path;
  bool exists;
  bool current;
};

/**
 * @brief Collection of related files and missing related paths for an entry.
 */
struct related_t {
  vector<related_file_t> files;
  vector<string> missing;
};

/**
- @brief Arguments identifying a target entry and line number for opening in an
- editor.
 */
struct open_editor_arg_t {
  size_t entries_idx;
  size_t line;
};

/**
 * @brief Formatting helpers for POSIX mode bits.
 */
namespace ChModHandler {

/**
 * @brief Formats permission bits as a three-digit octal string.
 *
 * @param[in] mode Raw or masked mode bits.
 * @return Octal mode string such as "644" or "755".
 */
string mode_octal(int mode);

/**
 * @brief Formats permission bits as a symbolic rwx string with leading type
 * flag.
 *
 * @param[in] mode Raw or masked mode bits.
 * @param[in] is_dir True if the target is a directory ('d'), otherwise '-'.
 * @return Permission string such as "drwxr-xr-x" or "-rw-r--r--".
 */
string perm_string(int mode, bool is_dir);
} // namespace ChModHandler

namespace StringHandler {

/**
- @brief Removes leading and trailing whitespace characters from @p str.
 *
- @param[in] str Input string to trim.
- @return Trimmed copy of @p str.
 */
string trim_ws(string str);

/**
- @brief Checks whether @p name is a valid single entry name.
 *
- @param[in] name Candidate file or directory name.
- @return True if valid, false otherwise.
 */
bool is_valid_name(const string &name);

/**
- @brief Converts all ASCII characters in @p str to lowercase.
 *
- @param[in] str Input string to convert.
- @return Lowercase copy of @p str.
 */
string lower_str(string str);
} // namespace StringHandler

/**
 * @brief Manages directory scanning, file operations, related files, and
 * symbols.
 */
class FileManager {
private:
  fs::path _current_directory;
  vector<file_entry_t> _entries;
  unordered_map<fs::path, bool> _clipboard;
  file_manager_config_t _cfg;
  string _last_error;

  /**
   * @brief Checks whether @p entries_idx is within _entries bounds.
   *
   * @param[in] entries_idx Index into _entries.
   * @return True if valid, false otherwise.
   */
  bool is_valid_idx(size_t entries_idx);

  /**
   * @brief Records an error message and returns false for failed operations.
   *
   * @param[in] msg Error description to store in _last_error.
   * @return Always false.
   */
  bool on_operation_fail(const string &msg);

  /**
   * @brief Retrieves and formats the last modification time of a path.
   *
   * @param[in] curr_path Filesystem path to inspect.
   * @return Formatted timestamp string, or an empty string on error.
   */
  static string get_mtime(const fs::path &curr_path);

  /**
   * @brief Counts direct child entries inside a directory entry.
   *
   * @param[in] dir_entry Directory entry to iterate.
   * @return Number of accessible child entries.
   */
  static size_t get_directory_items_size(const fs::directory_entry &dir_entry);

  /**
   * @brief Builds a file_entry_t record from a filesystem directory entry.
   *
   * @param[in] dir_entry Directory entry to read metadata from.
   * @return Populated file_entry_t structure.
   */
  static file_entry_t make_entry(const fs::directory_entry &dir_entry);

  /**
   * @brief Sorts _entries with directories first and names in ascending order.
   */
  void sort_entries();

  /**
   * @brief Builds the destination path in _current_directory for @p _path.
   *
   * @param[in] _path Source entry path.
   * @return Target destination path in the current directory.
   */
  fs::path get_destination(const fs::path &_path) const;

  /**
   * @brief Creates a new directory in _current_directory.
   *
   * @param[in] name Requested directory name (may end with '/').
   * @return True on success, false on error.
   */
  bool create_dir(string name);

  /**
   * @brief Copies a file or directory tree from @p src to @p dest.
   *
   * @param[in] src Source path.
   * @param[in,out] dest Destination path.
   * @return True on success, false on error.
   */
  bool copy_entry(const fs::path &src, fs::path &dest);

  /**
   * @brief Moves or renames an entry from @p src to @p dest.
   *
   * @param[in] src Source path.
   * @param[in,out] dest Destination path.
   * @return True on success, false on error.
   */
  bool move_entry(const fs::path &src, fs::path &dest);

  /**
   * @brief Pastes a single clipboard source path into _current_directory.
   *
   * @param[in] src Source path to copy or move.
   * @param[in] cut True to move the entry, false to copy it.
   * @return True on success, false on error.
   */
  bool paste_entry(const fs::path &src, bool cut);

public:
  /**
   * @brief Constructs a FileManager and scans the current working directory.
   *
   * @param[in] cfg Configuration settings for paths, prefixes, and editor.
   */
  explicit FileManager(file_manager_config_t &cfg);

  /**
   * @brief Refreshes _entries from _current_directory and sorts them.
   */
  void scan();

  /**
   * @brief Changes the active directory to the directory entry at @p
   * entries_idx.
   *
   * @param[in] entries_idx Index of the target directory in _entries.
   * @return True on success, false if invalid or not a directory.
   */
  bool enter_directory(size_t entries_idx);

  /**
   * @brief Moves up to the parent directory of _current_directory.
   *
   * @return True on success, false if already at root.
   */
  bool go_parent();

  /**
   * @brief Creates a new file or directory in _current_directory.
   *
   * Names ending with '/' create a directory; other names create a regular
   * file.
   *
   * @param[in] name Entry name to create.
   * @return True on success, false on error.
   */
  bool create_entry(string name);

  /**
   * @brief Renames the entry at @p entries_idx within _current_directory.
   *
   * @param[in] entries_idx Index of the entry to rename.
   * @param[in] new_name Replacement entry name.
   * @return True on success, false on error.
   */
  bool rename_entry(size_t entries_idx, string new_name);

  /**
   * @brief Removes the file or directory at @p entries_idx.
   *
   * @param[in] entries_idx Index of the entry to remove.
   * @return True on success, false on error.
   */
  bool remove_entry(size_t entries_idx);

  /**
   * @brief Stages the entry at @p entries_idx on the clipboard for copying.
   *
   * @param[in] entries_idx Index of the entry to copy.
   * @return True on success, false if the index is invalid.
   */
  bool copy_entries(size_t entries_idx);

  /**
   * @brief Stages the entry at @p entries_idx on the clipboard for moving.
   *
   * @param[in] entries_idx Index of the entry to cut.
   * @return True on success, false if the index is invalid.
   */
  bool move_entries(size_t entries_idx);

  /**
   * @brief Applies all staged clipboard copy/move operations to
   * _current_directory.
   *
   * @return True if all operations succeeded, false if any failed.
   */
  bool paste_entries();

  /**
   * @brief Replaces permission bits on all entries at @p indices.
   *
   * @param[in] indices Indices of target entries in _entries.
   * @param[in] permission New permissions to apply.
   * @return True if all updates succeeded, false otherwise.
   */
  bool change_modification(const vector<size_t> &indices, fs::perms permission);

  /**
  - @brief Launches the configured editor on the entry and line specified in
  - @p args.
     *
  - @param[in] args Target entry index and one-based line number.
  - @return True if the editor exited with status 0, false otherwise.
     */
  bool open_in_editor(const open_editor_arg_t &args);

  /**
   * @brief Returns the current list of scanned directory entries.
   *
   * @return Const reference to _entries.
   */
  const vector<file_entry_t> &get_entries() const;

  /**
   * @brief Returns the detected project root directory.
   *
   * Determines the project root using the current directory and configured
   * source, include, and test paths.
   *
   * @return Detected project root path.
   */
  fs::path get_project_root() const;

  /**
  - @brief Returns the active directory tracked by FileManager.
     *
  - @return Const reference to _current_directory.
     */
  const fs::path &current_directory() const;

  /**
   * @brief Returns the error message from the most recent failed operation.
   *
   * @return Const reference to _last_error.
   */
  const string &last_error() const;

  /**
   * @brief Resolves related header, source, and test files for a C/C++ entry.
   *
   * @param[in] entries_idx Index of the target file in _entries.
   * @return Related files and missing paths, or empty if unsupported/invalid.
   */
  related_t get_related_files(size_t entries_idx);

  /**
   * @brief Creates any missing related header, source, and test files.
   *
   * @param[in] entries_idx Index of the reference C/C++ entry in _entries.
   * @return Number of related files created.
   */
  size_t create_related_files(size_t entries_idx);

  /**
   * @brief Cycles to the next existing related header, source, or test file.
   *
   * Searches the related files in order, switches _current_directory to the
   * target file's parent directory, and refreshes the directory entries.
   *
   * @param[in] entries_idx Index of the current file in _entries.
   * @param[out] next_idx Index of the related file in the refreshed _entries.
   * @return True if another existing related file was found, false otherwise.
   */
  bool cycle_related_file(size_t entries_idx, size_t &next_idx);

  /**
   * @brief Extracts symbols from the file at @p entries_idx using ctags.
   *
   * @param[in] entries_idx Index of the target file in _entries.
   * @return List of parsed symbols in the file.
   */
  vector<symbol_t> get_symbols(size_t entries_idx);
};

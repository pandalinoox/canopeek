#pragma once

#include <cstddef>
#include <cstdint>

namespace canopeek_detail {
inline constexpr size_t k_buffer_capacity = 16;
inline constexpr size_t k_bytes_per_unit = 1024;
inline constexpr int k_minimum_modal_width = 48;
inline constexpr int k_permission_mask = 0777;
inline constexpr int k_executable_permission_mask = 0111;
inline constexpr int k_zero = 0;
inline constexpr int k_one = 1;
inline constexpr int k_two = 2;
inline constexpr int k_three = 3;
inline constexpr int k_five = 5;
inline constexpr int k_seven = 7;
inline constexpr int k_eight = 8;
inline constexpr int k_ten = 10;
inline constexpr int k_help_key_width = 12;
inline constexpr int k_help_column_width = 37;
} // namespace canopeek_detail

namespace ColorConstants {
constexpr uint32_t RED_SHIFT = 16;
constexpr uint32_t GREEN_SHIFT = 8;
constexpr uint32_t BLUE_SHIFT = 0;
constexpr uint32_t CHANNEL_MASK = 0xFF;
} // namespace ColorConstants

namespace DraculaColors {
constexpr uint32_t BACKGROUND = 0x282A36;
constexpr uint32_t CURRENT_LINE = 0x44475A;
constexpr uint32_t VISUAL = 0x565B80;
constexpr uint32_t FOREGROUND = 0xF8F8F2;
constexpr uint32_t COMMENT = 0x6272A4;

constexpr uint32_t CYAN = 0x8BE9FD;
constexpr uint32_t GREEN = 0x50FA7B;
constexpr uint32_t ORANGE = 0xFFB86C;
constexpr uint32_t PINK = 0xFF79C6;
constexpr uint32_t PURPLE = 0xBD93F9;
constexpr uint32_t RED = 0xFF5555;
constexpr uint32_t YELLOW = 0xF1FA8C;
} // namespace DraculaColors

/**
 * @brief One line of the help dialog.
 *
 * A row is either a key binding or a section heading. For a key binding,
 * @c keys holds the key labels (for example "j/k ↓/↑") and @c action
 * describes what they do. For a section heading, @c keys holds the heading
 * text and @c action is @c nullptr.
 */
struct HelpRow {
  const char *keys;
  const char *action;
};

constexpr HelpRow kNavigationHelp[] = {
    {"Navigate", nullptr},
    {"j/k ↓/↑", "move down / up"},
    {"g / G", "first / last"},
    {"l → enter", "open dir / symbol"},
    {"h ← bksp", "parent dir / files"},
    {"tab ]", "files <-> symbols"},
    {"t", "cycle related files"},
    {"esc", "back / clear"},
    {"?", "toggle this help"},
    {"q", "quit"},
    {"Permissions dialog", nullptr},
    {"hjkl ←↓↑→", "move"},
    {"space", "toggle bit"},
    {"0-7", "type octal mode"},
    {":", "symbolic mode"},
    {"enter", "apply"},
    {"esc q", "cancel"},
};

constexpr HelpRow kFileHelp[] = {
    {"Files pane", nullptr},
    {"space", "mark / keep visual"},
    {"v", "visual select"},
    {"y / m", "copy / cut"},
    {"p", "paste"},
    {"d", "delete"},
    {"n", "new file or dir/"},
    {"r", "rename"},
    {"P", "permissions"},
    {"i", "file info"},
    {"T", "create related files"},
    {"Prompts", nullptr},
    {"enter bksp", "confirm / erase"},
    {"y Y", "confirm delete"},
    {"esc", "cancel"},
    {"Info dialog", nullptr},
    {"j/k ↓/↑", "browse"},
    {"i esc q", "close"},
};

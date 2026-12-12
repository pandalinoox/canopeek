#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

using namespace std;

namespace CanopeekConstants {
/* App name */
inline constexpr string app_name = "canopeek";

/* General numbers & buffers */
inline constexpr size_t k_buf_cap = 16U;
inline constexpr size_t k_unit_div = 1024U;
inline constexpr size_t k_zero = 0U;
inline constexpr size_t k_one = 1U;
inline constexpr size_t k_two = 2U;
inline constexpr size_t k_three = 3U;
inline constexpr size_t k_four = 4U;
inline constexpr size_t k_five = 5U;
inline constexpr size_t k_six = 6U;
inline constexpr size_t k_seven = 7U;
inline constexpr size_t k_eight = 8U;
inline constexpr size_t k_ten = 10U;
inline constexpr size_t k_oct_bas = 8U;
inline constexpr int k_ok_ext = 0;

/* UI layout & grid bounds */
inline constexpr size_t k_max_bit = 8U;
inline constexpr size_t k_max_row = 2U;
inline constexpr size_t k_max_col = 2U;
inline constexpr size_t k_oct_shf = 3U;
inline constexpr int k_min_wdt = 48;
inline constexpr int k_hlp_key = 12;
inline constexpr int k_hlp_col = 37;

/* Subprocess, pipes & ctags I/O */
inline constexpr size_t k_pip_cnt = 2U;
inline constexpr size_t k_rd_end = 0U;
inline constexpr size_t k_wr_end = 1U;
inline constexpr size_t k_arg_max = 6U;
inline constexpr size_t k_rdb_sz = 512U;
inline constexpr int k_err_fd = -1;

/* Permission / chmod constants */
inline constexpr unsigned int k_prm_msk = 0777U;
inline constexpr unsigned int k_exe_msk = 0111U;
inline constexpr unsigned int k_oct_msk = 0777U;
inline constexpr unsigned int k_chmod_oct_shf = 3U;
inline constexpr unsigned int k_oct_dig = 7U;
inline constexpr size_t k_prm_cnt = 9U;
inline constexpr size_t k_rwx_len = 3U;
inline constexpr char k_oct_min = '0';
inline constexpr char k_oct_max = '7';
inline constexpr unsigned int k_usr_r = 0400U;
inline constexpr unsigned int k_usr_w = 0200U;
inline constexpr unsigned int k_usr_x = 0100U;
inline constexpr unsigned int k_grp_r = 0040U;
inline constexpr unsigned int k_grp_w = 0020U;
inline constexpr unsigned int k_grp_x = 0010U;
inline constexpr unsigned int k_oth_r = 0004U;
inline constexpr unsigned int k_oth_w = 0002U;
inline constexpr unsigned int k_oth_x = 0001U;

inline constexpr unsigned int k_bits[k_prm_cnt] = {
    k_usr_r, k_usr_w, k_usr_x, k_grp_r, k_grp_w,
    k_grp_x, k_oth_r, k_oth_w, k_oth_x,
};

inline constexpr char k_rwx[k_rwx_len] = {'r', 'w', 'x'};

} // namespace CanopeekConstants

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

namespace DefaultFileConfig {
constexpr string EDITOR = "vim";
constexpr string INCLUDE_PATH = "include/";
constexpr string TESTS_PATH = "tests/";
constexpr string SRC_PATH = "src/";
constexpr string TESTS_PREFIX = "test_";
constexpr string TESTS_SUFFIX;
} // namespace DefaultFileConfig

typedef struct HelpRow {
  const char *keys;
  const char *action;
} HelpRow;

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
    {"a", "new file or dir/"},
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

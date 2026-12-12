<div align="center">

# canopeek

**A terminal file manager for C and C++ projects, with a symbol outline and related-file jumping.**

[![CI](https://github.com/pandalinoox/canopeek/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/pandalinoox/canopeek/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/pandalinoox/canopeek?color=0a7bbb)](https://github.com/pandalinoox/canopeek/releases/latest)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.28%2B-064F8C?logo=cmake&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Linux-FCC624?logo=linux&logoColor=black)
[![Dependency: universal-ctags](https://img.shields.io/badge/dependency-universal--ctags-e8710a)](#install-ctags-required)

</div>

---

## Features

- **File operations.** Create, rename, copy, move, delete and change permissions, on one file or a selection.
- **Symbol outline.** Browse the functions, types and variables in a file, and open the editor at that line.
- **Related files.** Jump between a header, its source and its test, or create the missing ones.
- **Configurable.** Editor, project folders, test naming and colors in one TOML file. Dracula colors by default.

## Gallery

![File view](assets/files.png)

![Symbol outline](assets/symbols.png)

## Install ctags (required)

The symbol outline runs [Universal Ctags](https://github.com/universal-ctags/ctags). It is **not** bundled or installed with canopeek, so install it yourself:

| System | Command |
| --- | --- |
| Debian / Ubuntu | `sudo apt install universal-ctags` |
| Fedora | `sudo dnf install ctags` |
| Arch | `sudo pacman -S ctags` |

Check it with `ctags --version`, which should say `Universal Ctags`. Without it the file manager still works, but the symbol outline does not.

## Install

### Prebuilt binary

Each [release](https://github.com/pandalinoox/canopeek/releases) ships a `cpk` binary for x86-64 Linux (glibc 2.38 or newer), with a SHA-256 checksum.

```sh
VERSION=v1.0.0
curl -LO "https://github.com/pandalinoox/canopeek/releases/download/$VERSION/canopeek-$VERSION-linux-x86_64.tar.gz"
curl -LO "https://github.com/pandalinoox/canopeek/releases/download/$VERSION/canopeek-$VERSION-linux-x86_64.tar.gz.sha256"
sha256sum -c "canopeek-$VERSION-linux-x86_64.tar.gz.sha256"
tar -xzf "canopeek-$VERSION-linux-x86_64.tar.gz"
sudo install -m 755 "canopeek-$VERSION-linux-x86_64/cpk" /usr/local/bin/cpk
```

To install without `sudo`, copy `cpk` into `~/.local/bin` and make sure that directory is on your `PATH`.

### From source

Needs a C++20 compiler, CMake 3.28 or newer, Git, and a network connection (CMake downloads FTXUI and toml++).

```sh
git clone https://github.com/pandalinoox/canopeek.git
cd canopeek
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCANOPEEK_BUILD_TESTS=OFF
cmake --build build
sudo cmake --install build
```

## Usage

Run it in the directory you want to browse:

```sh
cpk
```

Press `?` for help and `q` to quit.

### Navigation

| Key | Action |
| --- | --- |
| `j` / `k`, `↓` / `↑` | Move down / up |
| `g` / `G` | First / last |
| `l`, `→`, `Enter` | Open directory, file or symbol |
| `h`, `←`, `Backspace` | Parent directory, or back to files |
| `Tab`, `]` | Switch between files and symbols |
| `t` | Cycle header, source and test |
| `Esc` | Back / clear |

### Files

| Key | Action |
| --- | --- |
| `Space` | Mark a file |
| `v` | Visual select |
| `y` / `m` | Copy / cut |
| `p` | Paste |
| `d` | Delete (asks first) |
| `a` | New file, or directory if the name ends with `/` |
| `r` | Rename |
| `P` | Permissions |
| `i` | File info |
| `T` | Create the missing related files |

## Configuration

The first run writes `~/.config/canopeek/config.toml` (or `$XDG_CONFIG_HOME/canopeek/config.toml`):

```toml
[general]
editor = "vim"
include_path = "include/"
src_path = "src/"
tests_path = "tests/"
tests_prefix = "test_"
tests_suffix = ""

[colors]
transparent = true   # false to paint the background color
```

The editor is started as `<editor> +<line> <file>`. The `[colors]` table also holds each theme color as a hex value.


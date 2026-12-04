<div align="center">

# desxtop

**English** · [Русский](README.ru.md)

**A file browser for ZX Spectrum 128K and esxDOS 0.8.5+**

Long filenames · fast search · file launching

![Version](https://img.shields.io/badge/version-0.1.0-blue)
![Platform](https://img.shields.io/badge/platform-ZX_Spectrum_128K-black)
![esxDOS](https://img.shields.io/badge/esxDOS-0.8.5%2B-yellow)
[![License](https://img.shields.io/badge/license-GPL--2.0-blue)](LICENSE)

[Installation](#installation) · [Controls](#controls) · [Usage](#usage) · [esxDOS developer guide](https://kolnogorov.github.io/desxtop/esxdos.html#en)

</div>

desxtop is installed in place of the standard esxDOS NMI browser. Open desxtop by pressing the NMI button or entering `.dsx` in BASIC.

A single wide panel displays long filenames, filters the directory, and launches supported images with Enter.

| Classic | Dark |
|:---:|:---:|
| ![Classic light theme](assets/screenshots/theme-classic.png) | ![Dark theme](assets/screenshots/theme-dark.png) |

## Features

- **Long filenames:** VFAT on FAT16/FAT32, up to 255 characters, with ASCII character display.
- **Large directories:** entries are read as needed, without loading the entire list into RAM or imposing a fixed file count limit in the browser.
- **Search by part of a filename:** matches anywhere in the name, regardless of case.
- **File launching:** TAP, TRD, SCL, SNA, and Z80 48K/128K.
- **Convenient navigation:** Home/End before changing pages, with the selection restored when returning from a folder.
- **Fast rendering:** smooth navigation and theme switching.
- **Classic and Dark:** your chosen theme is saved on the card.

> [!IMPORTANT]
> desxtop uses the interrupted program's memory. You cannot return to that program after NMI, and there is no exit to BASIC. This is a standalone browser for selecting and launching files.

## Requirements

| Component | Requirement |
|---|---|
| Computer | ZX Spectrum 128K or a compatible machine |
| Environment | **esxDOS 0.8.5+** with working card access |
| File system | FAT16 or FAT32, with 512-byte sectors |

## Installation

1. Download and extract **`desxtop-0.1.0.zip`** from [Releases](../../releases).
2. Copy the **BIN** and **SYS** folders from the archive's **SD** directory **to the root of your card, replacing existing files**.
3. Turn your Spectrum off and on again. Press **NMI** to open desxtop, or enter **`.dsx`** in 48 BASIC.

## Controls

**CS** stands for **Caps Shift**. The arrow keys use the standard Spectrum combinations.

| Key | Action |
|---|---|
| **CS + 7 / CS + 6** — ↑ / ↓ | Move the cursor |
| **CS + 5** — ← | Go to the start of the page; press again at the start to go to the previous page |
| **CS + 8** — → | Go to the end of the page; press again at the end to go to the next page |
| **Enter** | Open a folder or launch a file |
| **DEL — CS + 0** | Go to the parent folder; during search, delete a character or close search if the query is empty |
| **CS + Enter** | Go to the parent folder and close search |
| **Letters, digits, and symbols** | Start or extend a search |
| **Break — CS + Space** | Close search and restore the previous selection |
| **CS + T** | Switch between Classic and Dark and save the theme |

When you return from a folder, the cursor is restored to that folder, even if it was on a later page or opened through search. Holding DEL after closing search does not take you to the parent folder: release the key and press it again to go up.

## Usage

Select a folder or file using the arrow combinations with **Caps Shift**, then press **Enter** to open it.

Start typing letters or digits to show only matching entries in the current folder. For example, **`hob`** finds **`The Hobbit (1982).tap`**. Search is case-insensitive and does not scan subfolders recursively.

![Searching by part of a long filename](assets/screenshots/search.png)

- The query can contain up to **31 characters**. Enter symbols using the usual Symbol Shift combinations.
- **DEL** deletes the last character. Deleting the final character leaves an empty `Find` field; pressing DEL again closes search.
- **Break** restores the page and cursor position from before the search.
- **Enter** opens the selected match. Entering a folder clears the filter.

A `*` next to the query means the search is still running. If there are no matches, a separate **No matches found** message appears. Edit the query or press **Break** to return to the list.

## Supported formats

| Format | Launch method |
|---|---|
| **TAP** | Standard esxDOS autoload |
| **TRD** | Standard esxDOS virtual disk; requires `boot.B` inside the image |
| **SCL** | Directly on esxDOS 0.8.9+; through a temporary TRD on 0.8.5–0.8.8 |
| **SNA / Z80 48K / 128K** | Standard `/BIN/SNAPLOAD` command |

On esxDOS **0.8.5–0.8.8**, launching SCL requires write access to the card and free space for the temporary image `/TMP/DSX-SCL.TRD` (up to 640 KB). This file remains in use while the launched program is running and is replaced the next time an SCL is converted. The original SCL is preserved.

Before launch, the screen and border are set to the system's white background colours. The loader or launched program then takes control of them.

## Themes and settings

**Classic** is the default theme. **CS + T** switches themes and saves the choice to `/SYS/CONFIG/DESXTOP.CFG`. Updating the browser preserves this file.

If the setting cannot be written to the card, the theme remains active until the next launch.

## File display

- Cyrillic and other non-ASCII characters are displayed as `?`.
- The list displays up to 40 characters of a filename; the two detail lines display up to 84. Longer names are shortened with an ellipsis.
- The path uses esxDOS short filenames.

[Changelog](CHANGELOG.md)

## Licence and acknowledgements

**GNU GPL version 2 only** — [LICENSE](LICENSE).

Thanks to:

- The [**esxDOS**](https://esxdos.org) developers for the system that powers this browser.
- [**Bob Fossil**]() for his alternative esxDOS file browser, which helped us understand the system and served as a starting point for desxtop, and for the **SMART** font.
- [**nihirash**](https://github.com/nihirash) and [**RCL**](https://github.com/RCL) for helping us learn esxDOS.
- [**dotkoval**](https://github.com/dotkoval) for esxDOS support in [Xpeccy-plus](https://github.com/dotkoval/xpeccy-plus).

desxtop uses a modified SMART font, © 2022 Bob Fossil, GPL v2. See [NOTICE.md](NOTICE.md) for attribution and licensing details.

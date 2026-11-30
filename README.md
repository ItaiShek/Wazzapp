<!-- Badges -->
[![](https://img.shields.io/github/v/release/ItaiShek/Wazzapp)](https://github.com/ItaiShek/Wazzapp/releases)
![](https://img.shields.io/github/downloads/ItaiShek/Wazzapp/total?color=red)
[![](https://img.shields.io/github/issues/ItaiShek/Wazzapp?color=yellow)](https://github.com/ItaiShek/Wazzapp/issues)
[![](https://img.shields.io/github/license/ItaiShek/Wazzapp?label=license&color=green)](https://github.com/ItaiShek/Wazzapp/blob/main/LICENSE)



* [Description](#description)
* [Installation](#installation)
* [Usage](#usage)
* [How it works](#how-it-works)
* [Notes](#notes)
* [Building](#building)
* [Todo](#todo)

# Description

When downloading an image from WhatsApp and opening it in Photoshop, you may encounter an error like this:

![Error](images/error.jpg "Photoshop error")

Wazzapp fixes these images **losslessly**: the picture, its quality and its metadata (EXIF, orientation, color profile) stay exactly the same. Only the few bytes that Photoshop chokes on are removed.


## Installation

### Windows:
[Installer](https://github.com/ItaiShek/Wazzapp/releases/latest/download/WazzappInstaller.exe): adds Wazzapp to the right-click menu and to **Send To**. It installs for your user only and doesn't need administrator rights. If an older version (1.0.x) is installed, it's removed first; Windows asks for permission once.

[Portable](https://github.com/ItaiShek/Wazzapp/releases/latest/download/Wazzapp.exe): just the program, for use from a terminal.

To uninstall, remove Wazzapp in **Settings → Apps**. This also removes the menu entries and the Send To shortcut.


## Usage
### Context menu
Right-click a folder or a drive, or the empty space inside a folder, and choose **Wazzapp**:

* **Fix images in this folder only**
* **Fix images including subfolders**

To fix particular images, select them and choose **Send To → Wazzapp**. (Folders sent this way are fixed including their subfolders.)

On Windows 11, these entries are under **Show more options**.

When it's done, a message box shows how many images were fixed and lists any files that failed, with the reason.

![Context menu](images/Demo.gif "Windows context menu")


### Console
```
Wazzapp [options] <file or folder> [more files or folders...]

Options:
  -d, --depth N   How deep to look inside folders: 0 = only the folder
                  itself, 1 = also its subfolders, and so on.
                  Default: no limit.
  -h, --help      Show this help.
  --              Treat everything after this as a file or folder name.
```

Examples:
```
Wazzapp "WhatsApp Image 2026-11-30 at 09.03.36.jpeg"
Wazzapp C:\Downloads                      (the folder and all its subfolders)
Wazzapp --depth 0 C:\Downloads            (only the folder itself)
Wazzapp C:\Downloads C:\Desktop\photo.jpg (several folders and files at once)
```

In folders, files ending in `.jpg`, `.jpeg`, `.jpe` or `.jfif` are checked. Files named directly are checked whatever their extension.

When run from a terminal, every fixed or failed file is printed. When started from Explorer, the result is shown in a message box instead.

Exit codes:

| Code | Meaning |
|---|---|
| 0 | Everything OK |
| 1 | One or more files failed (they are listed with the reason) |
| 2 | Invalid arguments |


## How it works

A JPEG file is a sequence of segments: tables, metadata, and the compressed image data. Progressive WhatsApp JPEGs contain **empty Huffman table (DHT) segments**: `FF C4 00 02`, a table segment with no tables in it. Most programs ignore them, but Photoshop rejects them with the error above.

Wazzapp removes these empty segments (and empty DQT segments, the same case for quantization tables). Every other byte of the file stays as it was, so:

* the image is **not re-compressed**, and loses no quality;
* EXIF data, orientation, color profiles and any other metadata are kept;
* running Wazzapp again on the same file changes nothing.


## Notes
* Files that don't need fixing are never touched, not even their dates.
* Fixed files are written to a temporary file first and then swapped in, so a failure (full disk, crash, power loss) never leaves a half-written image. The original dates, attributes and permissions are kept.
* Damaged JPEGs (for example, a file cut off during download) are reported and left unchanged.
* If a file is still open in another program (for example, right after downloading it), Wazzapp retries for about a second before reporting it.
* File names in any language work.


## Building
Requires CMake and Visual Studio 2022 (or the Build Tools):
```
cmake -S src/Wazzapp -B src/Wazzapp/build
cmake --build src/Wazzapp/build --config Release
```
The executable is created at `src/Wazzapp/build/Release/Wazzapp.exe`. Wazzapp has no third-party dependencies.

The installer is built with [Inno Setup 7](https://jrsoftware.org/isinfo.php) from `src/WazzappInstaller/WazzappInstaller.iss`. It reads its version from the built exe, so build Release first. To build everything for a release in one step (Release exe, tests if present, installer):
```
powershell -NoProfile -ExecutionPolicy Bypass -File tools\release.ps1
```
The version number is set in one place: `project(... VERSION x.y.z)` in `src/Wazzapp/CMakeLists.txt`.


## Todo
[ ] Create a macOS version.

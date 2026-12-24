# Notepad--

[English](README.md) | [中文 ](README_CN.md) | [Русский](README_RU.md)

## Project Introduction

Introducing Notepad-- a text editor written in C++ that works seamlessly across Windows, Linux, and Mac platforms. Our goal is to eventually surpass Notepad++, with a special focus on the Chinese UOS operating system. Unlike Notepad++, our advantage lies in our cross-platform compatibility and support for different operating system.

**The purpose of Notepad-- is to counteract some of the misleading statements made by the author of Notepad++ and to promote a more humble and grounded perspective.** 

If you come across any bugs or have any feedback, feel free to let us know.

You can download the latest version from https://gitee.com/cxasm/notepad--/releases/tag/v2.0.

We have recently added the ability to write plugins to Notepad-- and we hope that many CPP/QT developers will join us in this endeavour. If you develop a plugin, you can include your name and a donation channel.

Creating a free text editor requires support from users like you. If you'd like to contribute, please consider donating via WeChat.

![Input description picture](6688.png)

## Compilation

**Qt6 only:** this fork builds with Qt6 (`cmake/QtVersionSetup.cmake`); the Qt5
branch has been removed. Required Qt6 modules: Core, Gui, Widgets, Concurrent,
Network, PrintSupport, Xml, Sql, LinguistTools (+ Test for unit tests).
Core5Compat is no longer used; arbitrary encodings (CP1251/KOI8-R/GBK/…) require
Qt6 built with ICU. Use the CMake presets:

```bash
# Linux (Qt6 + Ninja)
cmake --preset linux-x64-qt6
cmake --build --preset linux-x64-qt6
ctest --test-dir build-qt6   # encoding regression tests
# Windows (MSVC 2022 + Qt6): windows-x64-qt6
```

The vendored QScintilla 2.13.1 is patched in this fork to build with Qt6
(local patches, no Core5Compat).

**CMake Toolchain Compilation Instructions (Qt6):**

- Ubuntu/Debian

1. Install compilation environment `sudo apt-get install g++ make cmake ninja-build`
1. Install qt tools and libraries `sudo apt-get install qt6-base-dev qt6-base-dev-tools qt6-l10n-tools libqt6sql6-sqlite libicu-dev`
1. Configure `cmake --preset linux-x64-qt6`
1. Compile `cmake --build --preset linux-x64-qt6`
1. Package `cpack`

- ArchLinux

1. Install compilation environment `sudo pacman -S gcc cmake make ninja`
1. Install qt tools and libraries `sudo pacman -S qt6-base qt6-tools icu`
1. Configure `cmake --preset linux-x64-qt6`
1. Compile `cmake --build --preset linux-x64-qt6`
1. Package: use [AUR/notepad---git](https://aur.archlinux.org/packages/notepad---git) `yay -S notepad---git`
1. Installation:
    - Pre-compiled package add [ArchLinuxCN/notepad---git](https://github.com/archlinuxcn/repo) mirror `yay -S archlinuxcn/notepad---git`
    - Pre-compiled package [Debuginfod/notepad---git-debug](https://wiki.archlinux.org/title/Debuginfod) package `yay -S archlinuxcn/notepad---git-debug`

**Qt Project Compilation Instructions:** 

1) Start by opening qscint/src/qscintilla.pro in either Qt Creator or Visual Studio and compile the qscintilla dependency library.

2) Next, open RealCompare.pro and compile it after loading.

3) Due to the multi-platform compilation, involving Windows/Linux/MacOS, if there are any compilations or problems, please join qq group 959439826. We welcome contributions and code submissions from everyone.

Recently, the code was made available online. However, the commercial comparison function and registration function have been removed for commercial reasons. All other functions have been retained.

4) For Arch Linux and its derivatives, you can install Notepad-- through the AUR using the following command: [notepad---git](https://aur.archlinux.org/packages/notepad---git)
```
yay -S notepad---git
```

## Preview

![Input description picture](png/20221107_160824.png)

![Input description picture](png/6.png)

![Input description picture](png/3.png)

![Input description picture](png/7.png)

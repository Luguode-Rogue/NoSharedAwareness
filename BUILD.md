# Isolated Awareness v14.4 · build 18 · PassingRogue

Source only. Do not install this archive as a game mod. Targets Fallout 4 Windows x64 1.10.163.0. Runtime addresses and layouts are version-specific.

## Build

Use an x64 Native Tools Command Prompt for Visual Studio with MSVC C++17 and Windows SDK. The original build used MSVC 14.51.36231 and SDK 10.0.26100.0. Provide Python 3 and the matching F4SE source tree including Xbyak separately. F4SE_ROOT must contain f4se/PluginAPI.h, f4se/GameThreads.h, f4se_common/ and xbyak/xbyak.h.

    set "F4SE_ROOT=D:\sdk\f4se"
    set "IA_PYTHON=python"
    Source\build_v14.bat

Replace the example path. IA_PYTHON may be an absolute interpreter path. The distribution batch file uses the developer prompt and environment variables in place of machine-specific paths. It preserves the compiler flags. The menu generator writes default settings on each invocation. Use a clean output directory and keep personal settings elsewhere.

The generated _v14_test directory contains F4SE and MCM. Package those two folders at archive root with README.txt. The script does not deploy to the game.

## Source map

- IsolatedAwareness_v14.cpp and IsolatedAwareness.def — entry points, config, tasks and serialization
- IA14Catalog.h — factions, species, actor classification
- IA14Events.h — perception, reports, corpse events, profiling and snapshots
- IA14Hooks.h — version-specific runtime hooks
- make_v14_menu.py — MCM and INI generation

## 中文构建说明

源码包无需安装到游戏。请准备 x64 MSVC 开发者命令提示符、Windows SDK、Python 3 和对应版本的 F4SE 源码与 Xbyak。按上例设置 F4SE_ROOT，在解压目录运行 Source\build_v14.bat。输出位于 _v14_test，每次构建都会重新生成默认配置，不会自动部署。发布用脚本移除了原开发机的固定路径。切勿将此版本的地址直接用于其他游戏版本。

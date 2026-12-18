# NoSharedAwareness 14.5 · CommonLibF4

孤立警戒系统，根据阵营、物种与等级限制敌人共享目击信息与玩家位置。

[上一版 14.4 安装包](https://github.com/Luguode-Rogue/NoSharedAwareness/raw/refs/heads/commonlibf4/Packages/NoSharedAwareness-14.4-CommonLibF4-1.10.163.zip) · [原版源码](https://github.com/Luguode-Rogue/NoSharedAwareness/tree/main)

仅支持 Windows x64《辐射 4》1.10.163.0 和 F4SE 0.6.23。14.5 本地构建请用 MO2 安装 build/package 目录内容，避免同时启用旧版 DLL。未进行游戏内验收。

## 迁移范围

插件入口、版本识别与模块基址改用 [Dear-Modding-FO4/CommonLibF4](https://github.com/Dear-Modding-FO4/commonlibf4/tree/c6f81190cfba97e83751748bcef41dbaf831808a)。使用 CommonLibF4 处理消息、任务及存档序列化，保留原来的记录标识和字段。MCM 入口为「孤立警戒系统」。选择「设置」「Settings」「Настройки」可分别用简体中文、英文、俄文调整同一套参数。升级前保留自定义 INI，详见 [规则说明](README.txt)。

自定义地址和内存布局仍限定在经典版。NG 和 AE 不受支持。CommonLibF4 静态链接，无需单独安装该库。

## 从源码构建

使用带 C++23 支持的 MSVC x64、Windows SDK、xmake 3.x 和 PowerShell 7.4 或更新版。首次配置需要下载依赖。克隆 commonlibf4 分支后，在仓库根目录初始化固定版本的子模块。

    git submodule update --init --recursive

设置环境变量 F4SE_SRC，指向 F4SE 0.6.23 源码的 src 目录（含 common 和 f4se 子目录）。本工程使用其中的 f4se/xbyak 头文件。添加 Python 3 到 PATH。

运行以下命令。默认生成 build/package 安装目录，追加 -Package 才会在 Packages 生成 ZIP。

    pwsh -File ./build.ps1

依赖许可及例外条款见 vendor/commonlibf4 及其 lib/commonlib-shared 目录中的 LICENSE、EXCEPTIONS。构建包附带这些文件。源码见 https://github.com/Luguode-Rogue/NoSharedAwareness/tree/commonlibf4 。

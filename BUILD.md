# 构建 15.6

使用 PowerShell 7.4+、支持 C++23 的 MSVC x64、Windows SDK、xmake 3.x 和 Python 3.10+。首次配置需要准备 xmake 依赖。克隆仓库后在仓库根目录初始化锁定版本的子模块。

    git submodule update --init --recursive

将 F4SE_SRC 环境变量指向 F4SE 0.6.23 源码的 src 目录，其中包含 common 和 f4se。构建使用 f4se/xbyak 头文件。确保当前命令的 PATH 可找到 xmake 与 Python 3。

    pwsh -File ./build.ps1

输出位于 build/package。明确需要压缩包时加 -Package，文件名为 Packages/NoSharedAwareness-15.6-CommonLibF4-1.10.163.zip。菜单通过 Source/make_v14_menu.py 生成，MCM 1.39 读取三个语言入口和十个分类。Source/menu_labels.py 合并三语标签，F4SE Scaleform 更新左栏标题、右侧文字与编辑结果。没有 SWF 编译步骤。

在 x64 开发者 PowerShell 中可运行下列离线模型检查。它只在 build/model 中写入模拟数据，不加载游戏。

    New-Item -ItemType Directory -Force build/model | Out-Null
    cl.exe /nologo /std:c++latest /EHsc /utf-8 /MT /Fo:build/model/MenuModel.obj /Fe:build/model/MenuModel.exe Tests/MenuModel.cpp
    ./build/model/MenuModel.exe

运行时需要经典版 Address Library 对应 1.10.163 的寻址文件。游戏内验收需另行完成。CommonLibF4 及 commonlib-shared 的 LICENSE、EXCEPTIONS 随安装目录提供。

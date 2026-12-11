# 经典《生化危机 2》Steam 日版：Windows 汉化

目标是 x64 Windows 上的 Steam 经典版（应用 4249110），不是重制版。
安装包使用你已有的游戏文件重建独立中文版，不包含原版游戏，不需要安装
Python、压缩工具或修改 PowerShell 执行策略。当前仓库仅含构建材料；
不要把单独编出的 DLL 覆盖到原版目录。

## 安装与恢复

先退出游戏和启动器。解压完整包，双击 Install.cmd。选择 Steam 的
4249110_Biohazard2 游戏目录（里面应有 4249110_Launcher.exe）。
窗口完成校验后，从 Steam 游戏库点「开始游戏」，在语言栏选择「简体中文」。
原有语言继续走原版入口，原版游戏文件、存档和显示设置保持不变。
中文版在 re2zh 子目录使用自己的 dxcfg.ini 和 zh-saves，初次安装采用
独立的默认显示设置。现阶段游戏安装路径需为普通 ASCII 路径，且不能包含
目录联接、网络盘或过长路径。

如需还原，从同一个包运行 Restore-Original.cmd。它会校验并恢复原启动器，
不删除中文版文件及存档。若 Steam 更新覆盖了原启动器，请不要强行用旧版恢复。
未完成的安装或已有中文版会提示，而不是覆写未知文件。

## 开发者构建

运行时从仓库根目录在 Bash 下构建：

    RE2_RUNTIME_TARGET=windows bash build-runtime.sh /新建输出目录

Windows 端使用 Python 3.14+（可用同一个嵌入包运行构建器）和系统自带
.NET Framework C# 编译器组装。需要解压好的已验证 0.6.4 基础包以及
Python.org 的 CPython 3.14.11 x64 embeddable ZIP。构建器先校验基础清单、
Python 包和各差分，再把 Windows 运行时、启动器和依赖集中在新目录：

    python windows/build_bundle.py --base <基础包目录> --native <d3d9.dll> --python-zip <嵌入包.zip> --output <全新输出目录>

不需要修改系统执行策略。安装供普通用户使用时保留整个输出目录，
不要自行替换启动器、清单或 DLL。Windows 和 Proton 使用不同的图形
运行时；房间字库的版式和资源索引共用受校验的基础数据。

迁移旧 Proton 存档时可用可选 Import-Bio2Save.ps1，先预览，显式加
-Apply 才复制。它只转换目标 Windows ANSI 代码页中的文件名，不改原文件
内容，也不会覆盖不同内容的同名文件。该脚本不参与安装和恢复。

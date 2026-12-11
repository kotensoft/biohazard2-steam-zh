# 汉化补丁开发源码

- `runtime/`：面向 Steam 日语版经典《生化危机 2》的 32 位 Direct3D 兼容层源码，包含图形初始化修复、UI、物品和部分文本显示逻辑。匹配表只适用于已知游戏构建，不适用于所有发行版。
- `linux/`：Linux 0.6.4 发行包中的安装、启动、房间字库切换与 ADT 编解码脚本原件。它们需要同一发行包的清单和差分资源，不能只复制这几个脚本安装。
- [道具反馈和小钥匙的中文字库源码](https://github.com/kotensoft/biohazard2-steam-zh/tree/ddc674cfa249c419fbf0422c4b31b325300dee16/localization/ui-atlases)：可逐字节复现 Linux 0.6.4 的两份 BGRA 字库。这个入口只复现原发布词条；改词条时还需同步运行时字位和文本编码，不是完整汉化构建链。
- 不包含游戏本体、存档、测试副本、字库位图或其他二进制资源。Linux 的使用者请从 [0.6.4 发行页](https://github.com/kotensoft/biohazard2-steam-zh/releases/tag/v0.6.4) 下载完整补丁。

## 构建图形层

需要 Bash、Clang、llvm-dlltool 和支持 i386 PE 的 GNU ld。在仓库根目录运行：

    bash build-runtime.sh

生成 `build/d3d9.dll`。若系统默认的 ld 不支持 i386 PE，可用 `PE_LD=i686-w64-mingw32-ld bash build-runtime.sh`。构建不需要游戏文件或管理员权限。

DLL 本身不是安装包。字库、房间资源和平台启动配置需要对应版本；Windows 游戏内兼容性尚未验收，不要用这个 DLL 覆盖正式安装。

# 汉化补丁开发源码

仅适用于指定的经典《生化危机 2》Steam 日版。这个仓库不包含游戏本体、
原版程序或私有测试存档。安装需要你自己的 Steam 游戏。

## 可重建的部分

- runtime/：Windows 与 Proton 运行时。Windows 版核对游戏进程和房间资源，
  在原生图形路径上读取并校验整张底图，再对个别绘制作临时字库替换；不写入
  游戏的底图。Proton 使用原有的房间监控和图形路径。
- windows/：独立中文版的构建、安装、原版启动器恢复。参见
  [Windows 安装与构建](windows/README.md)。
- linux/：已发布 0.6.4 的安装、启动、房间字库选择和 ADT 解包工具。
  需要同版本清单和差分资源；不能只复制脚本安装。
- tools/：受校验的菜单、房间索引和字形工具。
- localization/：可编辑译稿及[实际对白改稿样例](localization/rooms/README.md)。
  译文、字形和布局均可以单独编辑，详见 [房间](localization/rooms/README.md) 和 [其他文本](localization/text/README.md)。

Windows 安装包用经 SHA-256 校验的 0.6.4 差分包作为基础数据，从自有原版
重建独立游戏。冻结的差分可以复建这些资源，但不能把它当成完整编辑工程。
[0.6.4 发行页](https://github.com/kotensoft/biohazard2-steam-zh/releases/tag/v0.6.4)
仍是原 Linux 补丁的下载位置。

## 从原版验证全部汉化资源

    python tools/build_release_assets.py <Steam原版目录> <0.6.4基础包的manifest.json> <新输出目录>
    python tools/build_inventory_description_table.py <新生成的all-desc-records.inc>

这个构建只把基础清单用于校验，不读取任何已生成的差分。它从授权原版、仓库内译文、
字形和布局逐字节重建 582 个静态汉化资源：277 个房间、222 份世界文字字库、
25 份文档、18 份过场、10 份界面、13 份启动前菜单及 17 份运行时字图。
它不会输出原版游戏。Windows 与 Proton DLL 另按下文构建。

## 构建和测试

运行时需要 Bash、Clang、llvm-dlltool 和支持 i386 PE 的 GNU ld。若宿主 ld
不支持 i386 PE，可将 PE_LD 指定为 i686-w64-mingw32-ld。

    bash build-runtime.sh /新建Proton输出目录
    RE2_RUNTIME_TARGET=windows bash build-runtime.sh /新建Windows输出目录
    python -m unittest discover -s tests -p 'test_*.py'

默认目标为 Proton；Windows 发行必须显式选 Windows，二者 DLL 不可混用。
普通用户不需要安装构建工具。单独的 DLL 不能覆盖到原版 Steam 游戏目录。

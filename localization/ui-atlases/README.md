# 0.6.4 中文字库：道具反馈与小钥匙

本目录提供两份随 Linux 0.6.4 发布的独立 BGRA 字库的可编辑汉化输入和生成程序，不是完整汉化工程。无需启动游戏或读取、分发游戏原版数据；也不包含字体文件、二进制补丁、存档或其他生成物。对白、文件译文和其余字库的完整生成链不在这里。

生成依赖 Python 3、Fontconfig、Noto Sans CJK SC Bold，以及与发布环境相符的 librsvg 和 FFmpeg。复现环境是 librsvg 2.63.4、FFmpeg 9.1，程序会核对 Fontconfig 选中的 Bold 字体文件及两份输出的 SHA-256。不一致时不会输出文件；Regular 不能代替 Bold。

```sh
python3 localization/ui-atlases/build.py
python3 localization/ui-atlases/build.py --out ./re2-ui-atlases
```

第一条仅核对哈希；第二条写到必须尚不存在的目录。编辑词条后，若增加或移除字形，需同步核对游戏端字位映射和文本编码；当前命令只验证原版 0.6.4 词条，并不承诺任意改稿无需调整其他资源。

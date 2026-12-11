# 简体中文可编辑文本

`zh-Hans.editorial.json` 保存 25 份文件的中文分行、25 个文件标题，以及
985 条按原始记录哈希索引的中文编辑稿。它只保留中文字段和匹配所需的
最小元数据；不含原版日文/英文台词、游戏二进制、存档和历史测试日志。
空白页与备选分行仍保留结构，不代表缺失游戏素材。

`dialogue_editorial_drafts` 明确是编辑稿，不是已逐条确认的最终文本。
同一个哈希可以出现在不同稿组，不能自行选一条覆盖；应按经过复核的房间
和脚本位置对齐，再通过实际画面验收。不可声称从这份稿件单独重建已发布
补丁。最终补丁仍以实际 Steam 日版输入、固定差分、生成器与逐文件摘要为准。

如需从原编辑归档重新导出这一投影，使用 Python 3.14：

    python tools/export_translation_sources.py <本地编辑归档.tar.zst> <未存在的输出.json>

导出器不会解压通用目录，不复制额外字段，并拒绝可识别的内网地址、机器路径
和账户字段。此文档不记录任何外部环境或原始归档的保存路径。

## 游戏内文件页

\`zh-Hans.editorial.json\` 的 \`document_pages\` 是已对齐正式补丁的中文文档页。
文件名是十六进制序号，页码 2 为标题，0–1 为不改动的原版缩略图。
普通字符串靠左（标题居中），\`["right", "……"]\` 用于右对齐，\`null\` 只用于原版空白页。

    python tools/build_document_pages.py <Steam原版目录> <正式补丁manifest.json> <新输出目录>

构建需要安装 Noto Serif CJK SC、rsvg-convert 和 FFmpeg。
工具已从原版重建全部 25 个文件容器，逐个通过正式补丁散列校验。
编辑后使用 \`--edited\` 构建独立输出；程序仍检查目标宽度、原版文件指纹和页码范围。

## 过场字幕

    python tools/build_cinematic_subtitles.py <Steam原版目录> <补丁manifest.json> <新输出目录>

\`cinematic-subtitles.json\` 保存 18 份过场字幕贴图的逐页译文，含两条开场路线、
剧情序章和后期演出。默认以散列核对正式成品；编辑后使用 \`--edited\`。
编辑模式限制文字在原有字幕范围内，不更改字幕行的播放时序，也不写原游戏文件。

## 启动画面和共用界面

    python tools/build_common_screens.py <Steam原版目录> <补丁manifest.json> <新输出目录>

\`common-screens.json\` 保存 10 份资源的可编辑译文：启动警告、亮度校准、极限战斗开场、
通关提示、角色名、操作设置和三份共用物品命令。资源包含的原版色条、英文栏目标题、
色表以及字幕以外的底图不变。启动警告还需要同一 Steam 安装中的其他官方语言图来验证背景。
默认校验所有成品指纹，改稿后用 \`--edited\` 输出到独立目录。

## 运行时物品和提示

    python tools/build_runtime_glyphs.py <Steam原版目录> <补丁manifest.json> <新输出目录>
    python tools/build_inventory_description_table.py <新生成的all-desc-records.inc>

\`inventory-descriptions.json\` 是 99 条物品说明的最终译文和原版校验指纹。
一次改稿同时重新生成物品表和说明字库，两者要一起测试；改稿模式使用 \`--edited\`。
\`runtime-glyphs.json\` 可改拾取、提示、文档名、打字机和库存名称的字格，
需要与运行时选字位置同步。结果标题和门锁上屏的墨色、透明度设计在
\`runtime-result-art.json\`；每字有 14×14 个可编辑像素，\`--\` 是透明留空。
17 个运行时字图和 99 条物品说明表都已和发行内容完全一致。

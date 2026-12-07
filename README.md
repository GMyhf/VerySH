# VerySH 旧版本恢复档案

本分支是独立的恢复归档。恢复时 main 为 563b20e39d13b71035ed4b4a40cf51f9c7df1ad7；恢复过程未修改当时的工作目录或源码。之后 main 可以正常新增许可与发布文档等提交。

## 已恢复什么

- 49 份项目根目录快照，逐棵保留原始 Git tree，不改文件字节或文件名。
- 原未引用对象中的 469 个 tree、1080 个 blob 均纳入本分支对象可达图。
- 1047 个旧 blob 能关联到目录快照；另外 33 个以原始哈希单独保存。
- 完整快照中可读出的 Studio 版本从 0.2.0 到 0.7.21，并含无版本号的更早平铺 C++ 工程。
- 另外发现 0.6.0 的零散文件，完整性未知，不冒充完整版本。
- 观测到的项目根对象文件时间范围为 2026-10-22T00:01:26.172586+08:00 至 2026-10-26T03:12:59.724972+08:00；另有 1 份根树缺少可用的松散对象文件时间。

## 从哪里查看

- [迭代线索表](recovery/ITERATIONS.md)：按对象文件时间展示，可点击每份源码目录。
- [快照目录](snapshots)：每个子目录是一棵原始源码树。
- [零散文件索引](recovery/LOOSE_FILES.md)：未恢复出原目录关系的文件。
- [完整机器可读清单](recovery/summary.json)、[原始对象清单](recovery/inventory.json)、[文件版本索引](recovery/file-history.json)。
- [单版本恢复工具](recovery/tools/restore.py)：可只提取一个版本到全新目录，不必检出整个归档。

## 必须保留的事实边界

没有找到任何原始 commit 对象。原提交日期、作者、说明和父子关系均未知，本次没有伪造这些信息。
归档提交的日期是本次备份日期，不是旧版本开发日期。
目录展示顺序依据本地松散对象文件 mtime，复制、迁移和解包可能改变它，不能将其当作严格开发时间线。
版本号是从原始 package.json 与 Tauri 配置中直接读出的 Studio 版本，不自动等同于语言运行时版本。
所有旧文件原样保留，包括 GBK 等非 UTF-8 文件和快照中原有的少量构建残留；没有转码、格式化或补写缺失文件。
此次验证只证明对象哈希、目录结构和提取结果一致，不宣称 49 个版本都能编译或运行。

## 恢复一个版本

下载本分支的 recovery/tools/restore.py 后，在已有仓库克隆中运行：

    python restore.py --repo /path/to/VerySH --ref origin/archive/recovered-history --list
    python restore.py --repo /path/to/VerySH --ref origin/archive/recovered-history --snapshot R01 --output /path/to/new-empty-location

输出位置必须不存在；工具不会覆盖已有目录。源码按 Git blob 原始字节写出，并逐文件校验哈希。
只需旧目录中的单个文件时，也可用 git show 读取原始对象：

    git show origin/archive/recovered-history:snapshots/r01-fc562b36fb1a/README.md

## 备份与存储

快照直接引用原树，Git 自动复用相同 blob/tree，不另建 49 个安装包或 ZIP。
本地额外保存了一份约 8.64 MiB 的原未引用对象 pack，路径为 .cache/history-recovery/original-unreachable.pack；它的哈希记录在验证清单中。
远端归档本身已包含全部原对象，恢复不依赖这份本地 pack。

## 已执行的恢复验证

已分别提取 R01（91 文件）和 R49 / Studio 0.7.21（543 文件），每个文件的原始 Git blob 哈希一致；重复提取到已有目录被拒绝。另提取了一个 0.6.0 零散 JSON，哈希一致。未编译或执行旧代码。

## MIT 许可与 AI 协作说明

当前发布为项目有权许可的原创贡献补充标准 MIT License，署名和人机分工见根目录 AUTHORS.md；第三方组件仍保留原许可，见 THIRD_PARTY.md。这些是本次补充的归档根目录文件，snapshots/ 与 loose-files/ 的原始字节、哈希和恢复证据均未重写。

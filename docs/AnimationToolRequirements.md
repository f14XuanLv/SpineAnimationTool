# SpineAnimationTool 功能需求

## 执行边界

- 普通修改操作一次处理一个 `.skel` 文件：读取一个输入 `.skel`，写出至多一个输出 `.skel`。
- `map` 只读取一个输入 `.skel`，写出一个输出 `.skel`。
- `time-diff` 读取一个 input.skel 和一个 reference.skel，输出时长差报告和可选的缩放记录文件；两个输入文件都只读，不被修改。
- `restore` 读取一个 source.skel 和一个 target.skel，写出一个 output.skel；source 和 target 都只读，不被修改。
- 不设计目录级批处理。
- 一次命令只执行一种操作类型。
- 同一种操作可以在一次执行中处理多个动画。
- 修改类操作对每个输入文件只读取一次，在内存中完成操作，最后写出一次输出文件。

## 支持的操作

- `list`：列出动画名称；附加 `--duration` 时同时输出每个动画的时长（秒）和帧数
- `search`：使用一个或多个大小写敏感的通配符搜索动画；`*` 匹配任意长度的字符序列，`?` 匹配一个字符
- `create`：创建多个空动画
- `delete`：删除多个动画
- `freeze`：将多个动画裁剪为仅保留第 0 帧姿态
- `rename`：批量重命名动画，目标名称不能已存在
- `swap`：批量交换成对动画的名称
- `copy`：批量复制动画
- `replace`：用已有动画覆盖另一个已有动画
- `scale`：按非负系数缩放动画时长；系数为 0 时仅保留第 0 帧姿态；缩放记录统一通过 `--scales` 提供
- `map`：使用源名称到目标名称的映射生成结果动画
- `time-diff`：比较 input.skel 和 reference.skel 中的同名动画，输出时长差报告和可选的缩放系数文件
- `restore`：从另一个同源 `.skel` 恢复目标文件中缺失的动画

不同操作类型不在同一次执行中串联。

## 操作文件格式

操作输入文件按 UTF-8 纯文本约定，通常使用 `.txt` 扩展名，不使用 JSON；程序不根据操作文件扩展名进行校验。

当前使用严格格式，不考虑注释、空行、转义或其他额外语法。

### 一元操作

创建、删除、冻结和跨文件恢复使用一元记录，每个动画名独占一行，并使用双引号包裹：

```text
"ani1"
"ani2"
```

### 二元操作

重命名、复制、覆盖替换和映射使用二元记录。旧值或源值在前，新值或目标值在后；交换使用两个需要交换的动画名称。均使用逗号和一个空格分隔：

```text
"old", "new"
```

缩放使用一个带引号的名称和一个不带引号的非负数系数：

```text
"ani", 1.5
```

## 操作语义

### list

列出输入 `.skel` 中的全部动画名称。标准输出默认每行输出一个未加引号的完整动画名称；动画名中的 `/` 不作为层级分隔符。指定 `--output` 时，输出文件使用操作文件格式，每个名称使用双引号包裹。

附加 `--duration` 时输出格式为 `"名称", 秒, 帧数`，标准输出和 `--output` 文件均使用此格式。动画时长取所有时间轴最后一个关键帧时间的最大值，帧数 = 秒 × fps（fps 来自骨骼数据，缺失时按 30 计算）。

### search

使用一个或多个 `--pattern` 搜索输入文件中的动画名称。匹配区分大小写，`*` 匹配任意长度的字符序列，`?` 匹配一个字符；名称中的 `/` 不作为层级分隔符，只按普通字符参与匹配。多个 pattern 使用并集，结果按输入文件中的原始顺序输出且不会重复。标准输出默认每行输出一个未加引号的名称；没有匹配结果时返回退出码 `1`。附加 `--duration` 时标准输出和 `--output` 文件均使用 `"名称", 秒, 帧数` 格式；不附加时，`--output` 文件中的名称使用双引号包裹。

### create

为每个名称创建一个不包含时间轴数据的空动画。已存在的名称导致本次操作失败。

### delete

删除每个指定动画及其全部时间轴数据。名称必须完全匹配。

### freeze

将指定动画的每条时间轴裁剪为最多保留一个时间为 0 的关键帧，删除所有后续关键帧；没有时间为 0 的关键帧的时间轴会被清空。这样动画时长为 0，并保留原动画在第 0 帧的关键帧姿态。动画名称必须存在且不能重复。

### rename

将每行的第一个名称重命名为第二个名称。动画时间轴数据保持不变。源名称必须存在，目标名称不能已存在，且每个源名称和目标名称不能重复。

### swap

交换每行两个已存在动画的名称。每个动画只能参与一次交换；交换不改变动画数据。

### copy

将每行的源动画深拷贝为目标名称。复制包含全部时间轴数据。源名称必须存在，目标名称不能冲突，复制源只从输入文件的原始动画中查找。

### replace

将每行的源动画完整复制到目标动画，覆盖目标动画的全部时间轴数据，但保留目标动画名称和动画在文件中的位置。源名称和目标名称都必须存在，二者不能相同，目标名称不能重复；所有替换基于输入文件的原始动画数据执行，因此可以安全地批量处理互相引用的记录。

### scale

将每条记录对应动画的全部关键帧时间乘以系数，实现时长缩放。曲线控制点存储为归一化比例，不受缩放影响，插值形状保持不变。动画名必须存在且不能重复出现；系数必须为非负数；系数为 1 时数据不变。系数为 0 时不把所有关键帧简单压到同一时间，而是仅保留每条时间轴的第一个时间为 0 的关键帧，删除其余关键帧；没有时间 0 关键帧的时间轴会被清空，因此动画时长为 0。单个动画也通过只包含一条记录的 `--scales` 文件处理。

### restore

命令格式为 `restore --source source.skel --target target.skel --output output.skel --names names.txt`。从 source.skel 深拷贝 names.txt 中列出的动画，追加到 target.skel 并写入 output.skel；目标文件中不能已有同名动画，源动画必须存在且名称不能重复。source.skel 与 target.skel 必须使用相同 Spine 版本；调用方负责保证两个文件同源，并且除动画外的数据和骨骼结构一致。目标文件的其他动画及数据保持不变。

### map

将每行的源动画复制为目标动画。源名称必须存在，目标名称不能重复。输出结果只保留映射后的目标动画，每个目标动画拥有独立的数据副本。

### time-diff

命令格式为 `time-diff --input input.skel --reference reference.skel --diff-output diff.txt [--scales-output scales.txt]`。只处理两个文件中同名的动画；input 中没有对应 reference 动画，或 reference 中没有对应 input 动画时，都不写入报告。

`diff-output` 报告每行 `"名称", ±秒, ±帧`，数值为 input 动画时长减去 reference 动画时长；帧数按 reference 的 fps 换算，不足 0.01 帧的差值归零。`scales-output` 每行 `"名称", factor`，正常情况下 factor = reference 动画时长 ÷ input 动画时长，是 `scale` 命令的合法批量输入。当 reference 和 input 时长都为 0 时 factor 为 1；当 input 时长为 0 且 reference 时长大于 0 时 factor 为 `inf`。`scale` 遇到 factor 为 1 时不修改动画；遇到 `inf` 时给出警告并跳过。

## 命令形式

```text
SpineAnimationTool.exe list --input <input.skel> [--output <output.txt>] [--duration]
SpineAnimationTool.exe search --input <input.skel> --pattern <pattern> [--pattern <pattern> ...] [--output <output.txt>] [--duration]
SpineAnimationTool.exe create --input <input.skel> --output <output.skel> --names <names.txt>
SpineAnimationTool.exe delete --input <input.skel> --output <output.skel> --names <names.txt>
SpineAnimationTool.exe freeze --input <input.skel> --output <output.skel> --names <names.txt>
SpineAnimationTool.exe rename --input <input.skel> --output <output.skel> --pairs <pairs.txt>
SpineAnimationTool.exe swap --input <input.skel> --output <output.skel> --pairs <pairs.txt>
SpineAnimationTool.exe copy --input <input.skel> --output <output.skel> --pairs <pairs.txt>
SpineAnimationTool.exe replace --input <input.skel> --output <output.skel> --pairs <pairs.txt>
SpineAnimationTool.exe scale --input <input.skel> --output <output.skel> --scales <scales.txt>
SpineAnimationTool.exe map --input <input.skel> --output <output.skel> --pairs <pairs.txt>
SpineAnimationTool.exe time-diff --input <input.skel> --reference <reference.skel> --diff-output <diff.txt> [--scales-output <scales.txt>]
SpineAnimationTool.exe restore --source <source.skel> --target <target.skel> --output <output.skel> --names <names.txt>
```

命令行参数使用上述命名参数。全局帮助使用 `--help` 或 `-h`，命令帮助使用 `<command> --help` 或 `<command> -h`。命令行参数错误、未知命令或未知选项返回退出码 `2`；文件读写、数据处理失败以及 `search` 没有匹配结果返回退出码 `1`；成功返回 `0`。

## 依赖来源

项目架构、Spine runtime 集成、骨骼数据模型、JSON 依赖和各版本读写器来源于：

<https://github.com/f14XuanLv/SpineSkeletonDataConverter>

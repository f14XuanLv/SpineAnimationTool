# SpineAnimationTool

用于查询和修改单个 Spine `.skel` 文件中动画的命令行工具。

## 依赖

Spine 运行时和骨骼数据读写器来自 Git submodule：

<https://github.com/f14XuanLv/SpineSkeletonDataConverter>

子模块固定在 `main` 分支的指定 commit。首次克隆后初始化：

```bat
git submodule update --init --recursive
```

支持 Spine 3.5、3.6、3.7、3.8、4.0、4.1 和 4.2。

## 构建

```bat
cmake -S . -B build
cmake --build build --config Release --target SpineAnimationTool
```

可执行文件：

```text
build/Release/SpineAnimationTool.exe
```

## 测试

测试使用 `pytest`，测试骨骼文件位于 `test/skels`，文本操作文件位于 `test/txts`。先完成 Release 构建，再使用安装了 `pytest` 的 Python 执行：

```powershell
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8; & "path\to\python.exe" -m pytest -q
```

测试输出文件使用 pytest 的临时目录，不会修改 `test/skels` 中的样本文件。

## 使用

```text
SpineAnimationTool.exe list   --input input.skel [--output output.txt] [--duration]
SpineAnimationTool.exe search --input input.skel --pattern "pattern" [--pattern "pattern" ...] [--output output.txt] [--duration]
SpineAnimationTool.exe create --input input.skel --output output.skel --names names.txt
SpineAnimationTool.exe delete --input input.skel --output output.skel --names names.txt
SpineAnimationTool.exe freeze --input input.skel --output output.skel --names names.txt
SpineAnimationTool.exe rename --input input.skel --output output.skel --pairs pairs.txt
SpineAnimationTool.exe swap   --input input.skel --output output.skel --pairs pairs.txt
SpineAnimationTool.exe copy   --input input.skel --output output.skel --pairs pairs.txt
SpineAnimationTool.exe replace --input input.skel --output output.skel --pairs pairs.txt
SpineAnimationTool.exe scale  --input input.skel --output output.skel --scales scales.txt
SpineAnimationTool.exe map    --input input.skel --output output.skel --pairs pairs.txt
SpineAnimationTool.exe time-diff --input input.skel --reference reference.skel --diff-output diff.txt [--scales-output scales.txt]
SpineAnimationTool.exe restore --source source.skel --target target.skel --output output.skel --names names.txt
```

命令行参数使用命名参数。使用 `SpineAnimationTool.exe --help` 或 `SpineAnimationTool.exe -h` 查看完整命令列表，使用 `SpineAnimationTool.exe <command> --help` 或 `SpineAnimationTool.exe <command> -h` 查看单个命令的用法。

命令行参数错误、未知命令或未知选项返回退出码 `2`；文件读写、数据处理失败以及 `search` 没有匹配结果返回退出码 `1`；成功返回 `0`。

`list` 和 `search` 默认向标准输出写入未加引号的动画名称，每行一个。附加 `--duration` 时输出 `"名称", 秒, 帧数`；指定 `--output` 时输出操作文件格式，名称始终使用双引号包裹。

操作说明：

- `list`：列出全部动画。附加 `--duration` 时每行输出 `"名称", 秒, 帧数`，帧数 = 秒 × fps（fps 来自骨骼数据，缺失时按 30 计算）。
- `search`：按一个或多个通配符搜索动画。`*` 匹配任意长度的字符序列，`?` 匹配一个字符；匹配区分大小写，动画名中的 `/` 只是普通字符。多个 `--pattern` 使用并集，结果按原文件顺序输出且不会重复；没有匹配结果时返回退出码 `1`。
- `create`：创建空动画。
- `delete`：删除动画。
- `freeze`：将指定动画裁剪为只保留时间为 0 的关键帧，删除所有后续关键帧，使动画时长变为 0；没有时间 0 关键帧的时间轴会被清空。
- `rename`：重命名动画，目标名称不能已存在。
- `swap`：交换成对动画的名称。
- `copy`：深拷贝动画。
- `replace`：用源动画的全部时间轴数据覆盖目标动画，保留目标动画名称；源和目标都必须是已有动画。
- `scale`：按系数缩放动画时长，所有关键帧时间 × factor（factor ≥ 0），曲线形状不变；factor 为 0 时改为只保留第 0 帧姿态并使时长归 0。使用 `--scales scales.txt` 指定缩放记录，单个动画也使用只有一行记录的缩放文件。
- `map`：按源名称到目标名称的映射复制动画。
- `time-diff`：比较 input 和 reference 中的同名动画，使用 `--diff-output` 输出时长差报告，可选使用 `--scales-output` 输出可供 `scale` 使用的缩放记录。
- `restore`：使用 `--source source.skel --target target.skel --output output.skel --names names.txt`，从 source 将指定动画恢复到 target；目标中不能已有同名动画，两个文件必须使用相同 Spine 版本且应保持同源、骨骼结构一致。

`time-diff` 只处理两个文件中的同名动画。`diff.txt` 每行 `"名称", ±秒, ±帧`，数值为 input 动画时长减去 reference 动画时长，帧数按 reference 的 fps 换算；`scales.txt` 每行 `"名称", factor`，正常情况下 factor = reference 时长 ÷ input 时长，可直接作为 `scale` 命令的批量输入。当 reference 和 input 都为 0 时 factor 为 1；当 input 为 0 而 reference 大于 0 时 factor 为 `inf`。`scale` 遇到 factor 为 1 时跳过，不修改动画；遇到 `inf` 时给出警告并跳过。

## Spine 皮肤 Mod 制作工作流

`map` 主要用于为游戏制作 Spine 皮肤 Mod：将第三方角色的动画复制并重命名为游戏原角色所使用的动画名称。

例如，游戏逻辑角色 A 的 `.skel` 中有 443 个动画：

```text
idle_A
walk_A
run_A
swin_A1
swin_A2
...
```

第三方自定义角色 B 的 `.skel` 中有 229 个动画：

```text
idle_B
walk_B
dash_B
swin_B
...
```

为了让角色 B 的骨骼文件能够被角色 A 的游戏逻辑使用，需要把角色 B 的动画按照语义映射到角色 A 的动画名称。由于 `map` 的每条记录都是一次复制并重命名，因此同一个角色 B 动画可以映射到多个角色 A 动画，从而将 229 个源动画扩展为 443 个目标动画。

推荐工作流：

1. 使用 `list` 分别列出角色 A 和角色 B 的全部动画名称：

   ```bat
   SpineAnimationTool.exe list --input characterA.skel --output characterA.txt
   SpineAnimationTool.exe list --input characterB.skel --output characterB.txt
   ```

2. 将角色 A 和角色 B 的动画列表交给 LLM，并使用类似下面的提示词生成 `map.txt`：

   ```text
   你需要为 Spine 皮肤 Mod 生成动画映射文件 map.txt。

   map 的功能：每一行将角色 B 的一个已有动画复制一份，并重命名为角色 A 的一个目标动画名称。
   map 执行后只保留映射生成的动画，不保留未出现在目标名称中的其他动画。
   同一个角色 B 源动画可以被重复使用，映射到多个不同的角色 A 目标动画。

   请根据角色 A 和角色 B 的动画名称、前缀、后缀及其语义进行匹配：
   - map 记录总数必须等于角色 A 原始动画总数；
   - 角色 A 的每一个动画名称必须恰好作为一个目标名称出现；
   - 目标名称不能重复，不能遗漏任何角色 A 动画；
   - 源名称必须来自角色 B 的现有动画，不能自行臆造或修改源名称；
   - 充分利用角色 B 中已有的动画，优先为每个角色 A 动画选择语义最接近的源动画；
   - 当角色 B 的动画数量少于角色 A 时，允许并应该重复使用语义合适的角色 B 动画；
   - 例如角色 B 没有比 dash_B 更接近角色 A 的 run_A 语义的动画时，可以将 dash_B 映射为 run_A；
   - 例如角色 B 没有 swin_B1、swin_B2 这种与角色 A 的 swin_A1、swin_A2 对应的动画组，但是有一个 swin_B 时，可以将 swin_B 重复映射为角色 A 的 swin_A1 和 swin_A2；
   - 只输出 map.txt 内容，不要输出解释、Markdown 代码围栏或其他文本。

   角色 A 动画列表：
   （粘贴 characterA.txt 的完整内容）

   角色 B 动画列表：
   （粘贴 characterB.txt 的完整内容）
   ```

3. `map.txt` 的每行使用“角色 B 源动画、角色 A 目标动画”的格式。示例：

   ```text
   "idle_B", "idle_A"
   "walk_B", "walk_A"
   "dash_B", "run_A"
   "swin_B", "swin_A1"
   "swin_B", "swin_A2"
   ```

4. 使用 `map` 生成可以被角色 A 逻辑使用的角色 B `.skel`：

   ```bat
   SpineAnimationTool.exe map --input characterB.skel --output characterB_mapped.skel --pairs map.txt
   ```

5. 使用 `time-diff` 比较映射结果与角色 A 原版动画的时长，并生成差异报告和缩放系数：

   ```bat
   SpineAnimationTool.exe time-diff --input characterB_mapped.skel --reference characterA.skel --diff-output diff.txt --scales-output scales.txt
   ```

   `diff.txt` 每行为 `"目标名称", ±秒, ±帧`，即 input 动画时长减去 reference 中同名动画时长。`scales.txt` 每行为 `"目标名称", factor`，factor = 角色 A 时长 ÷ 映射结果时长，是可直接使用的 `scale` 批量输入文件。两个文件中只有同名动画会写入报告；当两个时长都为 0 时 factor 为 1，当映射结果时长为 0 而角色 A 时长大于 0 时 factor 为 `inf`。

   6. 拿到 `diff.txt` 和 `scales.txt` 后，有三种时长对齐方式：

   a. **全手动**：把 `characterB_mapped.skel` 导入 Spine Pro，根据 `diff.txt` 逐条手动调整动画时长（更精细）。

   b. **全自动**：直接对映射结果执行一次 `scale`，一键对齐全部时长（省事）：

   ```bat
   SpineAnimationTool.exe scale --input characterB_mapped.skel --output characterB_aligned.skel --scales scales.txt
   ```

   c. **混合**：编辑 `scales.txt`，保留想自动对齐的行、删掉想手动修改的行，执行 `scale` 后再导入 Spine Pro，对剩余部分手动修改。

`map` 的结果只包含映射文件中的目标动画，不会保留角色 B 中未被映射的动画。每个目标动画都是源动画的一份独立拷贝。源动画必须存在，目标名称不能重复；同一个源动画可以映射到多个不同目标名称。

生成的 `characterB_mapped.skel` 可以注入游戏进行测试，之后再根据实际效果手动调整 `map.txt` 并重复转换。

## 操作文件格式

操作文件按 UTF-8 纯文本约定，每行一个带引号的名称；程序不检查操作文件扩展名，但不接受空行、注释或其他额外语法：

```text
"idle"
"walk"
"attack/slash"
```

`rename`、`copy` 和 `map` 使用两个名称，源名称在前；`swap` 使用两个需要交换的动画名称：

```text
"old_idle", "idle"
"old_walk", "walk"
```

`scale` 的批量文件使用一个带引号的名称和一个不带引号的非负数系数：

```text
"idle", 1.5
"walk", 0.8
```

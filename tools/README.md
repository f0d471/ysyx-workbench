# 工程工具

## first-run.py

用于安装后自动检查 NEMU 内置镜像和 Verilator C++ 示例。日常交互实验的 Shell 入口见 [开发环境](../docs/开发环境.md) 的「日常使用」一节。必须通过 YSYX 的 WSL 隔离入口调用。

```powershell
& ..\..\..\..\Tools\wsl-sandbox\sandbox.ps1 -Action Run -Project ysyx -Command @('python3', '-B', 'tools/first-run.py')
```

以上命令在 StudyLab/projects/ysyx/ysyx-workbench 目录执行；从 Workspace 根执行时，入口为 .\Tools\wsl-sandbox\sandbox.ps1。

- 默认检查两个组件；--component nemu 或 --component verilator 可只检查一个。
- 没有 NEMU 配置时，使用官方 Kconfig 默认值生成配置；已有配置不会重置。
- NEMU 通过 help、c、q 运行内置四指令镜像，以 GOOD TRAP、指令数和退出状态共同判定。
- Verilator 使用登记的 5.052 工具，复制随安装提供的 make_hello_c 官方源码到 YSYX/cache/first-run/verilator，以 -j1 构建并运行，检查 Hello World 输出。
- 工具不会实现课程中尚未完成的 CPU 或操作系统功能。

依赖、初始化与日志索引见 [开发环境](../docs/开发环境.md)。
## nvboard-startup.py

构建 NVBoard 上游 example，通过 WSLg 启动并观察 5 秒后终止进程。窗口关闭由检查工具发起，不是示例程序自行结束。此检查覆盖示例的编译和有限时启动，不验证拨码、键盘、VGA 等全部功能。

从 Workspace 根目录运行：

```powershell
& .\Tools\wsl-sandbox\sandbox.ps1 -Action Run -Project ysyx -Gui -Command @('python3', '-B', 'tools/nvboard-startup.py')
```

普通运行不加 -Gui 时使用 SDL dummy 驱动；这个图形检查显式启用 WSLg X11 和软件渲染。

## cpu-images.sh

在 Workspace 根运行 `& .\Tools\wsl-sandbox\sandbox.ps1 -Action Shell -Project ysyx`。进入 /workspace/ysyx-workbench 后使用以下命令。

```bash
bash tools/cpu-images.sh             # dummy add wrong
bash tools/cpu-images.sh dummy       # 单项构建
bash tools/cpu-images.sh --all       # 本版共 36 项
cd "$NEMU_HOME"
build/riscv32-nemu-interpreter -b ../am-kernels/tests/cpu-tests/build/dummy-riscv32-nemu.bin
```

最后两行单独运行已有 NEMU。Capstone 从当前目录相对加载，须先进入 nemu。D3 起点预期在 PC 0x80000000 报非法指令，退出码 1。镜像构建和客户执行分开判定。

am-kernels 按 init.sh 的 ics2026 分支独立保留 Git，版本见 [sources.json](../docs/sources.json)。新检出主仓后在工作台根目录恢复依赖，已有目录不要重复克隆。

```bash
git clone --branch ics2026 https://github.com/NJU-ProjectN/am-kernels.git am-kernels
git -C am-kernels checkout --detach 9c433f7cf4b4e05d09543bf7e269b23502d1b2b6
```

脚本沿用 cpu-tests 的 NAME、SRCS 和 AM Makefile，逐个调用 image，保留子 make 失败码。产物位于 am-kernels/tests/cpu-tests/build/，分别为 .elf、.bin 和 .txt。默认 Linux 交叉编译器在此环境缺少 gnu/stubs-ilp32.h，单加 -ffreestanding 仍会在 klib 的 limits.h 失败。D5 起 AM 默认使用 riscv64-unknown-elf-gcc 14.2.0 与 -ffreestanding，保持 AM 的 rv32im_zicsr 和 ilp32 配置。切换工具链后需重建 AM 和 klib 归档，避免复用旧对象。

## D5 正式回归

am-kernels 是独立仓。新检出时在上面的 9c433f7 基线上执行一次
`git -C am-kernels am ../tools/am-kernels-d5.patch`，恢复 memtest 和汇总修正。
已有本地提交 a8612c9 的目录跳过此步，不能重复应用。用 `git -C am-kernels diff 9c433f7 --stat` 检查两个文件。

在 ysyx 沙箱内从工作台根目录运行，使用已配置的 riscv32 NEMU、Capstone 及空构建目录。

```bash
make -C nemu
bash tools/check-klib.sh
bash tools/cpu-images.sh --all
python3 tools/d5.py
```

宿主夹具对 libc 和自写对象执行相同的字节检查。CPU 验收先固定源清单，用 objcopy 重建 ELF 对应的裸镜像，逐字节相等后运行。检查的是 image 阶段产物，若已经执行 insert-arg 请重新生成镜像。wrong 在本配置必须以 1 退出且在 0x80000030 报 BAD。布局变动先查反汇编再调整判据。普通 make run 的记分牌无法证明 wrong 的失败原因。

追踪前后检查分支与 HEAD。若中途失败先停止所有并行构建，保存 git status、reflog、暂存和未暂存差异以及未跟踪文件，查明原开发分支后再恢复。不要在 tracer-ysyx 上继续构建或提交。

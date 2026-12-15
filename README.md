# 小彭大典 · 非官方续写版

保留[小彭老师和原项目贡献者的原稿](https://github.com/parallel101/cppguidebook)，在原目录里续写 30 章，另写了 18 章。生成的网页可离线读。展开正文里的「跑一下」，同一页就有完整源码、输入、构建命令和预期输出。

想先审一章，可以对照[《auto 神教》原文](continuation/original/docs/auto.md)、[续写](continuation/additions/auto.md)和[转发实验](docs/examples/90_relay/main.cpp)。新增章节从[接着学](continuation/extensions/continuation-extra.md)开始。原稿快照、补写及版本说明见[跑案例与版本](continuation/reader.md)。

## 生成能双击打开的书

从 GitHub 克隆或下载并解压后，在有 `CMakePresets.json` 的目录里执行。只读书需要 Python 3.10+，不需要先装 C++。第一次安装依赖需要网络。

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe tools\build_continuation.py
.\.venv\Scripts\python.exe tools\check_book.py --site
Start-Process .\site\index.html
```

Linux 和 macOS 使用 `python3 -m venv .venv`，随后用 `.venv/bin/python`，脚本路径改用正斜杠。用浏览器打开 `site/index.html`，正文搜索也可以离线使用。如需边改边看，可用虚拟环境的 Python 运行 `tools/build_continuation.py --serve`。修改分章稿后重新执行构建脚本来合并正文。

## 编译一个例子

使用 CMake 3.25+、Ninja 和支持 C++20 的编译器。Windows 可在 MSYS2 UCRT64 中安装 GCC、CMake 和 Ninja，也可使用 Visual Studio 的 x64 开发者终端。详见[环境章的补充步骤](continuation/additions/platform.md)。

```sh
cmake --preset debug
cmake --build --preset debug --target 90_relay
ctest --preset debug -V -R "^90_relay$"
```

先直接调用，再加一层转发，再分别试 `move` 和 `forward`。四行依次是 `LR`、`LL`、`RR`、`LR`。

要编译并核对全部常规案例，第二行去掉 `--target 90_relay`，第三行用 `ctest --preset debug`。只有 C++20 工具链时把三处 `debug` 换成 `cxx20`。模块、实验性反射和 CUDA 分别用 `modules`、`reflection`、`cuda`，依赖见书中对应章节。

## 书稿与案例

- `continuation/original` 保存原站快照，构建时按 Git 对象哈希逐项检查。
- `continuation/additions` 按原章标题插入续写，`continuation/extensions` 收录独立章节。
- `docs/examples` 是运行和展示共用的源码。`stdout.txt` 记录预期输出。`tools/check_book.py --site` 还会核对网页实际嵌入的程序。
- `build`、`site` 和 `.venv` 是本地生成目录，不随 Git 分发。

原稿与改编文字沿用 [CC BY-NC-SA 4.0](continuation/original/LICENSE)。

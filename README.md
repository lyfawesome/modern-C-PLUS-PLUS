# 小彭大典 · 本地续写

打开 `site/index.html` 开始读。正文里的「跑一下」列出完整案例的源码、构建命令和预期输出。原稿在 `continuation/original`，续写在 `continuation/additions` 和 `continuation/extensions`，案例在 `docs/examples`。

## 编一个例子

从这个目录执行。用 MSYS2 UCRT64 的 Windows 用户先确认终端找得到 GCC、CMake 和 Ninja。走 Visual Studio 的用 x64 开发者终端，命令见书中的环境章。

```powershell
cmake --preset debug
cmake --build --preset debug --target 01_hello
ctest --preset debug -V -R '^01_hello$'
```

想编全套，把第二行的 `--target 01_hello` 去掉。想跑已编好的全部常规测试，执行 `ctest --preset debug`。C++20 工具链可改用 `cxx20` 预设，打印问候改用 `01_stream`。

## 重新生成网页

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe tools\build_continuation.py
```

Linux 和 macOS 用 `.venv/bin/python` 执行后两步，脚本路径用 `tools/build_continuation.py`。构建产物仍在 `site`，附带高亮和公式资源，可以离线读。想在本机启动预览服务器，在构建脚本后加 `--serve`。

原作出自小彭老师与原项目贡献者。原稿和改编文字沿用 [CC BY-NC-SA 4.0](continuation/original/LICENSE)。

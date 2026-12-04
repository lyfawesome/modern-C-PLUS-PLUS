<!-- after: ### IR 汇编和 IR 字节码的不同之处 -->

`.ll` 内容可以用编辑器看。把后缀改成 `.bc`，也不会突然冒出一份二进制。`llvm-as` 才负责把文本 IR 写成 bitcode，`llvm-dis` 让它重新写出文本。正如把 `.cpp` 改叫 `.exe` 并不能编译一样，这些后缀只是给人看的。

<!-- after: ## 汇编语言（ASM） -->

两边都有 `-S`，差的那一个开关是 `-emit-llvm`。带上它，Clang 在 LLVM IR 停下。去掉它，`-S` 给目标 CPU 的汇编。再换 `-c`，输出对象文件。想看哪一版就让它停在哪一版，别用十六进制编辑器猜手里的文件究竟是哪一步。

<!-- append -->

## 票价里的 `if` 没了，过零站还收不收费？

这次让 Clang 编一小段 C++。`fare(3)` 收 550，`fare(0)` 收起步价 250。拿同一份 `fare.cpp` 看未优化和优化后的文本。下列命令从本书工程根目录执行，也需要能找到同一工具链的 Clang、`llvm-as`、`llvm-dis` 和 `opt`。先用 `cmake --preset debug` 建出 `build` 目录。

```sh
clang++ -O0 -S -emit-llvm docs/examples/33_llvm/fare.cpp -o build/fare-o0.ll
clang++ -O2 -S -emit-llvm docs/examples/33_llvm/fare.cpp -o build/fare-o2.ll
```

这回实测 `-O0` 里有 `br i1`，拿比较条件跳到不同基本块。`-O2` 用 `select` 从两个计算结果挑一个，少抄了几个基本块。那起步价到底还在不在？只数分支数不算，拿优化后的 IR 编回对象，再把售票程序接回来。

```sh
clang++ -c build/fare-o2.ll -o build/fare-ir.o
clang++ -std=c++20 docs/examples/33_llvm/main.cpp build/fare-ir.o -o build/33_from_ir
```

运行 `./build/33_from_ir`，Windows 输出文件可命名 `build/33_from_ir.exe` 再运行。结果是 `550 250`，零站并没有因为少一条分支就送你白坐。目标和版本不同，IR 就可能另一副样子，两个实参的结果这里得照原样。

想指定几个优化 pass 再比一遍？`-O0` 常给函数加 `optnone`，直接让 `opt` 去优化，许多 pass 看见这个属性就跳过。让 Clang 在这次生成 bitcode 时关闭它。

```sh
clang++ -O0 -Xclang -disable-O0-optnone -emit-llvm -c docs/examples/33_llvm/fare.cpp -o build/fare.bc
opt "-passes=mem2reg,instcombine,simplifycfg" -S build/fare.bc -o build/fare-after.ll
```

手边还没有 LLVM 命令，也可以先用下面的 C++ 版把两笔账跑对。

<!-- lab: 33_llvm -->

[Clang · 编译在哪一步停](https://clang.llvm.org/docs/CommandGuide/clang.html) · [LLVM · 生成 IR 的过程](https://llvm.org/docs/tutorial/MyFirstLanguageFrontend/LangImpl03.html) · [`opt` 命令手册](https://llvm.org/docs/CommandGuide/opt.html)

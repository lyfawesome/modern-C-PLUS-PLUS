<!-- end: ##### 指针类型 -->

> {{ icon.tip }} 上面带星号的是旧版 LLVM 的写法。下面新版输出里的 `ptr` 是[不透明指针](https://llvm.org/docs/OpaquePointers.html)。光看 `ptr` 这三个字母，连指向 `char` 还是 `int` 都分不出来。看见 `load i32, ptr %p` 才知道这次从 `%p` 读一个 `i32`。

<!-- after: ##### 结构体类型 -->

```cpp
struct Pair { char tag; int n; };
extern "C" int read_n(Pair const* p) { return p->n; }
```

`p` 只写个 `ptr`，那编译器怎么知道第二个成员离开头有多远？看一下取地址的那句。这里省掉了中间转存参数的几行。

```llvm
%struct.Pair = type { i8, i32 }

define i32 @read_n(ptr %p) {
  %addr = getelementptr %struct.Pair, ptr %p, i32 0, i32 1
  %n = load i32, ptr %addr
  ret i32 %n
}
```

`getelementptr` 自己把 `%struct.Pair` 又带上了。第一个下标 0 是 `p[0]`，第二个下标 1 是它的第 1 号成员，也就是 `n`。这两个下标都从 0 开始。

第二个下标是 1，可不表示偏移一个字节。在这台机器上 `int` 按四字节对齐，`tag` 后面空三字节，`n` 从偏移 4 开始。把这段 C++ 用 `clang++ -O1 -S -emit-llvm pair.cpp -o pair.ll` 编一遍，甚至能看到另一种写法。

```llvm
%2 = getelementptr inbounds nuw i8, ptr %0, i64 4
```

这次按 `i8` 为单位向后数四个。两种写法最后算出的都是 `&p->n`。真要取出整数，还得轮到下一句 `load`。[LLVM 用数组下标解释 getelementptr](https://llvm.org/docs/GetElementPtr.html)

<!-- end: #### `call` 调用其他函数 -->

你可能早就想问了，`printf` 打印了一大串英文，最后怎么冒出来一个 `i32`？

把刚才的 C++ 改一行。

```cpp
int main() {
    return std::printf("Hello, world!");
}
```

保留 `#include <cstdio>`，把文件存为 `a.cpp`，执行 `clang++ -O0 -S -emit-llvm a.cpp -o a.ll`。在 `a.ll` 里搜 `@main`，找到函数体的最后两句。这里沿用上面直接调用 `@printf` 的平台，别的平台还可能先调一层包装函数。

```llvm
%1 = call i32 (ptr, ...) @printf(ptr noundef @.str)
ret i32 %1
```

上次把 `%1` 晾在一边，另写一句 `ret i32 0`。这次 `main` 把 `%1` 原封不动交了出去。打印成功时，`printf` 返回打印了多少个字符。`Hello, world!` 一共 13 个，数组长度却是 14，结尾的 `\0` 负责叫停，没印出来。

`i32 (ptr, ...)` 说的是函数类型，返回一个 32 位整数，第一个参数是指针，后面还可以跟别的参数。`@printf` 后面那对括号里才是这次实际给的参数。`@.str` 本来就是地址，当然不必先 `load` 出整整十四个字节塞给 `printf`。

<!-- end: #### 案例 -->

```sh
opt -S -passes=mem2reg a.ll -o a-opt.ll
```

打开一看，三个 `alloca`，三个 `store`，一个 `load`，一个都没少。辛辛苦苦编译了半天 LLVM，优化了个寂寞？

回去看 `attributes #0` 那一大排英文，中间有个 `optnone`。前端特意交代了这段代码先别优化。想让前端少做一点，又想点名让 `mem2reg` 来做，就把刚才的 `a.cpp` 再编一次。

```sh
clang++ -O0 -Xclang -disable-O0-optnone -S -emit-llvm a.cpp -o a.ll
opt -S -passes=mem2reg a.ll -o a-opt.ll
```

这次函数体只剩两句。

```llvm
%1 = add nsw i32 0, 1
ret i32 %1
```

早知道 `a` 是 0，为什么还要把 0 存进 `%2` 指着的地方，再从那个地方读出来？把后面用到的 `a` 直接换成 0，原来那块地址也没有人要了。至于 `b`，你回头看，刚才写的可是 `return a + 1;`，哪儿用过 `b`？

那为什么连 `0 + 1` 都懒得算？你只点名叫了 `mem2reg` 呀。再叫一位。

```sh
opt -S "-passes=mem2reg,instcombine" a.ll -o a-opt.ll
```

```llvm
ret i32 1
```

[opt 选择优化步骤的用法](https://llvm.org/docs/CommandGuide/opt.html)

<!-- end: ## 基本块与分支 -->

刚才把 `a` 换成 0 太容易了。现在请问，`return n;` 里面的 `n` 应该换成几？

```cpp
extern "C" int pick(int x) {
    int n;
    if (x < 0)
        n = 7;
    else
        n = 9;
    return n;
}
```

`extern "C"` 是为了在下面能直接搜到 `pick` 这个名字。先用配套的 `main.cpp` 调三次，`pick(-2)`、`pick(0)`、`pick(2)`，打印 `7 9 9`。

<!-- lab: 73_branch -->

把 `pick.cpp` 和 `main.cpp` 拷到同一个练习目录，接下来在这个目录做实验。以下用同一套 Clang 和 LLVM 22.1.7，省略不影响阅读的属性和注释。

```sh
clang++ -O0 -Xclang -disable-O0-optnone -S -emit-llvm pick.cpp -o pick.ll
opt -S -passes=mem2reg pick.ll -o pick-ssa.ll
```

```llvm
define i32 @pick(i32 %0) {
  %2 = icmp slt i32 %0, 0
  br i1 %2, label %3, label %4

3:
  br label %5

4:
  br label %5

5:
  %.0 = phi i32 [ 7, %3 ], [ 9, %4 ]
  ret i32 %.0
}
```

又没有 `alloca` 了。那 7 和 9 都放哪儿了？

先别忙着猜。请从上往下找找，哪一句给 `%.0` 赋值？只有倒数第二句。C++ 里两条路各写一次 `n`，到了这份 IR 里，同一个名字只有一处定义。这就叫静态单赋值，英文缩写 SSA。`%.0` 和形参 `%0` 是两个名字，那个点可不能漏看。

先从 `%0 = -2` 这次调用看。`icmp slt` 按有符号整数比较，-2 小于 0，产生一个真的 `i1`。`br` 取第一个目的地，到了 3 号块。3 号块就一句话，去 5 号块。

再从 `%0 = 0` 这次调用看。0 小于 0 吗？不小于。所以先去 4 号块。4 号块也只有一句话，去 5 号块。

这两个块岂不是完全一样！把它们合并不就好了？

等一下。5 号块开头那句 `phi` 还要问你**从哪儿来的**。从 3 号块过来就取 7，从 4 号块过来就取 9。要是只把两条路直接并上，到了这里你就回答不上来了。

从一个入口开始，一直顺着执行，直到最后一条指令才决定下一步往哪里走，这样一段叫基本块。刚才还有个没写名字的入口块，编号 1 已经给它占了，所以第一条比较指令从 `%2` 开始编号。

### 别光看，改它一行

把 `pick-ssa.ll` 复制一份叫 `swapped.ll`，只交换 `phi` 里的 7 和 9，块号别动。

```llvm
%.0 = phi i32 [ 9, %3 ], [ 7, %4 ]
```

```sh
clang++ -c swapped.ll -o swapped.o
g++ main.cpp swapped.o -o swap
./swap
```

打印 `9 7 7`。这回改的连 C++ 源码都不是。这里的 GCC 和 Clang 同用 MSYS2 UCRT64 目标环境，Windows 下可写 `./swap.exe`。如果平常就用一套配置好标准库的 Clang，把链接那行的 `g++` 也写成 `clang++` 即可。

[LLVM 教程里生成分支和 phi 的例子](https://llvm.org/docs/tutorial/MyFirstLanguageFrontend/LangImpl05.html) · [Miguel Young de la Sota 讲 LLVM IR](https://mcyoung.xyz/2023/08/01/llvm-ir/)

<!-- after: ## 汇编语言（ASM） -->

能不能真把那两个只负责转身的块合并了？让优化器自己来。

```sh
clang++ -O2 -S -emit-llvm pick.cpp -o fast.ll
```

```llvm
%2 = icmp slt i32 %0, 0
%3 = select i1 %2, i32 7, i32 9
ret i32 %3
```

`select` 直接根据条件选值，不必再去问上一个块是谁了。那翻译成 x86 汇编，是不是拿个 `cmp` 比一下，再来个条件跳转？

```sh
clang++ -O2 -S fast.ll -o pick.s
```

在这台 x86-64 Windows 机器上，函数体长这样。

```asm
notl    %ecx
shrl    $31, %ecx
leal    7(,%rcx,2), %eax
retq
```

`cmp` 呢？7 在，9 也没了？

第一个 `int` 参数在这套调用约定里从 `ecx` 进来。负数的最高位是 1，非负数是 0。第一句按位取反，第二句逻辑右移 31 位，只留下反过来的那一位。第三句的 `lea` 算出 `7 + 2 * 这一位`，结果放进 `eax` 返回。它连内存都没去读。

试两次，-2 进来，得到 `7 + 2 * 0`。0 进来，得到 `7 + 2 * 1`。原来 9 藏在 7 和 2 里面了。不同版本和目标平台也可能选条件移动或者跳转，拿你的输出来算就行。

<!-- after: ## 汇编语言的终局：机器码 -->

```sh
clang++ -c pick.s -o pick.o
llvm-objdump -d pick.o
```

```text
 0: f7 d1                   notl    %ecx
 2: c1 e9 1f                shrl    $0x1f, %ecx
 5: 8d 04 4d 07 00 00 00    leal    0x7(,%rcx,2), %eax
 c: c3                      retq
```

盯着第二行就行。刚才写的 31 怎么又不见了？`0x1f` 就是十进制的 31，也正好是这一条机器指令的最后一个字节。左边的 2 和 5 是两条指令在这一段里的偏移，相减正好三个字节。对象文件还带着段、符号等信息，别把文件开头当成第一条指令。

这里左边排着 CPU 真正要执行的字节，右边是 [llvm-objdump](https://llvm.org/docs/CommandGuide/llvm-objdump.html) 根据这些字节重新写给你看的汇编。回过头再看 `llvm-dis` 还原出来的 `.ll`，两次“反汇编”停在了完全不同的地方。

<!-- after: ## 构建好了吗 -->

前面在 `llvm-project` 里开的构建，到现在到底能不能用？别光看风扇停没停。回到 `llvm-project` 目录，指定刚才构建的那一份。

```sh
./build/bin/clang++ --version
./build/bin/opt --version
```

如果全家桶还没编完，等当前构建结束后，也可以只补齐这次实验点名用的目标。

```sh
cmake --build build --target clang opt llvm-as llvm-dis llvm-objdump
```

把对应的 `build/bin` 放到命令搜索路径最前面，回到有 `pick-ssa.ll` 和 `main.cpp` 的练习目录。如果你换了 LLVM 版本，先用新工具把 `pick.cpp` 重新编成 `pick.ll`，再用上面的 `mem2reg` 命令生成 `pick-ssa.ll`。最后再走一次刚才没走的那条路。

```sh
llvm-as pick-ssa.ll -o pick.bc
llvm-dis pick.bc -o again.ll
clang++ -c pick.bc -o bc.o
g++ main.cpp bc.o -o from_bc
./from_bc
```

`again.ll` 里还能找到那句 `phi`，程序打印 `7 9 9`。为什么这次没反过来？看看第一行，拿去生成字节码的是原来的 `pick-ssa.ll`。要是得到 `9 7 7`，先查查刚才那一刀究竟改在哪个文件里。

### 课后作业，没坐车收多少钱？

起步价 250，每多一个区加 100。过了三个区，550。一个区都没过，250。你嫌这规矩不讲理，准备让没坐车的人免单。回到全书根目录，看看编译器给你准备了几个 250。

```sh
clang++ -O2 -S -emit-llvm docs/examples/33_llvm/fare.cpp -o fare.ll
```

Clang 22 在这台机器上给出这么几行。

```llvm
%2 = icmp slt i32 %0, 1
%3 = mul nuw nsw i32 %0, 100
%4 = add nuw nsw i32 %3, 250
%5 = select i1 %2, i32 250, i32 %4
```

你把加法那行的 250 改成 0。好，三个区只收 300 了。零个区呢？居然还收 250。输入是 0，带符号比较 `slt` 问 0 是否小于 1，答案为真，最后的 `select` 直接挑走自己那份 250。想让没坐车的人免单，又不想给坐了车的人打折，该改哪一行？

先把加法那一行恢复成 250，只把 `select` 的 250 改成 0。改完怎样收钱？还是在全书根目录，把刚改过的 `fare.ll` 和配套的 `main.cpp` 链接起来。这里用配置好了 C++ 标准库的 Clang。

```sh
clang++ docs/examples/33_llvm/main.cpp fare.ll -o ticket
./ticket
```

改对了应当打印 `550 0`。要是又把 `fare.cpp` 交给编译器，那就白改了半天 `fare.ll`，售票员还会照收 `550 250`。

<!-- lab: 33_llvm -->

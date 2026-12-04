<!-- after: ## 多文件编译的必要性 -->

有一小段票价公式。售票机用它，网页也要用它。最省事的办法当然是把函数体复制两遍。改一次起步价，忘记其中一处，到时用哪个客户端，算哪种价。

把公告和干活的地方分开。`fare.hpp` 说有一个 `int fare(int zones);`，`fare.cpp` 才规定 `250 + zones * 150`。`main.cpp` 只问三站多少钱，它有函数声明就能生成调用的代码。两边最后还得接起来。

<!-- after: ## 翻译单元 (TU) -->

先在示例的三个源码文件所在目录做一次分开的编译。

```sh
g++ -std=c++20 -c main.cpp -o main.o
g++ -std=c++20 -c fare.cpp -o fare.o
g++ main.o fare.o -o fares
```

一个源文件经过预处理，展开它包含的头文件，得到一个翻译单元。第一条只编 `main.cpp`，头文件里有 `transit::fare` 的声明，所以能过。最后一条会把两个对象文件连起来，程序打印 `700 cents`。

现在从最后的命令删掉 `fare.o`。你明明拥有一个刚编完的 `main.o`，链接器还是报告 `undefined reference`。它要的是声明里那位函数的实现。把同一个头文件再包含一遍，绝不会解决这个问题。

<!-- lab: 06_split -->

<!-- after: ## 符号的链接类型 (linkage) -->

查标准会看到外部链接、模块链接、内部链接和无链接。上面叫「共享链接」的例子可以按 `inline` 和单一定义规则理解。比如普通的非模块工程，同一个外部链接的 `inline` 定义可以放进头文件让几个翻译单元同时包含，须满足单一定义规则，包括定义的记号序列一致。拿 `inline` 预测哪里会省去函数调用可就问错人了，那是优化的事。

<!-- append -->

想去掉头文件试试？[模块那一章](ext-modules.md)还是同样两份源码，试着只删掉函数前面的 `export`，看看另一份源码还找不找得到它。

[Alex 的多文件教程](https://www.learncpp.com/cpp-tutorial/programs-with-multiple-code-files/) · [标准里的链接规则](https://eel.is/c++draft/basic.link)

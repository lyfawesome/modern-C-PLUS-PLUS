# 接着学

编译器刚学会少写几行，换个标准库又说没有那个头。这里每章先挑一个真能跑的小程序，把新写法跑通，再看倒回上一个标准得自己补些什么。想知道某段代码到底哪一行起作用，就挑一行改了重跑。

## 数据究竟交给谁？

- [`std::move` 到底把什么搬走了](ext-move.md)
- [`ranges` 怎样把两张表配起来](ext-ranges.md)
- [同一数组为何读出两个答案](ext-mdspan.md)
- [谁决定容器去哪儿申请内存](ext-pmr.md)

## 什么时候算，谁来算？

- [三个 `const` 各管哪一次计算](ext-constant.md)
- [函数给完 5，怎么接着给 7](ext-coroutines.md)
- [2 月 28 日加两天](ext-clock.md)
- [小数和随机数怎么写测试](ext-numbers.md)

## 源码里那些名字

- [`import` 需要哪份文件先编译](ext-modules.md)
- [日志怎样找到调用处](ext-location.md)
- [反射怎样取出枚举的名字](ext-reflection.md)

> {{ icon.tip }} 第一次跑程序建议先把工具装好，见[跑案例与版本](continuation.md)。正文里出现没解释过的缩写时，可以先看紧跟它的小例子和输出。

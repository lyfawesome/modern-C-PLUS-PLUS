# 58 分被删了，59 分怎么留下来了？

现在要印一份及格名单。一看，这还不简单？

```cpp
std::vector<int> a{80, 58, 59, 90};
for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i] < 60)
        a.erase(a.begin() + i);
for (int n : a) std::cout << n << ' ';
std::cout << '\n';
```

```text
80 59 90
```

> {{ icon.fun }} 还没等老师捞，先让程序捞了。

`i` 等于 1，删掉 58。请问，现在 `a[1]` 里装的是什么？

```text
下标   0   1   2   3
原来  80  58  59  90
现在  80  59  90
```

59 已经挪到 1 号位置了。你一看，1 号不是刚检查过吗？`++i`，接着检查 2 号。59 同学表示感谢。

## 你早说只要及格的呀

```cpp
bool failed(int score) { return score < 60; }
```

把 `failed` 定义在 `main` 外面。回到 `main`，用下面两行替掉刚才删除元素的循环，打印的循环留着。

```cpp
auto count = std::erase_if(a, failed);
std::cout << count << '\n';
```

换回最初那四个分数，C++20 这么一句，`a` 里剩下 80 和 90。`count` 是 2。

这 2 到底是删了两个人，还是剩下两个人？把 90 改成 49 再试。`count` 变成了 3。原来它数的是删掉的个数。

你说这么个显而易见的东西，怎么非得等到 C++20？以前的人怎么办？

## `remove_if` 到底有没有 remove？

```cpp
a = {80, 58, 59, 90};
auto last = std::remove_if(a.begin(), a.end(), failed);
std::cout << a.size() << ' ' << last - a.begin();  // 4 2
```

你看，明明叫 `remove`，一个都没给我删！

请你站在这个函数的立场上想一想。传进来一个开头，一个结尾。后面究竟是 `vector`，还是一个生下来就有四个元素的普通数组，他知道吗？就算知道，你让一个数组怎么把自己变短？

他能干的事情是，把要留下的元素依次挪到前面，告诉你，后面那些我用不着了，你自己看着办。

```text
80  90  ?  ?
        ↑
       last
```

`last` 指向的这一项**已经不在**要留下的范围里。问号表示值没保证，别指望在那里找回 58 和 59。现在手头有 `vector` 本人了，可以真的删了。

```cpp
a.erase(last, a.end());
```

把 `last` 这个中间变量省略掉，便是你经常在古代代码里看见的那一长串 `a.erase(std::remove_if(a.begin(), a.end(), failed), a.end());`。难怪有人把最后一个 `a.end()` 忘了。少写它，调用的就是只删一个元素的重载。一个人都没挂科时，`last` 恰好就是 `end()`，你还想删谁？`a.erase(a.end())` 的行为没有定义。倒是 `a.erase(a.end(), a.end())` 完全合法，指定的区间是空的，什么也不用删。

## 我偏要一个个删呢？

```cpp
a = {80, 58, 59, 90};
for (auto it = a.begin(); it != a.end(); ) {
    if (failed(*it))
        it = a.erase(it);
    else
        ++it;
}
```

`vector` 在这里删掉一个元素，从那个位置起的迭代器，包括原来的 `end()`，全都失效了。`erase` 特意把新的下一位还给你。刚刚删掉 58，接过来的 `it` 就指着 59。删的是最后一位，接过来的就是新的 `end()`。这时候再 `++it`，就把尾后迭代器又往后推了一步，行为同样没有定义。所以你看，`for` 的第三格特意空着，只有保留当前同学时才轮到 `++it`。

这种删法有时很费劲。假设全班一万个人都没及格，每删掉第一位，后面一大排都得往前挪一次。老师说让我交一张白纸，你倒好，忙活了半天，光挪人就挪了将近五千万次。

<!-- lab: 92_erase -->

[Fergus Cooper 讲 C++20 里的小改动](https://www.cs.ox.ac.uk/people/fergus.cooper/site/publications/2020CppOnSeaSlides.pdf#page=35) · [vector 删除后哪些迭代器失效](https://eel.is/c++draft/vector.modifiers) · [erase_if](https://en.cppreference.com/w/cpp/container/vector/erase2.html)

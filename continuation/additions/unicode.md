<!-- after: #### C 语言标准库的字符编码转换 -->

前面用 `iconv` 的时候遇到过“输入还没给全”的情况。让 C 标准库也做一次。我们要读一个 `é`，它的 UTF-8 是 `C3 A9`。偏偏这次文件缓冲区只剩一个字节，下一次读取才轮到 `A9`。

```cpp
// Windows，放在 main 里
if (!std::setlocale(LC_CTYPE, ".UTF-8")) return 1;
std::mbstate_t state{};
wchar_t wc{};
auto n1 = std::mbrtowc(&wc, "\xC3", 1, &state);
auto n2 = std::mbrtowc(&wc, "\xA9", 1, &state);
std::cout << n1 << ' ' << n2 << ' ' << int(wc);
```

在一台 64 位机器上，包含 `<cwchar>`、`<clocale>`、`<iostream>`，用 Windows 的 `std::setlocale(LC_CTYPE, ".UTF-8")` 设置成功后，打印出

```text
18446744073709551614 1 233
```

一个字母有那么长？第一个数是 `std::size_t(-2)`，告诉你读到半截了。`state` 已经记住前面的 `C3`，第二次只喂它新来的一个字节，所以返回 1。233 就是十六进制的 E9。要是每次都重新创建一个 `state`，单独一个 `A9` 可开不了头。

读到空字符返回 0。遇到非法序列返回 `std::size_t(-1)`，出错后不能指望原来的状态还好用。想反过来编码用 `std::wcrtomb`。这两个函数听 `LC_CTYPE` 的，别忘了先判断 `setlocale` 有没有返回空指针。[mbrtowc 的返回值和转换状态](https://man7.org/linux/man-pages/man3/mbrtowc.3.html)

<!-- after: ### 字符的显示宽度计算 -->

给面馆写个菜单，菜名占 8 列，后面印价格。假设终端上英文一个字母占一列，一个汉字占两列。

```cpp
std::string name = "拉面";  // 假设运行字符集是 UTF-8
std::cout << name << std::string(8 - name.size(), ' ') << "12";
```

“拉面”是六个字节，补了两个空格。价格从第七列就开始了。那就先转成 UTF-32，按码点数算。这下补了六个空格，价格又从第十一列开始了。正确答案是补四个。

把菜名换成“𰻞𰻞面”再试。两个“𰻞”各四个字节，“面”三个，一共十一个字节，六列。`8 - name.size()` 连两个空格都给不出来了，`size()` 返回的是无符号数，减完想申请的字符串比整个菜单都大得多。

```cpp
if (columns < 8)
    std::cout << std::string(8 - columns, ' ');
```

所以得先根据显示环境算出 `columns`。在提供 [`wcswidth`](https://man7.org/linux/man-pages/man3/wcswidth.3.html) 的系统上，可以在合适的 locale 下询问宽字符串占多少列，返回负数还要单独处理。换个终端，尤其是带组合表情的文字，答案可能变。做图形界面就该拿正在用的字体和排版引擎量像素了。[Unicode 对东亚字符宽度的说明](https://www.unicode.org/reports/tr11/)

<!-- after: ### Grapheme -->

菜单上还有一杯 `café`。顾客要求去掉最后一个字母，改叫 `caf`。有什么难的，`pop_back()` 嘛。

```cpp
std::u8string a = u8"caf\u00E9";
std::u8string b = u8"cafe\u0301";
```

两行看起来都是 `café`。把 `caf` 暂时遮住，看看末尾究竟放了什么。

| 写法 | 码点 | UTF-8 字节 |
|---|---|---|
| `é` | U+00E9 | C3 A9 |
| `e` 上加重音 | U+0065 U+0301 | 65 CC 81 |

`pop_back()` 各自删掉 A9 和 81，得到了两串坏掉的 UTF-8。那就改成删最后一个码点。第一杯叫 `caf`，第二杯叫 `cafe`。同一家店两套菜单。

下面的程序专门检查末尾这个字。最后一行打印 `101 204 129`，怎么和表里一个也对不上？那是十进制。在最后那个 `for` 循环前补一句 `std::cout << std::hex;`，再看看是不是 `65 cc 81`。

<!-- lab: 26_unicode -->

用户说的“一个字”在这里更接近**扩展字素簇**。按 [Unicode 默认分段规则](https://www.unicode.org/reports/tr29/)，`e` 和紧跟的重音属于同一簇。想把最后一簇整个删除，先找最后一簇的起点，再从那里删到末尾。用前面学过的 Boost.Locale，启用了 ICU 后端时可以用[字符边界分析](https://www.boost.org/doc/libs/1_85_0/libs/locale/doc/html/boundary_analysys.html)找这些位置。

<!-- after: ### 正规化 -->

先把两份菜名恢复成原来的 `café`，别拿刚才删坏的字符串来查价。

```cpp
std::map<std::u8string, int> price;
price[a] = 12;
std::cout << price[b] << ' ' << price.size();  // 0 2
```

查了个价，送了一杯免费的。`map` 还是以前那个 `map`，两串码元不同，`[]` 就插了一条新的。改用 `at` 可以避免白送，查不到的问题还在。

怎么让两种写法得到同一个键？先只拿末尾的 `e` 和重音做实验。下面用 ICU 做一次 NFC 正规化，把能合成一个码点的这一对合起来。

```cpp
UErrorCode status = U_ZERO_ERROR;
auto nfc = icu::Normalizer2::getNFCInstance(status);
if (U_FAILURE(status)) return 1;
icu::UnicodeString out;
nfc->normalize(u"e\u0301", out, status);
if (U_FAILURE(status)) return 1;
std::cout << (out == u"\u00E9");  // 1
```

这里是 `<unicode/normalizer2.h>` 的接口，传入的是 UTF-16。菜单如果仍然用 UTF-8 作键，把转换结果再转回 UTF-8。录入和查价两边用同一种正规化形式，这两种拼法就能查到同一项。

NFD 走另一个方向，把这个 `é` 分解成 `e` 和重音，也能让两边一致。至于 NFKC，连全角的 `Ａ` 和半角的 `A` 都能归到一起。店家打算把两者当两种规格的话，可别擅自替他合了。[ICU 正规化接口](https://unicode-org.github.io/icu/userguide/transforms/normalization/) · [Unicode 正规化形式](https://www.unicode.org/reports/tr15/)

<!-- after: ### 零宽空格 -->

又有人反映，已经做了 NFC 还查不到 `cafe`。

```cpp
auto a = U"cafe";
auto b = U"ca\u200Bfe";
for (auto c : std::u32string_view(b))
    std::cout << std::hex << static_cast<unsigned>(c) << ' ';
```

```text
63 61 200b 66 65
```

第二个名字中间藏着一个 U+200B，叫零宽空格，给排版程序留了一个[可以换行的位置](https://www.unicode.org/reports/tr14/)。显示不出宽度，字符串里却真有它。正规化没有把它删掉的义务。上一次查不到，是同一个字有两种拼法，这一次真的多了一个字符。

<!-- after: ### 特殊控制字符 -->

继续打印菜名。一行一个，很简单吧？

```cpp
std::string name = "coffee\nfree";
std::cout << name << " 12\n";
```

```text
coffee
free 12
```

现在两行里哪一行卖 12 元？调试时先让这些控制字符现形。

```cpp
for (char c : name) {
    if (c == '\n') std::cout << "\\n";
    else if (c == '\\') std::cout << "\\\\";
    else std::cout << c;
}
```

为什么连反斜杠也要管？试试输入 `"coffee\\nfree"`，这次名字里真有反斜杠和字母 n。漏了第二个分支，调试输出居然又一模一样。

还有些控制字符能影响文字显示的方向。要核对实际存储顺序，还可以像刚才那样按顺序印出每个码点。[Unicode 双向算法](https://www.unicode.org/reports/tr9/)

<!-- after: ### UniFont 字体 -->

“我照着编号输入了 𰻞，结果只得到一个方框。”

先把方框拷贝回程序里，照前面的方法印编号。如果印出 `30ede`，字已经进来了，缺的是能把它画出来的字形。要是印出来 `fffd`，那是替换字符，得回头查前面哪次转换丢了数据。

[GNU Unifont](https://unifoundry.com/unifont/index.html) 的字形文件很适合做这个实验。打开解压后的 `.hex` 文件，搜索 `0041:`，冒号后面是 A 的点阵。再搜 `30EDE:`。光查基本多文种平面的那份当然找不到，连 U+FFFF 都已经到头了。高平面字体也要核对具体覆盖范围，不能看见名字里有个 Uni 就认定天下所有字都齐了。

<!-- end: ### 正则表达式匹配汉字？ -->

拿本章第一碗面考一下这两个区间，`我爱𰻞𰻞面!`。光是 U+30EDE 就已经超出 9FFF 了。把起点放宽到 2E80 呢？连日文平假名 `あ`（U+3042）也请进来了。

假如要找的是统一表意文字，ICU 的正则表达式可以直接查 Unicode 属性。

```cpp
UErrorCode status = U_ZERO_ERROR;
icu::UnicodeString text = u"我爱\U00030EDE\U00030EDE面!";
icu::RegexMatcher m(u"\\p{Unified_Ideograph}+", text, 0, status);
if (U_FAILURE(status)) return 1;
if (m.find(status))
    std::cout << m.start(status) << ' ' << m.end(status);
```

这里用 `<unicode/regex.h>`。支持这个扩展字的 ICU 上输出 `0 7`。明明五个字，怎么数出七个？猜对了，`UnicodeString` 的下标按 UTF-16 码元算，两个 `𰻞` 各占两个。末尾的感叹号没算进去。

[ICU 的正则语法](https://unicode-org.github.io/icu/userguide/strings/regexp.html)里支持这种属性查询，别把同一串表达式直接交给 `std::regex`。至于这五个字说的是哪国语言，单凭字符属性可猜不出来。

<!-- end: ### Base64 防乱码 -->

再看一眼刚才的小彭老师，`5bCP5b2t6ICB5biI`，怎么一个等号都没有？

```python
import base64

for s in [b"a", b"ab", b"abc"]:
    print(base64.b64encode(s))
# b'YQ=='
# b'YWI='
# b'YWJj'
```

正好三个字节，24 位分给四个字符，每人六位，谁也没空着。只有末尾剩一个或两个字节的时候才分别补两个或一个等号。四个汉字刚好 12 字节，自然一个都不用补。普通 Base64 最后两个符号用 `+`、`/`，网址安全版换成 `-`、`_`。[RFC 4648 的编码表和例题](https://www.rfc-editor.org/rfc/rfc4648)

<!-- after: ### UTF-7 -->

把小彭老师再寄一次。这次邮件前后各加两个英文字母。

```python
print("Hi小彭老师Hi".encode("utf-7"))
print("C++".encode("utf-7"))
```

第一句的输出是 `b'Hi+XA9fbYABXgg-Hi'`。两头的英文照写，中间的加号表示切换，接下去把 UTF-16 大端字节用改过的 Base64 编起来，直到减号结束。难怪和上面把 UTF-8 整串拿去编码的结果不一样。

那加号本人怎么办？第二句打印 `b'C+-+-'`。本来打算节省几个字节，光是写个 C++ 就多用了两个。

这是为老式七位邮件通道设计的 [UTF-7](https://www.rfc-editor.org/rfc/rfc2152)。识别老邮件时用得上，新接口直接约定 UTF-8 就好。

<!-- after: ### 字符编码猜测 -->

最后考一道题，下面这个文件只有两个字节。请写一个函数，自动判断它是什么编码。

```python
s = bytes.fromhex("C3 A9")
print(s.decode("utf-8"))  # é
print(s.decode("gbk"))    # 茅
```

两次解码都没出错。法国人说这是咖啡的最后一个字母，中国人说这是茅台的第一个字。你准备退回哪一家的订单？

协议里写着什么编码，文件从哪个软件导出，有没有 BOM，都比这两个字节多提供了信息。拿到较长的文本，[ICU 的字符集检测器](https://unicode-org.github.io/icu/userguide/conversion/detection.html)还可以给候选编码排个次序。可要是题目只肯给你 `C3 A9`，那道题就没有唯一解。

[Joel Spolsky 讲字符集和编码](https://www.joelonsoftware.com/2003/10/08/the-absolute-minimum-every-software-developer-absolutely-positively-must-know-about-unicode-and-character-sets-no-excuses/)

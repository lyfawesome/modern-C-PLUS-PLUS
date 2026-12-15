<!-- after: ### 常见问题解答 -->

先试一个不用重装驱动的小实验。`nvidia-smi` 能报告 CUDA 版本，`nvcc --version` 却说找不到命令，这两件事完全可以同时发生。[前者显示驱动支持的 CUDA 版本信息](https://docs.nvidia.com/deploy/nvidia-smi/index.html)，后者才是在找 Toolkit 里的编译器。

Windows 下可以用 `where.exe nvcc` 看选中了哪一套。缺某个 CUDA 运行库时，先查程序需要的具体版本，以及这个终端的 `PATH` 能否找到对应的 DLL。不要把整套 DLL 复制进 `System32`，等到另一份程序需要不同版本的时候，你就得替全机程序挑版本了。

<!-- end: #### CUDA C++ 版本 -->

从 C++20 起，`std::vector` 好些构造函数已经标上了 `constexpr`。那我在主机上写一句 `std::vector<int> a(5);`，`a.data()` 指着的那块内存就自动搬到显卡上去了？当然没有。

要分开看两件事。一个函数能否参与常量求值，和能否在设备上拿运行时数据调用它，是不同的问题。后者还得看设备编译器和所用库有没有对应实现。也不能因为某个容器的成员标了 `constexpr` 就推断它可以在内核中任意使用。下面把容器留在主机上，内核只拿设备指针和长度。

<!-- end: #### CMake 配置总结 -->

选编译器的时机确实要早。这里用 NVIDIA 的工具链，启用 CUDA 的时候就得能找到 `nvcc`。可是“用哪一版语言”还能单独给一个目标设。把配套的 `main.cpp`、`device.cu` 拷到一个空目录，旁边新建一份 `CMakeLists.txt`。

```cmake
cmake_minimum_required(VERSION 3.25)
project(double_demo LANGUAGES CXX CUDA)
add_executable(twice main.cpp device.cu)
set_target_properties(twice PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED YES
    CUDA_STANDARD 17
    CUDA_STANDARD_REQUIRED YES
)
```

这里 `main.cpp` 用 C++20，`device.cu` 用 CUDA C++17。后面配套工程的 `34_cuda` 就是这么设的。设备代码都在一个 `.cu` 里，CPU 这一头调用其中一个普通的主机函数，用不着为此打开设备代码分离编译。架构也可以给目标设 [CUDA_ARCHITECTURES](https://cmake.org/cmake/help/latest/prop_tgt/CUDA_ARCHITECTURES.html)，CMake 3.24 起可以用 `native` 检测本机 GPU。编译机上没那块卡时，就填部署机器实际需要且工具链支持的架构。

<!-- end: ## 开始编写 CUDA -->

## 把一个 `for` 循环搬到显卡上去

```cpp
for (int i = 0; i < 5; ++i) {
    output[i] = input[i] * 2;
}
```

输入 `1 2 3 4 5`，输出 `2 4 6 8 10`。先拿 CPU 算一遍，留着待会儿对答案。

<!-- lab: 34_cpu -->

把循环体抄进一个函数，每个线程各做一次。主机要发射的内核入口用 `__global__`，普通的 `__device__` 函数则可以让设备代码调用。

```cuda
__global__ void double_values(int* output, const int* input, int count) {
    auto i = threadIdx.x;
    if (i < static_cast<unsigned>(count))
        output[i] = input[i] * 2;
}
```

假设 `out` 和 `in` 已经是显存里的指针，先用一个线程块，一块五个线程。

```cuda
double_values<<<1, 5>>>(out, in, 5);
```

`<<<1, 5>>>` 里前一个数是块数，后一个数是每块的线程数。圆括号里的 5 才是传给 `count` 的元素个数。恰好这回两个 5 一样大，`threadIdx.x` 从 0 到 4，各人干一次乘法就完事了。

那有一百万个数呢，往第二个尖括号参数里写一百万？一个块里的线程数有上限。回到刚才那五个数。我们先假装上限只有 4，分两块。先在纸上算算下面这句，别急着运行。

```cuda
double_values<<<2, 4>>>(out, in, 5);
```

来算算最后一个数是几号线程负责的。

```text
第 0 块的 threadIdx.x    0 1 2 3
第 1 块的 threadIdx.x    0 1 2 3
```

怎么一个 4 都没有？两组人把前四个数重复算了，两次往同一地址写还有竞争，最后一个数反倒没人管。原来 `threadIdx.x` 是**块内**编号。就像两个班都有学号 1，全年级点名不能只喊学号。

```cuda
auto i = blockIdx.x * blockDim.x + threadIdx.x;
```

第 1 块第 0 号线程一算，`1 * 4 + 0`，总算轮到下标 4。那另外三个人呢？

```text
块号  块内编号    i     操作
 0       3        3     写入 8
 1       0        4     写入 10
 1       1        5     跳过
 1       2        6     跳过
 1       3        7     跳过
```

现在知道上面那个 `if` 为什么先留着了吧。下面这个小程序在 CPU 上用两层循环把八个人的编号都列出来，方便你随便改块大小。真实的 GPU 可没约定一定按这张表的顺序执行。

<!-- lab: 73_blocks -->

### 究竟要发射几块

写 `count / 4`，五个数只发射一块。那就补一个 `+ 1`。四个数也要两块了？

```cpp
if (count <= 0) return;
constexpr int threads = 4;
int blocks = 1 + (count - 1) / threads;
```

先问最后一个元素属于第几块。最后一个下标是 `count - 1`，整除 4 得到块号。块号从 0 开始，再加一就是总块数。代进 4、5、8、9 试试，依次是 1、2、2、3。没有元素时就不发射了。

### 还有两个指针是从哪儿来的？

```cpp
std::array input{1, 2, 3, 4, 5};
std::array<int, 5> output{};
double_on_device(output.data(), input.data(), 5);
```

`main` 里这两个数组还在主机上。进到 `double_on_device`，先申请两块显存。下面的 `allocate` 和 `check` 是例子自己写的，展开就能看到它们的定义。

```cuda
auto bytes = static_cast<std::size_t>(count) * sizeof(int);
auto source = allocate(bytes);
auto result = allocate(bytes);
check(cudaMemcpy(source.get(), input, bytes, cudaMemcpyHostToDevice), "upload");
```

`cudaMalloc` 要的是字节数，直接传 5 就只分配五个字节。`cudaMemcpy` 把目的地写在前面，先把主机的 `input` 复制到设备的 `source`。`result` 还没有内容，反正每个有效下标都会写一次，用不着把五个 0 也运过去。

```cuda
double_values<<<blocks, threads>>>(result.get(), source.get(), count);
check(cudaGetLastError(), "launch");
check(cudaDeviceSynchronize(), "execute");
check(cudaMemcpy(output, result.get(), bytes, cudaMemcpyDeviceToHost), "download");
```

这一回传给内核的是 `result.get()`、`source.get()`，一个主机数组都没传。发射通常相对主机异步返回。先取运行时记录的错误，再明确等设备做完，方便在这里检查执行结果。某些 API 还会报告先前异步操作的错误，不能光凭报错的位置断定是哪条指令出了问题。

下载时指针顺序反过来，目标变成 `main` 给的 `output`。`check` 发现错误就抛异常，前面已经申请好的显存由带 `cudaFree` 删除器的 `unique_ptr` 负责释放。`main` 只有等这整个函数正常返回才逐个打印。

<!-- lab: 34_cuda -->

本例用四个线程一块是为了在纸上把下标写完。这里实跑了 CPU 对照和编号程序，设备版列的是预期结果，未在 GPU 上运行。要实跑，需有可用的 NVIDIA GPU、驱动、CUDA Toolkit 和配套主机编译器。

如果你用全书的配套工程，先回到全书根目录。默认构建怕没有显卡的同学交不了作业，特意把 `34_cuda` 关了。装好 Ninja 后，可以这样单独打开它，顺便核对三份输出。

```sh
cmake -S . -B build/gpu -G Ninja -DCPP_BOOK_CUDA=ON
cmake --build build/gpu --target 34_cpu 73_blocks 34_cuda
ctest --test-dir build/gpu -R "^(34_cpu|73_blocks|34_cuda)$" --output-on-failure
```

如果用的是上面自己新建的三文件小工程，目标就叫 `twice`。在那个目录运行 `cmake -S . -B build -G Ninja`、`cmake --build build`，再执行 `./build/twice`，应当依次打印 2、4、6、8、10，每行一个数。

[小彭老师的现代 CUDA 课程](https://www.bilibili.com/video/BV1ndhCzXEXm/) · [Mark Harris 从循环推到 CUDA 内核](https://developer.nvidia.com/blog/easy-introduction-cuda-c-and-c/) · [NVIDIA 的线程编号示例](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html) · [运行时错误查询](https://docs.nvidia.com/cuda/cuda-runtime-api/group__CUDART__ERROR.html)

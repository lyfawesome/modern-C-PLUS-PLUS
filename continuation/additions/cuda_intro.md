## 5 个数发 8 个线程，剩下 3 个算什么？

把 `1 2 3 4 5` 各乘二。在 CPU 上写一个循环就够了。GPU 版给每个线程一个下标，一个块定 4 个线程。要做完 5 项，总不能只发一个块。发两个块倒是够了，可最后三位到场，数组里没给它们留数据。

```cuda
const auto index = blockIdx.x * blockDim.x + threadIdx.x;
if (index < static_cast<unsigned>(count)) {
    output[index] = input[index] * 2;
}
```

第 2 块内的第 1 个线程，两个内置下标分别是 1 和 0。`1 * 4 + 0` 得 4，正好乘最后一个数。下标 5、6、7 跳过，干脆一项也别碰。你若看到 8 个线程，顺手就把边界也改到 8，那是在用多出来的线程帮忙越界。

主机端先把输入传到设备，再发射内核。`cudaGetLastError()` 查发射这一步，`cudaDeviceSynchronize()` 才等设备工作完成并返回执行状态。结果下载回来以后才由 `main` 打印。两个显存对象用带 `cudaFree` 的 `unique_ptr` 持有，途中哪步抛异常，都能按作用域收掉前面领来的显存。

先跑 CPU 版，会印 2、4、6、8、10。CUDA 版要装 NVIDIA Toolkit 的 `nvcc` 和适用的驱动，并有能跑的 NVIDIA GPU。若 GPU 不在当前编译机，可把预设里的 `CMAKE_CUDA_ARCHITECTURES=native` 换成实际部署设备的架构号。Windows 可执行文件找不到 Toolkit 的运行库时，检查当前 `PATH`。本机只实跑了 CPU 对照，设备版验证了编译和链接。

<!-- lab: 34_cpu -->
<!-- lab: 34_cuda -->

[NVIDIA · 一个线程处理一个下标](https://docs.nvidia.com/cuda/cuda-programming-guide/02-basics/writing-cuda-kernels.html)

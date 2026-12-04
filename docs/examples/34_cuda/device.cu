#include <cuda_runtime.h>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
void check(cudaError_t status, const char* stage)
{
    if (status != cudaSuccess) {
        const char* detail = cudaGetErrorString(status);
        const std::string message = std::string{stage} + ": "
            + (detail != nullptr ? detail : std::to_string(static_cast<int>(status)));
        throw std::runtime_error{message};
    }
}

struct DeviceDelete {
    void operator()(int* data) const noexcept { (void)cudaFree(data); }
};

using DeviceBuffer = std::unique_ptr<int, DeviceDelete>;

DeviceBuffer allocate(std::size_t bytes)
{
    void* raw{};
    check(cudaMalloc(&raw, bytes), "allocate");
    return DeviceBuffer{static_cast<int*>(raw)};
}

__global__ void double_values(int* output, const int* input, int count)
{
    const auto index = blockIdx.x * blockDim.x + threadIdx.x;
    if (index < static_cast<unsigned>(count)) {
        output[index] = input[index] * 2;
    }
}
}

void double_on_device(int* output, const int* input, int count)
{
    if (count <= 0) {
        return;
    }
    const auto bytes = static_cast<std::size_t>(count) * sizeof(int);
    const auto source = allocate(bytes);
    const auto result = allocate(bytes);
    check(cudaMemcpy(source.get(), input, bytes, cudaMemcpyHostToDevice), "upload");
    constexpr int threads = 4;
    const int blocks = 1 + (count - 1) / threads;
    double_values<<<blocks, threads>>>(result.get(), source.get(), count);
    check(cudaGetLastError(), "launch");
    check(cudaDeviceSynchronize(), "execute");
    check(cudaMemcpy(output, result.get(), bytes, cudaMemcpyDeviceToHost), "download");
}

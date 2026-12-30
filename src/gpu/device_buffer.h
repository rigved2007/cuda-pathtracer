#pragma once

#include <cuda_runtime.h>

#include <stdexcept>
#include <string>
#include <vector>

// CUDA reports problems through return codes, which are easy to ignore by accident.
inline void check_cuda(cudaError_t code, const char* action) {
    if (code == cudaSuccess) return;
    throw std::runtime_error(std::string("CUDA failed to ") + action + ": " +
                             cudaGetErrorString(code));
}

// An array in GPU memory, freed automatically. The CPU can hold and pass around the
// pointer from data(), but only code running on the GPU may read through it.
template <typename T>
class DeviceBuffer {
public:
    // Every byte starts out as zero.
    explicit DeviceBuffer(std::size_t count) : count_(count) {
        if (count_ == 0) return;
        check_cuda(cudaMalloc(&data_, bytes()), "allocate memory");
        check_cuda(cudaMemset(data_, 0, bytes()), "clear memory");
    }

    explicit DeviceBuffer(const std::vector<T>& source) : DeviceBuffer(source.size()) {
        if (count_ == 0) return;
        check_cuda(cudaMemcpy(data_, source.data(), bytes(), cudaMemcpyHostToDevice), "upload");
    }

    ~DeviceBuffer() { cudaFree(data_); }

    // A copy would free the same memory twice.
    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;

    std::vector<T> download() const {
        std::vector<T> result(count_);
        if (count_ == 0) return result;
        check_cuda(cudaMemcpy(result.data(), data_, bytes(), cudaMemcpyDeviceToHost), "download");
        return result;
    }

    T* data() const { return data_; }

private:
    std::size_t bytes() const { return count_ * sizeof(T); }

    T* data_ = nullptr;
    std::size_t count_ = 0;
};

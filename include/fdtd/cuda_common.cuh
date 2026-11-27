#pragma once

#include "fdtd/types.hpp"

#include <cuda_runtime.h>

#include <stdexcept>
#include <string>

namespace fdtd::cuda {

inline void check(cudaError_t error, const char* expression) {
    if (error != cudaSuccess) {
        const char* msg = cudaGetErrorString(error);
        throw std::runtime_error(std::string(expression) + ": " +
                                 (msg ? msg : ("unknown CUDA error (code " + std::to_string(static_cast<int>(error)) + ")")));
    }
}

#define FDTD_CUDA_CHECK(expr) ::fdtd::cuda::check((expr), #expr)

inline void check_kernel(const char* name) {
    check(cudaGetLastError(), name);
}

}  // namespace fdtd::cuda

// Basic mapping: 1D grid over every cell; (i, j, k) is recovered by division.
#include "fdtd/cuda_backends.hpp"
#include "fdtd/cuda_device.cuh"

namespace fdtd {
namespace {

__global__ void update_h_basic(View v) {
    const int p = blockIdx.x * blockDim.x + threadIdx.x;
    if (p >= v.nx * v.ny * v.nz) return;
    const int k = p % v.nz, j = (p / v.nz) % v.ny, i = p / (v.ny * v.nz);
    if (i < v.nx - 1 && j < v.ny - 1 && k < v.nz - 1) update_h_cell(v, p);
}

__global__ void update_e_basic(View v) {
    const int p = blockIdx.x * blockDim.x + threadIdx.x;
    if (p >= v.nx * v.ny * v.nz) return;
    const int k = p % v.nz, j = (p / v.nz) % v.ny, i = p / (v.ny * v.nz);
    if (i < v.nx - 1 && j < v.ny - 1 && k < v.nz - 1) update_e_cell(v, i, j, k, p);
}

__global__ void inject_source_basic(Real* ez, std::size_t p, Real value) { ez[p] += value; }

// Visits the whole volume; interior cells return immediately.
__global__ void boundary_basic(View v, BoundaryType boundary, bool after) {
    const int p = blockIdx.x * blockDim.x + threadIdx.x;
    if (p >= v.nx * v.ny * v.nz) return;
    const int k = p % v.nz, j = (p / v.nz) % v.ny, i = p / (v.ny * v.nz);
    boundary_cell(v, i, j, k, p, boundary, after);
}

}  // namespace

RunResult run_cuda_basic(const SimulationConfig& config, int block_size, Fields* final_fields) {
    if (block_size < 1 || block_size > 1024) throw std::invalid_argument("CUDA block size must be in [1, 1024]");
    const long long cells = static_cast<long long>(config.grid.nx) * config.grid.ny * config.grid.nz;
    const int blocks = static_cast<int>((cells + block_size - 1) / block_size);
    return cuda::run_on_device(config, final_fields, [&](const View& v, std::size_t source, Real value) {
        update_h_basic<<<blocks, block_size>>>(v);
        boundary_basic<<<blocks, block_size>>>(v, config.boundary, false);
        update_e_basic<<<blocks, block_size>>>(v);
        inject_source_basic<<<1, 1>>>(v.ez, source, value);
        boundary_basic<<<blocks, block_size>>>(v, config.boundary, true);
    });
}

}  // namespace fdtd

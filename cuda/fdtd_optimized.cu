// Optimized mapping:
//  * 3D grid, threadIdx.x along the contiguous k axis: no integer division per
//    cell and consecutive threads of a warp touch consecutive addresses;
//  * boundary kernels visit only the six walls (O(N^2) instead of O(N^3)).
#include "fdtd/cuda_backends.hpp"
#include "fdtd/cuda_device.cuh"

namespace fdtd {
namespace {

constexpr int tile_k = 32;

__global__ __launch_bounds__(256) void update_h_optimized(View v) {
    const int k = blockIdx.x * blockDim.x + threadIdx.x;
    const int j = blockIdx.y * blockDim.y + threadIdx.y;
    const int i = blockIdx.z;
    if (k >= v.nz - 1 || j >= v.ny - 1) return;
    update_h_cell(v, (static_cast<std::size_t>(i) * v.ny + j) * v.nz + k);
}

__global__ __launch_bounds__(256) void update_e_optimized(View v) {
    const int k = blockIdx.x * blockDim.x + threadIdx.x;
    const int j = blockIdx.y * blockDim.y + threadIdx.y;
    const int i = blockIdx.z;
    if (k >= v.nz - 1 || j >= v.ny - 1) return;
    update_e_cell(v, i, j, k, (static_cast<std::size_t>(i) * v.ny + j) * v.nz + k);
}

__global__ void inject_source_optimized(Real* ez, std::size_t p, Real value) { ez[p] += value; }

// One kernel per wall orientation. Each wall cell is visited exactly once:
// the i walls own their edges, the j walls skip them, the k walls skip both.
template <int Axis>
__global__ void walls_optimized(View v, BoundaryType boundary, bool after) {
    const int a = blockIdx.x * blockDim.x + threadIdx.x;  // fastest wall axis
    const int b = blockIdx.y * blockDim.y + threadIdx.y;
    for (int side = 0; side < 2; ++side) {
        int i, j, k;
        if (Axis == 0) {
            if (a >= v.nz || b >= v.ny) return;
            i = side * (v.nx - 1); j = b; k = a;
        } else if (Axis == 1) {
            if (a >= v.nz || b >= v.nx - 2) return;
            i = b + 1; j = side * (v.ny - 1); k = a;
        } else {
            if (a >= v.ny - 2 || b >= v.nx - 2) return;
            i = b + 1; j = a + 1; k = side * (v.nz - 1);
        }
        boundary_cell(v, i, j, k, (static_cast<std::size_t>(i) * v.ny + j) * v.nz + k, boundary, after);
    }
}

constexpr int ceil_div(int a, int b) { return (a + b - 1) / b; }

void launch_walls(const View& v, BoundaryType boundary, bool after) {
    if (boundary == BoundaryType::None) return;
    const dim3 block(32, 4);
    walls_optimized<0><<<dim3(ceil_div(v.nz, 32), ceil_div(v.ny, 4)), block>>>(v, boundary, after);
    walls_optimized<1><<<dim3(ceil_div(v.nz, 32), ceil_div(v.nx - 2, 4)), block>>>(v, boundary, after);
    walls_optimized<2><<<dim3(ceil_div(v.ny - 2, 32), ceil_div(v.nx - 2, 4)), block>>>(v, boundary, after);
}

}  // namespace

RunResult run_cuda_optimized(const SimulationConfig& config, int block_size, Fields* final_fields) {
    if (block_size < tile_k || block_size > 256 || block_size % tile_k != 0)
        throw std::invalid_argument("optimized CUDA block size must be a multiple of 32 in [32, 256]");
    const dim3 block(tile_k, block_size / tile_k);
    const dim3 grid(ceil_div(config.grid.nz - 1, block.x), ceil_div(config.grid.ny - 1, block.y), config.grid.nx - 1);
    return cuda::run_on_device(config, final_fields, [&](const View& v, std::size_t source, Real value) {
        update_h_optimized<<<grid, block>>>(v);
        launch_walls(v, config.boundary, false);
        update_e_optimized<<<grid, block>>>(v);
        inject_source_optimized<<<1, 1>>>(v.ez, source, value);
        launch_walls(v, config.boundary, true);
    });
}

}  // namespace fdtd

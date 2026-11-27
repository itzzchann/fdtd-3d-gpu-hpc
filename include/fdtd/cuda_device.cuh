#pragma once
// RAII device copy of the fields and coefficients, shared by both CUDA backends.

#include "fdtd/cuda_common.cuh"
#include "fdtd/io.hpp"
#include "fdtd/reference.hpp"

#include <chrono>
#include <vector>

namespace fdtd::cuda {

class Buffer {
public:
    explicit Buffer(std::size_t count) { FDTD_CUDA_CHECK(cudaMalloc(&data_, count * sizeof(Real))); }
    ~Buffer() { cudaFree(data_); }
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Real* get() const { return data_; }
private:
    Real* data_ = nullptr;
};

// Allocates and uploads, times only the time-stepping loop (including the final
// synchronize), then downloads the six fields for the metrics.
template <typename Step>
RunResult run_on_device(const SimulationConfig& config, Fields* final_fields, Step step_function) {
    validate_config(config);
    if (!final_fields) throw std::invalid_argument("final_fields must not be null");
    const auto coefficients = build_coefficients(config);
    const std::size_t n = coefficients.ce.size(), bytes = n * sizeof(Real);

    Buffer ex(n), ey(n), ez(n), hx(n), hy(n), hz(n), ce(n), ch(n);
    for (Real* p : {ex.get(), ey.get(), ez.get(), hx.get(), hy.get(), hz.get()})
        FDTD_CUDA_CHECK(cudaMemset(p, 0, bytes));
    FDTD_CUDA_CHECK(cudaMemcpy(ce.get(), coefficients.ce.data(), bytes, cudaMemcpyHostToDevice));
    FDTD_CUDA_CHECK(cudaMemcpy(ch.get(), coefficients.ch.data(), bytes, cudaMemcpyHostToDevice));

    const View v{ex.get(), ey.get(), ez.get(), hx.get(), hy.get(), hz.get(), ce.get(), ch.get(),
                 config.grid.nx, config.grid.ny, config.grid.nz,
                 1.0 / config.dx, 1.0 / config.dy, 1.0 / config.dz};
    const std::size_t source = field_index(config.grid, config.source_i, config.source_j, config.source_k);

    FDTD_CUDA_CHECK(cudaDeviceSynchronize());
    const auto start = std::chrono::steady_clock::now();
    for (int step = 0; step < config.steps; ++step) {
        const Real value = gaussian_source(step, SourceConfig{config.source_t0, config.source_spread, config.source_amplitude});
        step_function(v, source, value);
        FDTD_CUDA_CHECK(cudaGetLastError());
    }
    FDTD_CUDA_CHECK(cudaDeviceSynchronize());
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    resize_fields(*final_fields, n);
    const std::pair<Real*, const Real*> copies[] = {
        {final_fields->Ex.data(), ex.get()}, {final_fields->Ey.data(), ey.get()}, {final_fields->Ez.data(), ez.get()},
        {final_fields->Hx.data(), hx.get()}, {final_fields->Hy.data(), hy.get()}, {final_fields->Hz.data(), hz.get()}};
    for (const auto& c : copies) FDTD_CUDA_CHECK(cudaMemcpy(c.first, c.second, bytes, cudaMemcpyDeviceToHost));

    RunResult result;
    result.ok = true; result.status = "OK"; result.elapsed_seconds = elapsed;
    add_metrics(*final_fields, result);
    return result;
}

}  // namespace fdtd::cuda

#include "fdtd/openmp.hpp"
#include "fdtd/io.hpp"

#include <chrono>
#include <stdexcept>

namespace fdtd {

RunResult run_openmp(const SimulationConfig& config, int threads, Fields* final_fields) {
    validate_config(config);
    if (threads < 1) throw std::invalid_argument("OpenMP thread count must be positive");
#if !defined(_OPENMP)
    throw std::runtime_error("OpenMP backend unavailable: executable was not compiled with OpenMP");
#endif
    if (!final_fields) throw std::invalid_argument("final_fields must not be null");
    const auto coefficients = build_coefficients(config);
    resize_fields(*final_fields, coefficients.ce.size());
    const View v = make_view(*final_fields, coefficients, config);
    const BoundaryType boundary = config.boundary;

    auto walls = [&](bool after) {
        if (boundary == BoundaryType::None) return;
        const int nx = v.nx, ny = v.ny;
        // Orphaned worksharing loop: shares the surrounding parallel region.
        #pragma omp for collapse(2) schedule(static)
        for (int i = 0; i < nx; ++i)
            for (int j = 0; j < ny; ++j) {
                const bool side = i == 0 || j == 0 || i == v.nx - 1 || j == v.ny - 1;
                const int stride = side ? 1 : v.nz - 1;
                for (int k = 0; k < v.nz; k += stride)
                    boundary_cell(v, i, j, k, (static_cast<std::size_t>(i) * v.ny + j) * v.nz + k, boundary, after);
            }
    };

    // MSVC (loi C7720) chi nhan can vong lap collapse la bien don, khong nhan v.ny - 1.
    const int ni = v.nx - 1, nj = v.ny - 1;
    const auto start = std::chrono::steady_clock::now();
    #pragma omp parallel num_threads(threads)
    for (int step = 0; step < config.steps; ++step) {
        #pragma omp for collapse(2) schedule(static)
        for (int i = 0; i < ni; ++i)
            for (int j = 0; j < nj; ++j) {
                const std::size_t row = (static_cast<std::size_t>(i) * v.ny + j) * v.nz;
                for (int k = 0; k < v.nz - 1; ++k) update_h_cell(v, row + k);
            }
        walls(false);
        #pragma omp for collapse(2) schedule(static)
        for (int i = 0; i < ni; ++i)
            for (int j = 0; j < nj; ++j) {
                const std::size_t row = (static_cast<std::size_t>(i) * v.ny + j) * v.nz;
                for (int k = 0; k < v.nz - 1; ++k) update_e_cell(v, i, j, k, row + k);
            }
        #pragma omp single
        inject_source(*final_fields, step, config);
        walls(true);
    }
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    RunResult result;
    result.ok = true; result.status = "OK"; result.elapsed_seconds = elapsed;
    add_metrics(*final_fields, result);
    return result;
}

}  // namespace fdtd

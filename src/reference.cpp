#include "fdtd/reference.hpp"
#include "fdtd/io.hpp"

#include <chrono>

namespace fdtd {

std::size_t field_index(const Grid& grid, int i, int j, int k) {
    return (static_cast<std::size_t>(i) * static_cast<std::size_t>(grid.ny) + static_cast<std::size_t>(j)) * static_cast<std::size_t>(grid.nz) + static_cast<std::size_t>(k);
}

MaterialGrid build_material_grid(const SimulationConfig& config) {
    const auto count = static_cast<std::size_t>(config.grid.nx) * config.grid.ny * config.grid.nz;
    MaterialGrid grid{std::vector<Material>(count, config.background)};
    if (config.scenario != Scenario::DielectricBlock) return grid;
    const auto box = config.inclusion_box;
    for (int i = std::max(0, box.i0); i < std::min(config.grid.nx, box.i1 + 1); ++i)
        for (int j = std::max(0, box.j0); j < std::min(config.grid.ny, box.j1 + 1); ++j)
            for (int k = std::max(0, box.k0); k < std::min(config.grid.nz, box.k1 + 1); ++k)
                grid.cells[field_index(config.grid, i, j, k)] = config.inclusion;
    return grid;
}

Coefficients build_coefficients(const SimulationConfig& config) {
    const auto materials = build_material_grid(config);
    Coefficients c;
    c.ce.reserve(materials.cells.size());
    c.ch.reserve(materials.cells.size());
    for (const auto& m : materials.cells) {
        c.ce.push_back(config.dt / (vacuum_permittivity * m.epsilon_r));
        c.ch.push_back(config.dt / (vacuum_permeability * m.mu_r));
    }
    return c;
}

void resize_fields(Fields& fields, std::size_t count) {
    for (auto* values : {&fields.Ex, &fields.Ey, &fields.Ez, &fields.Hx, &fields.Hy, &fields.Hz})
        values->assign(count, 0.0);
}

View make_view(Fields& f, const Coefficients& c, const SimulationConfig& config) {
    return View{f.Ex.data(), f.Ey.data(), f.Ez.data(), f.Hx.data(), f.Hy.data(), f.Hz.data(),
                c.ce.data(), c.ch.data(), config.grid.nx, config.grid.ny, config.grid.nz,
                1.0 / config.dx, 1.0 / config.dy, 1.0 / config.dz};
}

void inject_source(Fields& fields, int step, const SimulationConfig& config) {
    const auto source = field_index(config.grid, config.source_i, config.source_j, config.source_k);
    fields.Ez[source] += gaussian_source(step, SourceConfig{config.source_t0, config.source_spread, config.source_amplitude});
}

namespace {
void apply_boundary(const View& v, BoundaryType boundary, bool after) {
    if (boundary == BoundaryType::None) return;
    for (int i = 0; i < v.nx; ++i)
        for (int j = 0; j < v.ny; ++j) {
            const bool side = i == 0 || j == 0 || i == v.nx - 1 || j == v.ny - 1;
            const int stride = side ? 1 : v.nz - 1;
            for (int k = 0; k < v.nz; k += stride)
                boundary_cell(v, i, j, k, (static_cast<std::size_t>(i) * v.ny + j) * v.nz + k, boundary, after);
        }
}
}

RunResult run_reference(const SimulationConfig& config, Fields* final_fields) {
    validate_config(config);
    if (!final_fields) throw std::invalid_argument("final_fields must not be null");
    const auto coefficients = build_coefficients(config);
    resize_fields(*final_fields, coefficients.ce.size());
    const View v = make_view(*final_fields, coefficients, config);

    const auto start = std::chrono::steady_clock::now();
    for (int step = 0; step < config.steps; ++step) {
        for (int i = 0; i < v.nx - 1; ++i)
            for (int j = 0; j < v.ny - 1; ++j) {
                const std::size_t row = (static_cast<std::size_t>(i) * v.ny + j) * v.nz;
                for (int k = 0; k < v.nz - 1; ++k) update_h_cell(v, row + k);
            }
        apply_boundary(v, config.boundary, false);
        for (int i = 0; i < v.nx - 1; ++i)
            for (int j = 0; j < v.ny - 1; ++j) {
                const std::size_t row = (static_cast<std::size_t>(i) * v.ny + j) * v.nz;
                for (int k = 0; k < v.nz - 1; ++k) update_e_cell(v, i, j, k, row + k);
            }
        inject_source(*final_fields, step, config);
        apply_boundary(v, config.boundary, true);
    }
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

    RunResult result;
    result.ok = true; result.status = "OK"; result.elapsed_seconds = elapsed;
    add_metrics(*final_fields, result);
    return result;
}

}  // namespace fdtd

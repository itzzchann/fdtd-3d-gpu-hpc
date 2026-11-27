#include "fdtd/reference.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

static fdtd::SimulationConfig base_config() {
    fdtd::SimulationConfig c;
    c.grid = {8, 8, 8};
    c.steps = 4;
    c.dx = c.dy = c.dz = 1.0e-3;
    c.courant = 0.5;
    c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 0.9;
    c.source_i = c.source_j = c.source_k = 4;
    c.source_t0 = 1.0;
    c.source_spread = 1.0;
    c.source_amplitude = 1.0;
    c.boundary = fdtd::BoundaryType::Pec;
    c.background = {1.0, 1.0, 0.0};
    return c;
}

static bool all_zero(const fdtd::Fields& f) {
    for (const auto* values : {&f.Ex, &f.Ey, &f.Ez, &f.Hx, &f.Hy, &f.Hz})
        for (double value : *values) if (value != 0.0) return false;
    return true;
}

int main() {
    auto zero = base_config();
    zero.source_amplitude = 0.0;
    fdtd::Fields fields;
    const auto zero_result = fdtd::run_reference(zero, &fields);
    assert(zero_result.ok && all_zero(fields));

    auto source = base_config();
    const auto source_result = fdtd::run_reference(source, &fields);
    assert(source_result.ok && source_result.max_abs > 0.0);
    assert(std::isfinite(source_result.checksum) && std::isfinite(source_result.l2_norm));
    for (const auto* values : {&fields.Ex, &fields.Ey, &fields.Ez, &fields.Hx, &fields.Hy, &fields.Hz})
        for (double value : *values) assert(std::isfinite(value));

    const int n = fdtd::field_index(source.grid, 4, 4, 4);
    assert(std::isfinite(fields.Ez[n]));
    for (int i = 0; i < source.grid.nx; ++i)
        for (int j = 0; j < source.grid.ny; ++j)
            for (int k = 0; k < source.grid.nz; ++k) {
                const int at = fdtd::field_index(source.grid, i, j, k);
                const bool wi = i == 0 || i == source.grid.nx-1;
                const bool wj = j == 0 || j == source.grid.ny-1;
                const bool wk = k == 0 || k == source.grid.nz-1;
                if (wj || wk) assert(fields.Ex[at] == 0.0);
                if (wi || wk) assert(fields.Ey[at] == 0.0);
                if (wi || wj) assert(fields.Ez[at] == 0.0);
            }
    std::cout << "reference tests passed\n";
}

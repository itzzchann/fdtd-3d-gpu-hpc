// Reflection test: a small domain is compared with a much larger one whose walls
// are too far away for any reflection to reach the compared region in time.
#include "fdtd/reference.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

static fdtd::SimulationConfig config(int n, fdtd::BoundaryType boundary) {
    fdtd::SimulationConfig c;
    c.grid = {n, n, n}; c.steps = 100;
    c.dx = c.dy = c.dz = 1e-3; c.courant = 0.99;
    c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 0.9;
    c.source_i = c.source_j = c.source_k = n / 2;
    c.source_t0 = 20; c.source_spread = 6; c.source_amplitude = 1;
    c.boundary = boundary; c.background = {1, 1, 0};
    return c;
}

int main() {
    constexpr int small = 40, big = 100, offset = (big - small) / 2;
    fdtd::Fields reference, mur, pec;
    const auto big_config = config(big, fdtd::BoundaryType::Pec);
    const auto mur_config = config(small, fdtd::BoundaryType::Mur);
    fdtd::run_reference(big_config, &reference);
    fdtd::run_reference(mur_config, &mur);
    fdtd::run_reference(config(small, fdtd::BoundaryType::Pec), &pec);

    double mur_error = 0, pec_error = 0;
    for (int i = 4; i < small - 4; ++i)
        for (int j = 4; j < small - 4; ++j)
            for (int k = 4; k < small - 4; ++k) {
                const auto s = fdtd::field_index(mur_config.grid, i, j, k);
                const auto b = fdtd::field_index(big_config.grid, i + offset, j + offset, k + offset);
                mur_error += std::pow(mur.Ez[s] - reference.Ez[b], 2);
                pec_error += std::pow(pec.Ez[s] - reference.Ez[b], 2);
            }
    const double ratio = std::sqrt(mur_error / pec_error);
    std::cout << "mur/pec reflection error ratio = " << ratio << '\n';
    assert(ratio < 0.2);
}

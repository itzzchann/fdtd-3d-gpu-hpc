#include "fdtd/openmp.hpp"
#include "fdtd/reference.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

static fdtd::SimulationConfig config() {
    fdtd::SimulationConfig c;
    c.grid = {10, 10, 10}; c.steps = 4;
    c.dx = c.dy = c.dz = 1e-3; c.courant = .5; c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 0.9;
    c.source_i = c.source_j = c.source_k = 5; c.source_t0 = 1; c.source_spread = 1; c.source_amplitude = 1;
    c.boundary = fdtd::BoundaryType::Pec; c.background = {1, 1, 0};
    return c;
}

static void close_fields(const fdtd::Fields& a, const fdtd::Fields& b) {
    for (const auto& pair : {std::pair<const std::vector<double>*, const std::vector<double>*>(&a.Ex, &b.Ex), {&a.Ey, &b.Ey}, {&a.Ez, &b.Ez}, {&a.Hx, &b.Hx}, {&a.Hy, &b.Hy}, {&a.Hz, &b.Hz}})
        for (std::size_t i = 0; i < pair.first->size(); ++i)
            assert(std::abs((*pair.first)[i] - (*pair.second)[i]) < 1e-12);
}

int main() {
    const auto c = config();
    fdtd::Fields reference, one, four;
    const auto expected = fdtd::run_reference(c, &reference);
    assert(fdtd::run_openmp(c, 1, &one).ok);
    assert(fdtd::run_openmp(c, 4, &four).ok);
    close_fields(reference, one); close_fields(reference, four);
    assert(std::abs(expected.checksum - fdtd::run_openmp(c, 4, &four).checksum) < 1e-12);
    std::cout << "openmp tests passed\n";
}

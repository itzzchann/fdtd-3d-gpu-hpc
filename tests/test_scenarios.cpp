#include "fdtd/reference.hpp"

#include <cassert>
#include <iostream>

static fdtd::SimulationConfig config() {
    fdtd::SimulationConfig c;
    c.grid = {10, 10, 10}; c.steps = 2;
    c.dx = c.dy = c.dz = 1e-3; c.courant = .5; c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 0.9;
    c.source_i = c.source_j = c.source_k = 5;
    c.source_spread = 1; c.source_amplitude = 1;
    c.background = {1, 1, 0}; c.inclusion = {4, 1, 0};
    c.inclusion_box = {2, 4, 2, 4, 2, 4};
    return c;
}

int main() {
    auto dielectric = config();
    dielectric.scenario = fdtd::Scenario::DielectricBlock;
    const auto materials = fdtd::build_material_grid(dielectric);
    assert(materials.cells[fdtd::field_index(dielectric.grid, 3, 3, 3)].epsilon_r == 4.0);
    assert(materials.cells[fdtd::field_index(dielectric.grid, 1, 1, 1)].epsilon_r == 1.0);

    auto cavity = config();
    cavity.scenario = fdtd::Scenario::MetalCavity;
    cavity.boundary = fdtd::BoundaryType::Pec;
    fdtd::Fields cavity_fields;
    const auto result = fdtd::run_reference(cavity, &cavity_fields);
    assert(result.ok);
    assert(cavity.boundary == fdtd::BoundaryType::Pec);
    std::cout << "scenario tests passed\n";
}

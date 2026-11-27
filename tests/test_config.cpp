#include "fdtd/physics.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

static fdtd::SimulationConfig valid() {
    fdtd::SimulationConfig c;
    c.grid = {8, 8, 8};
    c.steps = 2;
    c.dx = c.dy = c.dz = 0.001;
    c.courant = 0.5;
    c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 0.9;
    c.source_i = c.source_j = c.source_k = 4;
    c.source_spread = 1.0;
    c.background = {1.0, 1.0, 0.0};
    return c;
}

static void rejects(const fdtd::SimulationConfig& c) {
    try {
        fdtd::validate_config(c);
        assert(false && "invalid configuration was accepted");
    } catch (const std::invalid_argument&) {
    }
}

int main() {
    fdtd::validate_config(valid());
    auto c = valid(); c.courant = 0.0; rejects(c);
    c = valid(); c.courant = 1.0; rejects(c);
    c = valid(); c.grid.nx = 2; rejects(c);
    c = valid(); c.steps = 0; rejects(c);
    c = valid(); c.background.epsilon_r = 0.0; rejects(c);
    std::cout << "config tests passed\n";
}

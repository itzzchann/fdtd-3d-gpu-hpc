#include "fdtd/physics.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

static fdtd::SimulationConfig valid() {
    fdtd::SimulationConfig c;
    c.grid = {8, 8, 8}; c.steps = 2;
    c.dx = c.dy = c.dz = 0.001; c.courant = 0.5;
    c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 0.99;
    c.source_i = c.source_j = c.source_k = 4;
    c.source_spread = 1.0;
    c.background = {1, 1, 0}; c.inclusion = {2, 1, 0};
    return c;
}

int main() {
    auto c = valid();
    fdtd::validate_config(c);
    c.dt = fdtd::compute_cfl_dt(c.grid, c.dx, c.dy, c.dz, c.courant) * 1.01;
    try { fdtd::validate_config(c); assert(false); }
    catch (const std::invalid_argument& e) { assert(std::string(e.what()).find("CFL") != std::string::npos); }
    c = valid(); c.dt = 0; try { fdtd::validate_config(c); assert(false); } catch (const std::invalid_argument&) {}
    std::cout << "cfl validation tests passed\n";
}

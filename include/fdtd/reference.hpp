#pragma once

#include "fdtd/kernel.hpp"
#include "fdtd/physics.hpp"

#include <cstddef>
#include <vector>

namespace fdtd {

struct MaterialGrid {
    std::vector<Material> cells;
};

struct Coefficients {
    std::vector<Real> ce, ch;
};

std::size_t field_index(const Grid& grid, int i, int j, int k);
MaterialGrid build_material_grid(const SimulationConfig& config);
Coefficients build_coefficients(const SimulationConfig& config);
void resize_fields(Fields& fields, std::size_t count);
View make_view(Fields& fields, const Coefficients& coefficients, const SimulationConfig& config);
void inject_source(Fields& fields, int step, const SimulationConfig& config);
RunResult run_reference(const SimulationConfig& config, Fields* final_fields);

}  // namespace fdtd

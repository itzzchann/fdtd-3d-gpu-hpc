#pragma once

#include "fdtd/types.hpp"

#include <cmath>
#include <stdexcept>

namespace fdtd {

constexpr Real speed_of_light = 299792458.0;
constexpr Real vacuum_permittivity = 8.8541878128e-12;
constexpr Real vacuum_permeability = 1.25663706212e-6;

Real compute_cfl_dt(const Grid& grid, Real dx, Real dy, Real dz, Real courant);
Real gaussian_source(int step, const SourceConfig& source);
void validate_config(const SimulationConfig& config);

}  // namespace fdtd

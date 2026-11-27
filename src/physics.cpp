#include "fdtd/physics.hpp"

#include <algorithm>
#include <limits>

namespace fdtd {

Real compute_cfl_dt(const Grid& grid, Real dx, Real dy, Real dz, Real courant) {
    if (grid.nx < 3 || grid.ny < 3 || grid.nz < 3 || dx <= 0.0 || dy <= 0.0 || dz <= 0.0 || courant <= 0.0 || courant >= 1.0) {
        throw std::invalid_argument("invalid grid, spacing, or Courant number");
    }
    return courant / (speed_of_light * std::sqrt(1.0 / (dx * dx) + 1.0 / (dy * dy) + 1.0 / (dz * dz)));
}

Real gaussian_source(int step, const SourceConfig& source) {
    if (source.spread <= 0.0) throw std::invalid_argument("source spread must be positive");
    const Real distance = static_cast<Real>(step) - source.t0;
    return source.amplitude * std::exp(-(distance * distance) / (2.0 * source.spread * source.spread));
}

void validate_config(const SimulationConfig& config) {
    if (config.grid.nx < 3 || config.grid.ny < 3 || config.grid.nz < 3) throw std::invalid_argument("grid dimensions must be at least 3");
    if (config.steps < 1) throw std::invalid_argument("steps must be positive");
    if (config.dx <= 0.0 || config.dy <= 0.0 || config.dz <= 0.0) throw std::invalid_argument("grid spacing must be positive");
    if (!std::isfinite(config.dt) || config.dt <= 0.0) throw std::invalid_argument("dt must be finite and positive");
    if (config.courant <= 0.0 || config.courant >= 1.0) throw std::invalid_argument("Courant number must be in (0, 1)");
    const Real dt_max = compute_cfl_dt(config.grid, config.dx, config.dy, config.dz, config.courant);
    if (config.dt > dt_max) throw std::invalid_argument("dt exceeds CFL limit: dt=" + std::to_string(config.dt) + " dt_max=" + std::to_string(dt_max));
    if (config.background.epsilon_r <= 0.0 || config.background.mu_r <= 0.0 || config.background.sigma < 0.0) throw std::invalid_argument("background material is invalid");
    if (config.inclusion.epsilon_r <= 0.0 || config.inclusion.mu_r <= 0.0 || config.inclusion.sigma < 0.0) throw std::invalid_argument("inclusion material is invalid");
    if (config.background.sigma != 0.0 || config.inclusion.sigma != 0.0) throw std::invalid_argument("lossy materials (sigma != 0) are not supported");
    if (config.source_spread <= 0.0) throw std::invalid_argument("source spread must be positive");
    if (config.source_i < 1 || config.source_i >= config.grid.nx - 1 || config.source_j < 1 || config.source_j >= config.grid.ny - 1 || config.source_k < 1 || config.source_k >= config.grid.nz - 1) throw std::invalid_argument("source must be inside the stencil domain");
}

}  // namespace fdtd

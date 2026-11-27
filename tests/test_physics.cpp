#include "fdtd/physics.hpp"

#include <cassert>
#include <cmath>
#include <iostream>
#include <stdexcept>

int main() {
    const fdtd::Grid grid{10, 12, 14};
    const double expected = 0.99 / (fdtd::speed_of_light * std::sqrt(1.0 / 0.1 / 0.1 + 1.0 / 0.2 / 0.2 + 1.0 / 0.3 / 0.3));
    assert(std::abs(fdtd::compute_cfl_dt(grid, 0.1, 0.2, 0.3, 0.99) - expected) < 1e-12);

    fdtd::SourceConfig source{5.0, 2.0, 3.0};
    const double left = fdtd::gaussian_source(4, source);
    const double right = fdtd::gaussian_source(6, source);
    assert(std::isfinite(left) && std::isfinite(right));
    assert(std::abs(left - right) < 1e-15);
    std::cout << "physics tests passed\n";
}

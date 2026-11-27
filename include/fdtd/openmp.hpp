#pragma once

#include "fdtd/reference.hpp"

namespace fdtd {
RunResult run_openmp(const SimulationConfig& config, int threads, Fields* final_fields);
}

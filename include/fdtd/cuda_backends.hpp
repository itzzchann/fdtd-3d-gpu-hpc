#pragma once

#include "fdtd/types.hpp"

namespace fdtd {
RunResult run_cuda_basic(const SimulationConfig& config, int block_size, Fields* final_fields);
RunResult run_cuda_optimized(const SimulationConfig& config, int block_size, Fields* final_fields);
}

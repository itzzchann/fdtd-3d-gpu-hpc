// Physics checks for report section 3.2: wave speed and PEC cavity resonances.
// Reuses the shared cell kernels; only the time loop is repeated here so that a
// probe can be sampled every step.
//   physics_check <out_dir>   ->  wave_speed.csv, cavity_probe.csv
#include "fdtd/reference.hpp"
#include <cstdio>
#include <string>

using namespace fdtd;

namespace {
template <class Probe>
void simulate(const SimulationConfig& c, Probe probe) {
    const auto coef = build_coefficients(c);
    Fields f;
    resize_fields(f, coef.ce.size());
    const View v = make_view(f, coef, c);
    auto walls = [&](bool after) {
        for (int i = 0; i < v.nx; ++i)
            for (int j = 0; j < v.ny; ++j) {
                const bool side = i == 0 || j == 0 || i == v.nx - 1 || j == v.ny - 1;
                for (int k = 0; k < v.nz; k += side ? 1 : v.nz - 1)
                    boundary_cell(v, i, j, k, field_index(c.grid, i, j, k), c.boundary, after);
            }
    };
    for (int step = 0; step < c.steps; ++step) {
        for (int i = 0; i < v.nx - 1; ++i)
            for (int j = 0; j < v.ny - 1; ++j)
                for (int k = 0; k < v.nz - 1; ++k) update_h_cell(v, field_index(c.grid, i, j, k));
        walls(false);
        for (int i = 0; i < v.nx - 1; ++i)
            for (int j = 0; j < v.ny - 1; ++j)
                for (int k = 0; k < v.nz - 1; ++k) update_e_cell(v, i, j, k, field_index(c.grid, i, j, k));
        inject_source(f, step, c);
        walls(true);
        probe(step, f);
    }
}

SimulationConfig base(int nx, int ny, int nz, int steps) {
    SimulationConfig c;
    c.grid = {nx, ny, nz};
    c.steps = steps;
    c.dx = c.dy = c.dz = 1e-3;
    c.dt = 1.9e-12;
    c.source_t0 = 30; c.source_spread = 8; c.source_amplitude = 1;
    return c;
}
}  // namespace

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : ".";
    {   // |Hy| on two probes 30 cells apart; the walls are too far to reflect back in time.
        auto c = base(161, 161, 161, 220);
        c.source_i = c.source_j = c.source_k = 80;
        c.boundary = BoundaryType::Mur; c.scenario = Scenario::FreeSpaceMur;
        validate_config(c);
        std::FILE* file = std::fopen((out + "/wave_speed.csv").c_str(), "w");
        std::fprintf(file, "step,hy_r40,hy_r70\n");
        simulate(c, [&](int step, const Fields& f) {
            std::fprintf(file, "%d,%.17g,%.17g\n", step, f.Hy[field_index(c.grid, 120, 80, 80)],
                         f.Hy[field_index(c.grid, 150, 80, 80)]);
        });
        std::fclose(file);
    }
    {   // 60 x 50 x 40 mm PEC cavity, off-centre source and probe.
        auto c = base(61, 51, 41, 40000);
        c.source_i = 17; c.source_j = 13; c.source_k = 11;
        c.boundary = BoundaryType::Pec; c.scenario = Scenario::PecBox;
        validate_config(c);
        std::FILE* file = std::fopen((out + "/cavity_probe.csv").c_str(), "w");
        std::fprintf(file, "step,ez\n");
        simulate(c, [&](int step, const Fields& f) {
            std::fprintf(file, "%d,%.17g\n", step, f.Ez[field_index(c.grid, 41, 33, 27)]);
        });
        std::fclose(file);
    }
}

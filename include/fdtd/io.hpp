#pragma once
// Result metrics, output files and the command line shared by both executables.

#include "fdtd/types.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string>

namespace fdtd {

inline void add_metrics(const Fields& f, RunResult& r) {
    r.checksum = 0; r.max_abs = 0; r.l2_norm = 0;
    for (const auto* values : {&f.Ex, &f.Ey, &f.Ez, &f.Hx, &f.Hy, &f.Hz})
        for (const Real x : *values) {
            r.checksum += x;
            r.max_abs = std::max(r.max_abs, std::abs(x));
            r.l2_norm += x * x;
        }
    r.l2_norm = std::sqrt(r.l2_norm);
}

inline std::ofstream open_output(const std::string& path, std::ios::openmode mode = std::ios::out) {
    std::ofstream out(path, mode);
    if (!out) throw std::runtime_error("cannot open output: " + path);
    return out;
}

inline void write_result(const std::string& path, const RunResult& r, const std::string& backend,
                         const SimulationConfig& c, const char* parameter, int value) {
    auto out = open_output(path);
    out.precision(17);
    out << "{\n  \"status\": \"" << r.status << "\",\n  \"backend\": \"" << backend
        << "\",\n  \"grid\": \"" << c.grid.nx << 'x' << c.grid.ny << 'x' << c.grid.nz
        << "\",\n  \"steps\": " << c.steps << ",\n  \"" << parameter << "\": " << value
        << ",\n  \"elapsed_seconds\": " << r.elapsed_seconds << ",\n  \"checksum\": " << r.checksum
        << ",\n  \"max_abs\": " << r.max_abs << ",\n  \"l2_norm\": " << r.l2_norm << "\n}\n";
}

// Raw doubles in the order Ex, Ey, Ez, Hx, Hy, Hz.
inline void write_fields(const std::string& path, const Fields& f) {
    auto out = open_output(path, std::ios::binary);
    for (const auto* values : {&f.Ex, &f.Ey, &f.Ez, &f.Hx, &f.Hy, &f.Hz})
        out.write(reinterpret_cast<const char*>(values->data()),
                  static_cast<std::streamsize>(values->size() * sizeof(Real)));
}

// |H| = sqrt(Hx^2 + Hy^2) on the plane k = source_k as CSV: one row per i, one
// column per j (half-cell offsets of the Yee grid are ignored). The magnetic
// field shows the propagating wave without the static E field left at the source.
inline void write_slice(const std::string& path, const SimulationConfig& c, const Fields& f) {
    auto out = open_output(path);
    out.precision(9);
    for (int i = 0; i < c.grid.nx; ++i)
        for (int j = 0; j < c.grid.ny; ++j) {
            const std::size_t p = (static_cast<std::size_t>(i) * c.grid.ny + j) * c.grid.nz + c.source_k;
            out << std::hypot(f.Hx[p], f.Hy[p]) << (j + 1 == c.grid.ny ? '\n' : ',');
        }
}

struct CliOptions {
    std::string config, backend, out, dump, slice;
    int threads = 1;
    int block = 128;
};

inline CliOptions parse_cli(int argc, char** argv) {
    CliOptions o;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (i + 1 >= argc) throw std::runtime_error("missing value for " + arg);
        const std::string value(argv[++i]);
        if (arg == "--config") o.config = value;
        else if (arg == "--backend") o.backend = value;
        else if (arg == "--out") o.out = value;
        else if (arg == "--dump") o.dump = value;
        else if (arg == "--slice") o.slice = value;
        else if (arg == "--threads") o.threads = std::stoi(value);
        else if (arg == "--block") o.block = std::stoi(value);
        else throw std::runtime_error("unknown argument: " + arg);
    }
    if (o.config.empty() || o.backend.empty() || o.out.empty())
        throw std::runtime_error("--config, --backend and --out are required");
    return o;
}

}  // namespace fdtd

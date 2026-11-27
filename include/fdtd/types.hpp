#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fdtd {

using Real = double;

struct Grid {
    int nx{0};
    int ny{0};
    int nz{0};
};

struct Material {
    Real epsilon_r{1.0};
    Real mu_r{1.0};
    Real sigma{0.0};
};

struct SourceConfig {
    Real t0{0.0};
    Real spread{1.0};
    Real amplitude{1.0};
};

struct InclusionBox {
    int i0{0};
    int i1{0};
    int j0{0};
    int j1{0};
    int k0{0};
    int k1{0};
};

enum class Scenario {
    FreeSpaceMur,
    PecBox,
    DielectricBlock,
    MetalCavity,
};

enum class BoundaryType {
    Mur,
    Pec,
    None,
};

struct SimulationConfig {
    Grid grid{};
    int steps{0};
    Real dx{0.0};
    Real dy{0.0};
    Real dz{0.0};
    Real dt{0.0};
    Real courant{0.99};
    int source_i{0};
    int source_j{0};
    int source_k{0};
    Real source_t0{0.0};
    Real source_spread{1.0};
    Real source_amplitude{0.0};
    BoundaryType boundary{BoundaryType::Mur};
    Scenario scenario{Scenario::FreeSpaceMur};
    Material background{};
    Material inclusion{};
    InclusionBox inclusion_box{};
    std::uint64_t seed{0};
};

struct Fields {
    std::vector<Real> Ex;
    std::vector<Real> Ey;
    std::vector<Real> Ez;
    std::vector<Real> Hx;
    std::vector<Real> Hy;
    std::vector<Real> Hz;
};

struct RunResult {
    bool ok{false};
    std::string status{"ERROR"};
    double elapsed_seconds{0.0};
    double checksum{0.0};
    double max_abs{0.0};
    double l2_norm{0.0};
    std::string output_path;
};

SimulationConfig load_config(const std::string& path);

}  // namespace fdtd

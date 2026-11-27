#include "fdtd/types.hpp"
#include "fdtd/physics.hpp"

#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>

namespace fdtd {
namespace {

std::string read_text(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("cannot open config: " + path);
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

template <typename T>
T number(const std::string& text, const char* key) {
    const std::regex pattern("\\\"" + std::string(key) + "\\\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)");
    std::smatch match;
    if (!std::regex_search(text, match, pattern)) {
        throw std::runtime_error("missing numeric config key: " + std::string(key));
    }
    std::istringstream value(match[1].str());
    T result{};
    value >> result;
    return result;
}

template <typename T>
T number_or(const std::string& text, const char* key, T fallback) {
    const std::regex pattern("\\\"" + std::string(key) + "\\\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)");
    std::smatch match;
    if (!std::regex_search(text, match, pattern)) return fallback;
    std::istringstream value(match[1].str()); T result{}; value >> result; return result;
}

std::string string_or(const std::string& text, const char* key, const std::string& fallback) {
    const std::regex pattern("\\\"" + std::string(key) + "\\\"\\s*:\\s*\\\"([^\\\"]+)\\\"");
    std::smatch match;
    if (!std::regex_search(text, match, pattern)) return fallback;
    return match[1].str();
}


}  // namespace

SimulationConfig load_config(const std::string& path) {
    const auto text = read_text(path);
    SimulationConfig config;
    config.grid.nx = number<int>(text, "nx");
    config.grid.ny = number<int>(text, "ny");
    config.grid.nz = number<int>(text, "nz");
    config.steps = number<int>(text, "steps");
    config.dx = number<Real>(text, "dx");
    config.dy = number<Real>(text, "dy");
    config.dz = number<Real>(text, "dz");
    config.dt = number<Real>(text, "dt");
    config.courant = number<Real>(text, "courant");
    config.source_i = number<int>(text, "source_i");
    config.source_j = number<int>(text, "source_j");
    config.source_k = number<int>(text, "source_k");
    config.source_t0 = number<Real>(text, "source_t0");
    config.source_spread = number<Real>(text, "source_spread");
    config.source_amplitude = number<Real>(text, "source_amplitude");
    config.seed = number<std::uint64_t>(text, "seed");
    const auto boundary = string_or(text, "boundary", "mur");
    if (boundary == "mur") config.boundary = BoundaryType::Mur;
    else if (boundary == "pec") config.boundary = BoundaryType::Pec;
    else if (boundary == "none") config.boundary = BoundaryType::None;
    else throw std::runtime_error("unknown boundary: " + boundary);
    const auto scenario = string_or(text, "scenario", "free_space_mur");
    if (scenario == "free_space_mur") config.scenario = Scenario::FreeSpaceMur;
    else if (scenario == "pec_box") config.scenario = Scenario::PecBox;
    else if (scenario == "dielectric_block") config.scenario = Scenario::DielectricBlock;
    else if (scenario == "metal_cavity") config.scenario = Scenario::MetalCavity;
    else throw std::runtime_error("unknown scenario: " + scenario);
    config.background.epsilon_r = number_or<Real>(text, "background_epsilon_r", 1.0);
    config.background.mu_r = number_or<Real>(text, "background_mu_r", 1.0);
    config.background.sigma = number_or<Real>(text, "background_sigma", 0.0);
    config.inclusion.epsilon_r = number_or<Real>(text, "inclusion_epsilon_r", 1.0);
    config.inclusion.mu_r = number_or<Real>(text, "inclusion_mu_r", 1.0);
    config.inclusion.sigma = number_or<Real>(text, "inclusion_sigma", 0.0);
    config.inclusion_box.i0 = number_or<int>(text, "inclusion_i0", 0);
    config.inclusion_box.i1 = number_or<int>(text, "inclusion_i1", 0);
    config.inclusion_box.j0 = number_or<int>(text, "inclusion_j0", 0);
    config.inclusion_box.j1 = number_or<int>(text, "inclusion_j1", 0);
    config.inclusion_box.k0 = number_or<int>(text, "inclusion_k0", 0);
    config.inclusion_box.k1 = number_or<int>(text, "inclusion_k1", 0);
    return config;
}

}  // namespace fdtd

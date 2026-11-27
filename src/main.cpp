#include "fdtd/io.hpp"
#include "fdtd/openmp.hpp"
#include "fdtd/reference.hpp"

#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--help") {
            std::cout << "Usage: " << argv[0]
                      << " --config PATH --backend reference|openmp --out PATH\n"
                      << "       [--threads N] [--dump FIELDS.bin] [--slice H.csv]\n";
            return 0;
        }
        const auto o = fdtd::parse_cli(argc, argv);
        if (o.backend != "reference" && o.backend != "openmp")
            throw std::runtime_error("unsupported backend: " + o.backend);
        const auto config = fdtd::load_config(o.config);
        fdtd::Fields fields;
        const bool omp = o.backend == "openmp";
        const auto result = omp ? fdtd::run_openmp(config, o.threads, &fields)
                                : fdtd::run_reference(config, &fields);
        fdtd::write_result(o.out, result, o.backend, config, "threads", omp ? o.threads : 1);
        if (!o.dump.empty()) fdtd::write_fields(o.dump, fields);
        if (!o.slice.empty()) fdtd::write_slice(o.slice, config, fields);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 2;
    }
}

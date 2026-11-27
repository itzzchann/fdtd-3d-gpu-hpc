#include "fdtd/cuda_backends.hpp"
#include "fdtd/io.hpp"

#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--help") {
            std::cout << "Usage: fdtd_cuda --config PATH --backend basic|optimized --out PATH\n"
                      << "       [--block N] [--dump FIELDS.bin] [--slice H.csv]\n";
            return 0;
        }
        const auto o = fdtd::parse_cli(argc, argv);
        if (o.backend != "basic" && o.backend != "optimized")
            throw std::runtime_error("backend must be basic or optimized");
        const auto config = fdtd::load_config(o.config);
        fdtd::Fields fields;
        const auto result = o.backend == "optimized" ? fdtd::run_cuda_optimized(config, o.block, &fields)
                                                     : fdtd::run_cuda_basic(config, o.block, &fields);
        fdtd::write_result(o.out, result, "cuda_" + o.backend, config, "block_size", o.block);
        if (!o.dump.empty()) fdtd::write_fields(o.dump, fields);
        if (!o.slice.empty()) fdtd::write_slice(o.slice, config, fields);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 2;
    }
}

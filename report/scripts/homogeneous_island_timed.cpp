#include "parallel-islands/homogeneous_island.hpp"
#include <chrono>
#include <cstdio>

void HomogeneousIsland::set_optimizer(std::unique_ptr<OptimizerBase> new_optimizer) {
    optimizer_ = std::move(new_optimizer);
}

void HomogeneousIsland::run(bool initialize_flag) {
    auto t = std::chrono::steady_clock::now();
    optimizer_->run(initialize_flag);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count();
    std::fprintf(stderr, "TIMING %d %.3f\n", optimizer_->get_optimizer_id(), ms);
}

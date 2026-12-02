#include "core/optimizer_factory.hpp"

#include "gwo/gwo.hpp"
#include "ho/hippo_optimizer.hpp"
#include "shade/shade.hpp"
#include "woa/woa.hpp"

std::unique_ptr<OptimizerBase>
OptimizerFactory::create(int type, size_t n_agents, size_t max_iterations,
                         std::unique_ptr<ProblemBase> objective_function) {
    switch (type) {
    case HO:
        return std::make_unique<HippoOptimizer>(n_agents, max_iterations, objective_function->clone());
    case WOA:
        return std::make_unique<Woa>(n_agents, max_iterations, objective_function->clone());
    case GWO:
        return std::make_unique<Gwo>(n_agents, max_iterations, objective_function->clone());
    case SHADE:
        return std::make_unique<Shade>(n_agents, max_iterations, objective_function->clone());
    default:
        return nullptr;
    }
}
#ifndef PROBLEM_HPP
#define PROBLEM_HPP

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

class ProblemBase {
  public:
    ProblemBase() : n_dimensions_(0), lowerbound_(), upperbound_() {}
    virtual ~ProblemBase();

    virtual double
    evaluate(std::span<const double> x) const = 0;

    double
    evaluate(const std::vector<double> &x) const {
        return evaluate(std::span<const double>(x));
    }

    uint32_t
    n_dimensions() const noexcept {
        return n_dimensions_;
    }

    const std::vector<double> &
    lowerbound() const noexcept {
        return lowerbound_;
    }

    const std::vector<double> &
    upperbound() const noexcept {
        return upperbound_;
    }

    virtual std::unique_ptr<ProblemBase>
    clone() const = 0;

  protected:
    uint32_t n_dimensions_;
    std::vector<double> lowerbound_;
    std::vector<double> upperbound_;
};

#endif

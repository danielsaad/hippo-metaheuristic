#ifndef CEC_BASE_FUNCTIONS_HPP
#define CEC_BASE_FUNCTIONS_HPP

#include <cstddef>
#include <span>
#include <vector>

namespace cec {

constexpr double CEC_INF = 1.0e99;
constexpr double CEC_E = 2.7182818284590452353602874713526625;
constexpr double CEC_PI = 3.1415926535897932384626433832795029;

struct CecScratch {
    std::vector<double> y;
    std::vector<double> z;
    std::vector<double> aux;

    explicit CecScratch(std::size_t n) : y(n, 0.0), z(n, 0.0), aux(n, 0.0) {}
};

void shift_and_rotate(std::span<const double> x, std::span<double> z_out, std::span<double> y_buf,
                      std::span<const double> shift, std::span<const double> rot, double sh_rate,
                      bool use_shift, bool use_rot);

double ellips_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                   bool use_shift, bool use_rot, CecScratch &scratch);

double bent_cigar_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                       bool use_shift, bool use_rot, CecScratch &scratch);

double discus_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                   bool use_shift, bool use_rot, CecScratch &scratch);

double sum_diff_pow_func(std::span<const double> x, std::span<const double> shift,
                         std::span<const double> rot, bool use_shift, bool use_rot, CecScratch &scratch);

double zakharov_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch);

double rosenbrock_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                       bool use_shift, bool use_rot, CecScratch &scratch);

double schaffer_f7_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                        bool use_shift, bool use_rot, CecScratch &scratch);

double ackley_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                   bool use_shift, bool use_rot, CecScratch &scratch);

double weierstrass_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                        bool use_shift, bool use_rot, CecScratch &scratch);

double griewank_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch);

double rastrigin_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                      bool use_shift, bool use_rot, CecScratch &scratch);

double step_rastrigin_func(std::span<const double> x, std::span<const double> shift,
                           std::span<const double> rot, bool use_shift, bool use_rot, CecScratch &scratch);

double schwefel_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch);

double katsuura_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch);

double bi_rastrigin_func(std::span<const double> x, std::span<const double> shift,
                         std::span<const double> rot, bool use_shift, bool use_rot, CecScratch &scratch);

double grie_rosen_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                       bool use_shift, bool use_rot, CecScratch &scratch);

double escaffer6_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                      bool use_shift, bool use_rot, CecScratch &scratch);

double happycat_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                     bool use_shift, bool use_rot, CecScratch &scratch);

double hgbat_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                  bool use_shift, bool use_rot, CecScratch &scratch);

double levy_func(std::span<const double> x, std::span<const double> shift, std::span<const double> rot,
                 bool use_shift, bool use_rot, double w_offset, CecScratch &scratch);

void compute_hybrid_splits(std::size_t nx, std::span<const double> proportions,
                           std::span<std::size_t> offsets, std::span<std::size_t> lengths);

void prepare_hybrid_input(std::span<const double> x, std::span<const double> shift,
                          std::span<const double> rot, std::span<const int> shuffle, bool use_shift,
                          bool use_rot, CecScratch &scratch);

double compose_functions(std::span<const double> x, std::span<const double> all_shifts,
                         std::span<const double> delta, std::span<const double> bias, std::span<double> fit);

} // namespace cec

#endif // CEC_BASE_FUNCTIONS_HPP

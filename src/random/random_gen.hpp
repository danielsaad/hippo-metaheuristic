#ifndef RANDOM_GEN_H
#define RANDOM_GEN_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>
#include <vector>

namespace random_gen {

/**
 * @brief Fast 64-bit PRNG (xoshiro256** seeded via splitmix64) satisfying UniformRandomBitGenerator.
 */
class Rng {
  private:
    std::array<uint64_t, 4> state_{};

    static constexpr uint64_t
    rotl(uint64_t x, int k) noexcept {
        return (x << k) | (x >> (64 - k));
    }

    static constexpr uint64_t
    splitmix64(uint64_t &x) noexcept {
        uint64_t z = (x += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    static uint64_t
    default_seed() {
        std::random_device rd;
        const uint64_t hi = static_cast<uint64_t>(rd());
        const uint64_t lo = static_cast<uint64_t>(rd());
        return (hi << 32) | lo;
    }

    void
    seed_state(uint64_t seed) noexcept {
        uint64_t s = seed;
        for (auto &word : state_) {
            word = splitmix64(s);
        }
    }

  public:
    using result_type = uint64_t;

    Rng() : Rng(default_seed()) {}

    explicit Rng(uint64_t seed) noexcept { seed_state(seed); }

    static constexpr result_type
    min() noexcept {
        return 0;
    }

    static constexpr result_type
    max() noexcept {
        return std::numeric_limits<uint64_t>::max();
    }

    uint64_t
    next_u64() noexcept {
        const uint64_t result = rotl(state_[1] * 5ULL, 7) * 9ULL;
        const uint64_t t = state_[1] << 17;

        state_[2] ^= state_[0];
        state_[3] ^= state_[1];
        state_[1] ^= state_[2];
        state_[0] ^= state_[3];
        state_[2] ^= t;
        state_[3] = rotl(state_[3], 45);

        return result;
    }

    result_type
    operator()() noexcept {
        return next_u64();
    }

    /**
     * @brief Generate a double uniformly distributed in [0.0, 1.0) using 53 random bits.
     */
    double
    uniform01() noexcept {
        return static_cast<double>(next_u64() >> 11) * 0x1.0p-53;
    }

    /**
     * @brief Generate a double uniformly distributed in [lo, hi).
     */
    double
    uniform(double lo, double hi) noexcept {
        return lo + uniform01() * (hi - lo);
    }

    /**
     * @brief Generate an unbiased integer uniformly distributed in [0, bound).
     */
    size_t
    uniform_index(size_t bound) noexcept {
        if (bound <= 1) {
            return 0;
        }
        const uint64_t s = static_cast<uint64_t>(bound);
        __uint128_t m = static_cast<__uint128_t>(next_u64()) * s;
        uint64_t l = static_cast<uint64_t>(m);
        if (l < s) {
            const uint64_t t = (0ULL - s) % s;
            while (l < t) {
                m = static_cast<__uint128_t>(next_u64()) * s;
                l = static_cast<uint64_t>(m);
            }
        }
        return static_cast<size_t>(m >> 64);
    }

    /**
     * @brief Generate an unbiased integer uniformly distributed in [lo, hi].
     */
    int
    uniform_int(int lo, int hi) noexcept {
        const auto span = static_cast<size_t>(hi - lo) + 1;
        return lo + static_cast<int>(uniform_index(span));
    }

    /**
     * @brief Generate a value from the given standard distribution.
     */
    template <typename Dist>
    auto
    rnd(Dist &dist) {
        return dist(*this);
    }

    template <typename T>
    void
    shuffle(std::vector<T> &values) {
        std::shuffle(values.begin(), values.end(), *this);
    }

    /**
     * @brief Partial Fisher-Yates shuffle placing count uniformly random elements at the front.
     */
    template <typename T>
    void
    partial_shuffle(std::vector<T> &values, size_t count) {
        const size_t n = values.size();
        const size_t limit = std::min(count, n);
        for (size_t i = 0; i < limit; ++i) {
            const size_t j = i + uniform_index(n - i);
            std::swap(values[i], values[j]);
        }
    }

    template <typename T, typename Dist>
    std::vector<T>
    vector(size_t n, Dist &dist) {
        std::vector<T> v(n);
        for (auto &x : v) {
            x = dist(*this);
        }
        return v;
    }

    template <typename T>
    T
    any(const std::vector<T> &v) {
        return v[uniform_index(v.size())];
    }

    template <typename T, typename Dist>
    std::vector<std::vector<T>>
    matrix(size_t n, size_t m, Dist &dist) {
        std::vector<std::vector<T>> mat(n);
        for (auto &row : mat) {
            row = vector<T>(m, dist);
        }
        return mat;
    }
};

} // namespace random_gen
#endif // RANDOM_GEN_H
